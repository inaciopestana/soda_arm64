/* A window whose provider takes no events, then a popup whose provider does, then a focus event: opening the list of monitors of PowerPoint does this.
 * Wine used to add the event twice to its list, and raising it never came to an end. */
#define COBJMACROS
#include <initguid.h>
#include <windows.h>
#include <stdio.h>
#include <uiautomation.h>
#ifndef __IRawElementProviderAdviseEvents_INTERFACE_DEFINED__
typedef struct IRawElementProviderAdviseEvents IRawElementProviderAdviseEvents;
typedef struct { HRESULT (WINAPI *QueryInterface)(IRawElementProviderAdviseEvents *, REFIID, void **); ULONG (WINAPI *AddRef)(IRawElementProviderAdviseEvents *); ULONG (WINAPI *Release)(IRawElementProviderAdviseEvents *);
    HRESULT (WINAPI *AdviseEventAdded)(IRawElementProviderAdviseEvents *, EVENTID, SAFEARRAY *); HRESULT (WINAPI *AdviseEventRemoved)(IRawElementProviderAdviseEvents *, EVENTID, SAFEARRAY *); } IRawElementProviderAdviseEventsVtbl;
struct IRawElementProviderAdviseEvents { IRawElementProviderAdviseEventsVtbl *lpVtbl; };
DEFINE_GUID(IID_IRawElementProviderAdviseEvents, 0xa407b27b, 0x0f6d, 0x4427, 0x92, 0x92, 0x47, 0x3c, 0x7b, 0xf9, 0x32, 0x58);
#endif
static HRESULT (WINAPI *host_provider)(HWND, IRawElementProviderSimple **); static LRESULT (WINAPI *return_provider)(HWND, WPARAM, LPARAM, IRawElementProviderSimple *); static HRESULT (WINAPI *raise_event)(IRawElementProviderSimple *, EVENTID);
struct prov { IRawElementProviderSimple s; IRawElementProviderFragment f; IRawElementProviderFragmentRoot r; IRawElementProviderAdviseEvents a; HWND w; int advise; int id; };
static struct prov p[2]; static volatile LONG stage, advised; static DWORD ui;
static HRESULT qi(struct prov *x, REFIID i, void **o)
{
    *o = 0;
    if (IsEqualIID(i, &IID_IUnknown) || IsEqualIID(i, &IID_IRawElementProviderSimple)) *o = &x->s; else if (IsEqualIID(i, &IID_IRawElementProviderFragment)) *o = &x->f; else if (IsEqualIID(i, &IID_IRawElementProviderFragmentRoot)) *o = &x->r;
    else if (x->advise && IsEqualIID(i, &IID_IRawElementProviderAdviseEvents)) *o = &x->a;
    return *o ? S_OK : E_NOINTERFACE;
}
#define UNK(T, m) static HRESULT WINAPI m##_qi(T *t, REFIID i, void **o) { return qi(CONTAINING_RECORD(t, struct prov, m), i, o); } static ULONG WINAPI m##_ar(T *t) { return 2; } static ULONG WINAPI m##_rl(T *t) { return 1; }
UNK(IRawElementProviderSimple, s) UNK(IRawElementProviderFragment, f) UNK(IRawElementProviderFragmentRoot, r) UNK(IRawElementProviderAdviseEvents, a)
static HRESULT WINAPI s_opt(IRawElementProviderSimple *t, enum ProviderOptions *o) { *o = ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading; return S_OK; }
static HRESULT WINAPI s_pat(IRawElementProviderSimple *t, PATTERNID i, IUnknown **o) { *o = 0; return S_OK; }
static HRESULT WINAPI s_val(IRawElementProviderSimple *t, PROPERTYID i, VARIANT *v) { VariantInit(v); return S_OK; }
static HRESULT WINAPI s_hostp(IRawElementProviderSimple *t, IRawElementProviderSimple **o) { return host_provider(CONTAINING_RECORD(t, struct prov, s)->w, o); }
static IRawElementProviderSimpleVtbl sv = { s_qi, s_ar, s_rl, s_opt, s_pat, s_val, s_hostp };
static HRESULT WINAPI f_nav(IRawElementProviderFragment *t, enum NavigateDirection d, IRawElementProviderFragment **o) { *o = 0; return S_OK; }
static HRESULT WINAPI f_rid(IRawElementProviderFragment *t, SAFEARRAY **o) { *o = 0; return S_OK; }
static HRESULT WINAPI f_rect(IRawElementProviderFragment *t, struct UiaRect *o) { o->left = o->top = 0; o->width = o->height = 10; return S_OK; }
static HRESULT WINAPI f_emb(IRawElementProviderFragment *t, SAFEARRAY **o) { *o = 0; return S_OK; }
static HRESULT WINAPI f_foc(IRawElementProviderFragment *t) { return S_OK; }
static HRESULT WINAPI f_root(IRawElementProviderFragment *t, IRawElementProviderFragmentRoot **o) { *o = &CONTAINING_RECORD(t, struct prov, f)->r; return S_OK; }
static IRawElementProviderFragmentVtbl fv = { f_qi, f_ar, f_rl, f_nav, f_rid, f_rect, f_emb, f_foc, f_root };
static HRESULT WINAPI r_pt(IRawElementProviderFragmentRoot *t, double x, double y, IRawElementProviderFragment **o) { *o = 0; return S_OK; }
static HRESULT WINAPI r_foc(IRawElementProviderFragmentRoot *t, IRawElementProviderFragment **o) { *o = 0; return S_OK; }
static IRawElementProviderFragmentRootVtbl rv = { r_qi, r_ar, r_rl, r_pt, r_foc };
static HRESULT WINAPI a_add(IRawElementProviderAdviseEvents *t, EVENTID e, SAFEARRAY *s) { printf("  window %d is told that somebody listens to event %d\n", CONTAINING_RECORD(t, struct prov, a)->id, e); fflush(stdout); InterlockedIncrement(&advised); return S_OK; }
static HRESULT WINAPI a_rem(IRawElementProviderAdviseEvents *t, EVENTID e, SAFEARRAY *s) { return S_OK; }
static IRawElementProviderAdviseEventsVtbl av = { a_qi, a_ar, a_rl, a_add, a_rem };
static LRESULT CALLBACK wp(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if (m == WM_GETOBJECT && (DWORD)b == (DWORD)UiaRootObjectId) for (int i = 0; i < 2; i++) if (p[i].w == w) { printf("  window %d asked for its provider\n", i + 1); fflush(stdout); return return_provider(w, a, b, &p[i].s); }
    return DefWindowProcA(w, m, a, b);
}
static void pump(int ms) { MSG m; DWORD t = GetTickCount(); while (GetTickCount() - t < ms) { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m); Sleep(10); } }
static DWORD WINAPI dog(void *x) { int i, s = 0, n = 0; for (i = 0; i < 600; i++) { Sleep(100); if (stage == s) { if (stage && stage < 100 && ++n > 50) { printf("RESULT frozen while raising the focus event of step %d\n", s); fflush(stdout); TerminateProcess(GetCurrentProcess(), 1); } } else { s = stage; n = 0; } } return 0; }
static void make(int i, DWORD style, const char *n, HWND owner)
{
    p[i].s.lpVtbl = &sv; p[i].f.lpVtbl = &fv; p[i].r.lpVtbl = &rv; p[i].a.lpVtbl = &av; p[i].id = i + 1;
    p[i].w = CreateWindowExA(0, "focusevent", n, style, 100 + 50 * i, 100, 300, 200, owner, 0, 0, 0); ShowWindow(p[i].w, SW_SHOW); SetFocus(p[i].w);
}
int main(int c, char **v)
{
    WNDCLASSA k = { 0, wp, 0, 0, 0, 0, 0, 0, 0, "focusevent" }; int i; HRESULT hr;
    HMODULE u = LoadLibraryA("uiautomationcore.dll"); host_provider = (void *)GetProcAddress(u, "UiaHostProviderFromHwnd"); return_provider = (void *)GetProcAddress(u, "UiaReturnRawElementProvider"); raise_event = (void *)GetProcAddress(u, "UiaRaiseAutomationEvent");
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); RegisterClassA(&k); CreateThread(0, 0, dog, 0, 0, 0);
    p[0].advise = c > 1 && atoi(v[1]); p[1].advise = 1;
    make(0, WS_OVERLAPPEDWINDOW, "first", 0); pump(4000);
    stage = 1; hr = raise_event(&p[0].s, UIA_AutomationFocusChangedEventId); printf("event of the first window: %lx\n", hr); stage = 100; pump(1000);
    make(1, WS_POPUP, "popup", p[0].w); pump(4000);
    for (i = 0; i < 5; i++) { stage = 2 + i; hr = raise_event(&p[1].s, UIA_AutomationFocusChangedEventId); stage = 100 + i; pump(100); }
    printf("event of the popup: %lx\ntold %ld times\nRESULT not frozen\n", hr, advised); return 0;
}
