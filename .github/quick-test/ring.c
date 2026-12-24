/* Office's pattern: a managed window with four layered shadow windows around it, then a full-screen window. */
#include <windows.h>
#include <stdio.h>
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l)
{ if (m == WM_NCCALCSIZE && w && !GetPropW(h, L"white")) return 0;
  if (m == WM_ERASEBKGND) { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(GetPropW(h, L"white") ? WHITE_BRUSH : LTGRAY_BRUSH)); return 1; } return DefWindowProcW(h, m, w, l); }
static void pump(int ms) { DWORD e = GetTickCount() + ms; MSG m; while ((int)(e - GetTickCount()) > 0) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } }
static HWND border[4], main_wnd;
static int clicks, noact;
static void place(int i, HWND after, RECT r);
/* like Office: the shadow windows are the handles for resizing, and they follow the main window */
static LRESULT CALLBACK bp(HWND h, UINT m, WPARAM w, LPARAM l)
{
    static const int hit[4] = {HTTOP, HTBOTTOM, HTLEFT, HTRIGHT}; int i;
    for (i = 0; i < 4 && border[i] != h; i++);
    if (m == WM_NCHITTEST && i < 4) return hit[i];
    if (m == WM_MOUSEACTIVATE && noact) return MA_NOACTIVATE;
    if (m == WM_NCLBUTTONDOWN) { clicks++; LRESULT z; DWORD t = GetTickCount(); printf("GRIP %d\n", (int)w); fflush(stdout); z = SendMessageW(main_wnd, m, w, l); printf("GRIP END %d ms\n", (int)(GetTickCount() - t)); fflush(stdout); return z; }
    return DefWindowProcW(h, m, w, l);
}
static LRESULT CALLBACK mp(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_WINDOWPOSCHANGED && h == main_wnd) { RECT r; int i; GetWindowRect(h, &r); if (IsWindowVisible(h)) for (i = 0; i < 4; i++) if (border[i]) place(i, h, r); printf("RECT %d %d %d %d\n", (int)r.left, (int)r.top, (int)r.right, (int)r.bottom); fflush(stdout); }
    if (m == WM_ACTIVATE) { printf("ACTIVE %d\n", (int)LOWORD(w)); fflush(stdout); }
    return wp(h, m, w, l);
}
static void place(int i, HWND after, RECT r)
{
    RECT b[4] = {{r.left - 8, r.top - 8, r.right + 8, r.top}, {r.left - 8, r.bottom, r.right + 8, r.bottom + 8}, {r.left - 8, r.top, r.left, r.bottom}, {r.right, r.top, r.right + 8, r.bottom}};
    int w = b[i].right - b[i].left, h = b[i].bottom - b[i].top; HDC s = GetDC(0), dc = CreateCompatibleDC(s); BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32}}; void *bits; HBITMAP bm = CreateDIBSection(dc, &bi, 0, &bits, 0, 0);
    POINT p = {b[i].left, b[i].top}, z = {0, 0}; SIZE sz = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; int k;
    for (k = 0; k < w * h; k++) ((DWORD *)bits)[k] = 0x40000000;
    SelectObject(dc, bm); UpdateLayeredWindow(border[i], s, &p, &sz, dc, &z, 0, &bf, ULW_ALPHA);
    SetWindowPos(border[i], after, p.x, p.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW); DeleteDC(dc); DeleteObject(bm); ReleaseDC(0, s);
}
int main(int argc, char **argv)
{
    WNDCLASSW c = {0}; HWND m, s; RECT r = {200, 150, 700, 500}; int i, secs = argc > 1 ? atoi(argv[1]) : 40; noact = argc > 2;
    c.lpfnWndProc = mp; c.hInstance = GetModuleHandleW(0); c.lpszClassName = L"PPTFrameClass"; c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); RegisterClassW(&c);
    c.lpfnWndProc = bp; c.lpszClassName = L"MSO_BORDEREFFECT_WINDOW_CLASS"; RegisterClassW(&c); c.lpfnWndProc = wp; c.lpszClassName = L"screenClass"; RegisterClassW(&c);
    m = main_wnd = CreateWindowExW(0, L"PPTFrameClass", L"main", WS_POPUP | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN, r.left, r.top, r.right - r.left, r.bottom - r.top, 0, 0, c.hInstance, 0);
    for (i = 0; i < 4; i++) border[i] = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"MSO_BORDEREFFECT_WINDOW_CLASS", L"", WS_POPUP, 0, 0, 1, 1, 0, 0, c.hInstance, 0);
    ShowWindow(m, SW_SHOW); GetWindowRect(m, &r); for (i = 0; i < 4; i++) place(i, m, r);
    if (GetDC(border[0])) { HDC d = GetDC(border[0]); RECT q = {0, 0, 20, 20}; FillRect(d, &q, (HBRUSH)GetStockObject(BLACK_BRUSH)); BitBlt(d, 0, 0, 5, 5, d, 1, 1, SRCCOPY); ReleaseDC(border[0], d); }  /* must do no harm */
    printf("READY\n"); fflush(stdout); pump(secs * 1000);
    s = CreateWindowExW(0, L"screenClass", L"show", WS_POPUP | WS_CLIPCHILDREN, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), m, 0, c.hInstance, 0);
    SetPropW(s, L"white", (HANDLE)1); ShowWindow(s, SW_SHOW); SetForegroundWindow(s); GetWindowRect(m, &r); for (i = 0; i < 4; i++) place(i, m, r);
    pump(2500); printf("STEP show\n"); fflush(stdout); pump(4000); DestroyWindow(s); SetForegroundWindow(m); pump(2000); printf("STEP back\n"); fflush(stdout); pump(3000);
    return 0;
}
