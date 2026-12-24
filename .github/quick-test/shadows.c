/* Office's pattern: a managed window with four layered shadow windows around it, then a full-screen window. */
#include <windows.h>
#include <stdio.h>
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l)
{ if (m == WM_ERASEBKGND) { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(GetPropW(h, L"white") ? WHITE_BRUSH : LTGRAY_BRUSH)); return 1; } return DefWindowProcW(h, m, w, l); }
static void pump(int ms) { DWORD e = GetTickCount() + ms; MSG m; while ((int)(e - GetTickCount()) > 0) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(10); } }
static HWND border[4];
static void place(int i, HWND after, RECT r)
{
    RECT b[4] = {{r.left - 8, r.top - 8, r.right + 8, r.top}, {r.left - 8, r.bottom, r.right + 8, r.bottom + 8}, {r.left - 8, r.top, r.left, r.bottom}, {r.right, r.top, r.right + 8, r.bottom}};
    int w = b[i].right - b[i].left, h = b[i].bottom - b[i].top; HDC s = GetDC(0), dc = CreateCompatibleDC(s); BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32}}; void *bits; HBITMAP bm = CreateDIBSection(dc, &bi, 0, &bits, 0, 0);
    POINT p = {b[i].left, b[i].top}, z = {0, 0}; SIZE sz = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA}; int k;
    for (k = 0; k < w * h; k++) ((DWORD *)bits)[k] = 0x40000000;
    SelectObject(dc, bm); UpdateLayeredWindow(border[i], s, &p, &sz, dc, &z, 0, &bf, ULW_ALPHA);
    SetWindowPos(border[i], after, p.x, p.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW); DeleteDC(dc); DeleteObject(bm); ReleaseDC(0, s);
}
int main(void)
{
    WNDCLASSW c = {0}; HWND m, s; RECT r = {200, 150, 700, 500}; int i, round;
    c.lpfnWndProc = wp; c.hInstance = GetModuleHandleW(0); c.lpszClassName = L"PPTFrameClass"; RegisterClassW(&c);
    c.lpszClassName = L"MSO_BORDEREFFECT_WINDOW_CLASS"; RegisterClassW(&c); c.lpszClassName = L"screenClass"; RegisterClassW(&c);
    m = CreateWindowExW(0, L"PPTFrameClass", L"main", WS_POPUP | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN, r.left, r.top, r.right - r.left, r.bottom - r.top, 0, 0, c.hInstance, 0);
    for (i = 0; i < 4; i++) border[i] = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"MSO_BORDEREFFECT_WINDOW_CLASS", L"", WS_POPUP, 0, 0, 1, 1, 0, 0, c.hInstance, 0);
    ShowWindow(m, SW_SHOW); GetWindowRect(m, &r); for (i = 0; i < 4; i++) place(i, m, r);
    pump(2500); printf("STEP normal\n"); fflush(stdout); pump(2500);
    for (round = 0; round < 2; round++)
    {
        s = CreateWindowExW(0, L"screenClass", L"show", WS_POPUP | WS_CLIPCHILDREN, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), m, 0, c.hInstance, 0);
        SetPropW(s, L"white", (HANDLE)1); ShowWindow(s, SW_SHOW); SetForegroundWindow(s);
        for (i = 0; i < 4; i++) place(i, m, r);   /* Office repaints them when the window loses the focus */
        pump(2500); printf("STEP show%d\n", round); fflush(stdout); pump(2500);
        if (round) ShowWindow(s, SW_HIDE);
        DestroyWindow(s); SetForegroundWindow(m); pump(2500); printf("STEP back%d\n", round); fflush(stdout); pump(2500);
    }
    return 0;
}
