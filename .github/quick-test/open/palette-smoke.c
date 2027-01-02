#include <windows.h>
#include <stdio.h>
/* A window that says yes to the question about the palette gets the focus, while two threads with a window do not read their messages: PowerPoint does this when it opens.
 * Wine used to tell every window about the palette, which no screen of today has, and waited 2 seconds for each of the two. */
static int asked, changing, yes;
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { if (m == WM_QUERYNEWPALETTE) { asked++; return yes; } if (m == WM_PALETTEISCHANGING) changing++; return DefWindowProcW(w, m, a, b); }
static DWORD WINAPI deaf(void *e) { MSG m; CreateWindowW(L"pal", L"deaf", WS_POPUP, 0, 0, 10, 10, 0, 0, 0, 0); while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); MsgWaitForMultipleObjects(0, 0, FALSE, 100, QS_ALLINPUT); SetEvent(e); Sleep(INFINITE); return 0; }
int main(void)
{
    WNDCLASSW c = {0}; HANDLE e = CreateEventW(0, 0, 0, 0); HWND w; ULONGLONG t; int i; HDC dc = GetDC(0); MSG m;
    c.lpfnWndProc = proc; c.lpszClassName = L"pal"; RegisterClassW(&c);
    for (i = 0; i < 2; i++) { CreateThread(0, 0, deaf, e, 0, 0); WaitForSingleObject(e, 5000); }
    w = CreateWindowW(L"pal", L"main", WS_OVERLAPPEDWINDOW, 50, 50, 300, 200, 0, 0, 0, 0); CreateWindowW(L"pal", L"second", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 400, 50, 300, 200, 0, 0, 0, 0);
    while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    ShowWindow(w, SW_SHOWNOACTIVATE); asked = changing = 0; yes = 1; t = GetTickCount64(); SetFocus(w); t = GetTickCount64() - t;
    printf("  SetFocus took %llu ms, palette of the screen %s, questions about the palette %d\n", t, GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE ? "yes" : "no", asked);
    if (GetFocus() != w || GetActiveWindow() != w) printf("RESULT the focus is not in the window\n"); else printf("RESULT %s\n", t < 1000 ? "no wait" : "waited");
    fflush(stdout); TerminateProcess(GetCurrentProcess(), 0); return 0;
}
