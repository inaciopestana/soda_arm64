/* Like Office: "Save As" with types of files, a menu and a check box of its own, and events. Then the older functions. The window is file-window.py. */
#define COBJMACROS
#include <stdio.h>
#include <stdlib.h>
#include <initguid.h>
#include <windows.h>
#include <shobjidl.h>
#include <commdlg.h>
#include "block.h"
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
int main(int argc, char **argv)
{
    COMDLG_FILTERSPEC spec[] = { { L"Word", L"*.docx" }, { L"PDF", L"*.pdf" } };
    IFileSaveDialog *d; IShellItem *item; WCHAR *path, name[MAX_PATH] = L"Doc1"; DWORD cookie; HRESULT hr; BOOL on = 0; UINT type = 0;
    OPENFILENAMEW o = { sizeof(o) };
    if (getenv("BLOCK")) block();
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
