/* BLOCK=1: like inside Office, where \??\unix\... can't be opened */
#include <winternl.h>
#include <string.h>
static NTSTATUS (NTAPI *real_open)(HANDLE *, ACCESS_MASK, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *, ULONG, ULONG);
static NTSTATUS NTAPI my_open(HANDLE *h, ACCESS_MASK a, OBJECT_ATTRIBUTES *o, IO_STATUS_BLOCK *io, ULONG s, ULONG opt)
{
    if (getenv("BLOCK")[0] == '2' && o->ObjectName->Length > 12 && !memcmp(o->ObjectName->Buffer, L"\\??\\", 8)) return 0xC000000D;
    if (o->ObjectName->Length > 16 && !memcmp(o->ObjectName->Buffer, L"\\??\\unix", 16)) return 0xC000000D;
    return real_open(h, a, o, io, s, opt);
}
static void block(void)
{
    BYTE *m = (BYTE *)GetModuleHandleW(L"kernel32.dll");
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(m + ((IMAGE_DOS_HEADER *)m)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(m + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    int n = 0;
    real_open = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtOpenFile");
    for (; d->Name; d++)
    {
        IMAGE_THUNK_DATA *t = (IMAGE_THUNK_DATA *)(m + d->FirstThunk), *o = (IMAGE_THUNK_DATA *)(m + d->OriginalFirstThunk);
        for (; o->u1.AddressOfData; t++, o++)
            if (!(o->u1.Ordinal & IMAGE_ORDINAL_FLAG64) && !strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(m + o->u1.AddressOfData))->Name, "NtOpenFile"))
            { DWORD old; VirtualProtect(t, 8, PAGE_READWRITE, &old); t->u1.Function = (ULONG_PTR)my_open; n++; }
    }
    printf("blocked=%d\n", n);
}
