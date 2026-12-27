/* The licensing functions must not say that Office has a license or a grace period: that comes from the account. */
#include <windows.h>
#include <stdio.h>

int main(void)
{
    typedef HRESULT (WINAPI *open_t)(void **);
    typedef HRESULT (WINAPI *status_t)(void *, const GUID *, const GUID *, const WCHAR *, UINT *, void **);
    typedef HRESULT (WINAPI *load_t)(const GUID *, const GUID *, DWORD, void **);
    static const GUID office = {0x0ff1ce15, 0xa989, 0x479d, {0xaf, 0x46, 0xf2, 0x75, 0xc6, 0x37, 0x06, 0x63}};
    HMODULE sppc = LoadLibraryW(L"sppc.dll");
    open_t open = (open_t)(void *)GetProcAddress(sppc, "SLOpen");
    status_t status = (status_t)(void *)GetProcAddress(sppc, "SLGetLicensingStatusInformation");
    load_t load = (load_t)(void *)GetProcAddress(sppc, "SLLoadApplicationPolicies");
    void *handle = NULL, *list = NULL, *policy = NULL;
    UINT count = 0;
    HRESULT hr;

    if (!open || !status || !load) { printf("missing function\n"); return 1; }
    open(&handle);
    hr = status(handle, &office, NULL, NULL, &count, &list);
    printf("status=%s\n", FAILED(hr) ? "none" : "GIVEN");
    hr = load(&office, NULL, 0, &policy);
    printf("policies=%s\n", hr == (HRESULT)0xC004F016 ? "not supported" : "WRONG");
    return 0;
}
