/* Like Office: "Save As" with types of files, a menu and a check box of its own, and events. Then the older functions. The window is file-window.py. */
#define COBJMACROS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <initguid.h>
#include <windows.h>
#include <winternl.h>
#include <shobjidl.h>
#include <commdlg.h>
static int types, folders, buttons, checks; static IFileDialogCustomize *custom;
static HRESULT STDMETHODCALLTYPE e_qi(IFileDialogEvents *i, REFIID r, void **o);
static ULONG STDMETHODCALLTYPE e_ref(IFileDialogEvents *i) { return 1; }
static HRESULT STDMETHODCALLTYPE e_ok(IFileDialogEvents *i, IFileDialog *d) { return S_OK; }
static HRESULT STDMETHODCALLTYPE e_changing(IFileDialogEvents *i, IFileDialog *d, IShellItem *f) { return S_OK; }
static HRESULT STDMETHODCALLTYPE e_folder(IFileDialogEvents *i, IFileDialog *d) { folders++; return S_OK; }
static HRESULT STDMETHODCALLTYPE e_share(IFileDialogEvents *i, IFileDialog *d, IShellItem *f, FDE_SHAREVIOLATION_RESPONSE *r) { return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE e_type(IFileDialogEvents *i, IFileDialog *d) { types++; return S_OK; }
static HRESULT STDMETHODCALLTYPE e_over(IFileDialogEvents *i, IFileDialog *d, IShellItem *f, FDE_OVERWRITE_RESPONSE *r) { return E_NOTIMPL; }
static IFileDialogEventsVtbl ev = { e_qi, e_ref, e_ref, e_ok, e_changing, e_folder, e_ok, e_share, e_type, e_over };
static IFileDialogEvents events = { &ev };
static HRESULT STDMETHODCALLTYPE c_qi(IFileDialogControlEvents *i, REFIID r, void **o) { return e_qi(&events, r, o); }
static ULONG STDMETHODCALLTYPE c_ref(IFileDialogControlEvents *i) { return 1; }
static HRESULT STDMETHODCALLTYPE c_item(IFileDialogControlEvents *i, IFileDialogCustomize *c, DWORD id, DWORD item) { buttons = id * 10 + item; return S_OK; }
static HRESULT STDMETHODCALLTYPE c_button(IFileDialogControlEvents *i, IFileDialogCustomize *c, DWORD id) { return S_OK; }
static HRESULT STDMETHODCALLTYPE c_check(IFileDialogControlEvents *i, IFileDialogCustomize *c, DWORD id, BOOL on) { checks = id * 10 + on; return S_OK; }
static IFileDialogControlEventsVtbl cv = { c_qi, c_ref, c_ref, c_item, c_button, c_check, c_button };
static IFileDialogControlEvents controls = { &cv };
static HRESULT STDMETHODCALLTYPE e_qi(IFileDialogEvents *i, REFIID r, void **o)
{
    if (IsEqualGUID(r, &IID_IFileDialogControlEvents)) { *o = &controls; return S_OK; }
    if (IsEqualGUID(r, &IID_IUnknown) || IsEqualGUID(r, &IID_IFileDialogEvents)) { *o = &events; return S_OK; }
    *o = NULL; return E_NOINTERFACE;
}
/* FILE_WINDOW_BLOCK=1: kernel32 can't open \??\unix\... any more, which is what happens inside Office */
static NTSTATUS (NTAPI *real_open)(HANDLE *, ACCESS_MASK, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, ULONG, ULONG);
static NTSTATUS NTAPI my_open(HANDLE *h, ACCESS_MASK a, OBJECT_ATTRIBUTES *o, IO_STATUS_BLOCK *io, ULONG s, ULONG opt)
{
    if (o->ObjectName->Length > 16 && !memcmp(o->ObjectName->Buffer, L"\\??\\unix", 16)) return 0xC000000D;
    return real_open(h, a, o, io, s, opt);
}
static void block(void)
{
    BYTE *m = (BYTE *)GetModuleHandleW(L"kernel32.dll");
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(m + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    real_open = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenFile");
    for (; d->Name; d++)
    {
        IMAGE_THUNK_DATA *t = (IMAGE_THUNK_DATA *)(m + d->FirstThunk), *o = (IMAGE_THUNK_DATA *)(m + d->OriginalFirstThunk);
        for (; o->u1.AddressOfData; t++, o++)
            if (!(o->u1.Ordinal & IMAGE_ORDINAL_FLAG64) && !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(m + o->u1.AddressOfData))->Name, "NtOpenFile"))
            { DWORD old; VirtualProtect(t, 8, PAGE_READWRITE, &old); t->u1.Function = (ULONG_PTR)my_open; }
    }
}
int main(int argc, char **argv)
{
    COMDLG_FILTERSPEC spec[] = { { L"Word", L"*.docx" }, { L"PDF", L"*.pdf" } };
    IFileSaveDialog *d; IShellItem *item; WCHAR *path, name[MAX_PATH] = L"Doc1"; DWORD cookie; HRESULT hr; BOOL on = 0; UINT type = 0;
    OPENFILENAMEW o = { sizeof(o) };
    if (getenv("FILE_WINDOW_BLOCK")) block();
    CoInitialize(NULL);
    if (argc > 1)
    {
        o.lpstrFile = name; o.nMaxFile = MAX_PATH; o.lpstrFilter = L"Text\0*.txt\0"; o.lpstrDefExt = L"txt"; o.lpstrInitialDir = L"C:\\"; o.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT;
        on = GetSaveFileNameW(&o);
        printf("older=%d %ls\n", on, name);
        return 0;
    }
    CoCreateInstance(&CLSID_FileSaveDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileSaveDialog, (void **)&d);
    IFileSaveDialog_SetFileTypes(d, 2, spec); IFileSaveDialog_SetFileName(d, L"Doc1.docx"); IFileSaveDialog_SetDefaultExtension(d, L"docx");
    SHCreateItemFromParsingName(L"C:\\", NULL, &IID_IShellItem, (void **)&item); IFileSaveDialog_SetFolder(d, item); IShellItem_Release(item);
    IFileSaveDialog_QueryInterface(d, &IID_IFileDialogCustomize, (void **)&custom);
    IFileDialogCustomize_AddMenu(custom, 7, L"Tools"); IFileDialogCustomize_AddControlItem(custom, 7, 3, L"General Options...");
    IFileDialogCustomize_AddCheckButton(custom, 9, L"Thumbnail", FALSE);
    IFileSaveDialog_Advise(d, &events, &cookie);
    hr = IFileSaveDialog_Show(d, NULL);
    printf("show=%08lx\n", hr);
    if (hr == S_OK && IFileSaveDialog_GetResult(d, &item) == S_OK)
    {
        IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path); IFileSaveDialog_GetFileTypeIndex(d, &type); IFileDialogCustomize_GetCheckButtonState(custom, 9, &on);
        printf("path=%ls type=%u checked=%d\n", path, type, on);
        printf("events: folders=%d types=%d menu=%d check=%d\n", folders, types, buttons, checks);
    }
    return 0;
}
