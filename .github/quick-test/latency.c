/* PowerPoint's pattern: a Direct3D 10.1 device, a flip swapchain with the waitable object, Direct2D drawing, Present1. */
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <stdio.h>
#include <d3d10_1.h>
#include <d3d11_1.h>
#include <dxgi1_3.h>
static int bad;
#define CK(c, ...) do { int _ok = !!(c); printf("%s ", _ok ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (!_ok) bad++; } while (0)
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }
int main(int argc, char **argv)
{
    WNDCLASSW wc = {0}; HWND w; HRESULT hr; UINT lat = 77, i; HANDLE a, b; DWORD r; MSG msg;
    ID3D10Device1 *d10 = NULL; ID3D11Device *d11 = NULL; IUnknown *dev; IDXGIDevice *dx; IDXGIAdapter *ad; IDXGIFactory2 *f;
    IDXGISwapChain1 *s1; IDXGISwapChain2 *s2; DXGI_SWAP_CHAIN_DESC1 d = {0}, got; int k;
    static const float colour[4] = {0.0f, 0.5f, 1.0f, 1.0f};
    wc.lpfnWndProc = wp; wc.lpszClassName = L"screenClass"; wc.hInstance = GetModuleHandleW(NULL); RegisterClassW(&wc);
    w = CreateWindowExW(WS_EX_TOPMOST, L"screenClass", L"show", WS_POPUP | WS_VISIBLE, 0, 0, 640, 480, NULL, NULL, wc.hInstance, NULL);
    for (k = 0; k < 2; k++)
    {
        printf("--- %s\n", k ? "Direct3D 11" : "Direct3D 10.1");
        if (!k) hr = ((HRESULT (WINAPI *)(IDXGIAdapter *, D3D10_DRIVER_TYPE, HMODULE, UINT, D3D10_FEATURE_LEVEL1, UINT, ID3D10Device1 **))(void *)GetProcAddress(LoadLibraryA("d3d10_1.dll"), "D3D10CreateDevice1"))(NULL, D3D10_DRIVER_TYPE_HARDWARE, NULL, D3D10_CREATE_DEVICE_BGRA_SUPPORT, D3D10_FEATURE_LEVEL_10_0, D3D10_1_SDK_VERSION, &d10);
        else hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT, NULL, 0, D3D11_SDK_VERSION, &d11, NULL, NULL);
        CK(hr == S_OK, "device %#lx", hr); if (hr) return 1;
        dev = k ? (IUnknown *)d11 : (IUnknown *)d10;
        IUnknown_QueryInterface(dev, &IID_IDXGIDevice, (void **)&dx); IDXGIDevice_GetAdapter(dx, &ad); IDXGIAdapter_GetParent(ad, &IID_IDXGIFactory2, (void **)&f);
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2;
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; d.Scaling = DXGI_SCALING_STRETCH;
        /* without the flag */
        d.Flags = 0; hr = IDXGIFactory2_CreateSwapChainForHwnd(f, dev, w, &d, NULL, NULL, &s1); CK(hr == S_OK, "plain swapchain %#lx", hr);
        IDXGISwapChain1_QueryInterface(s1, &IID_IDXGISwapChain2, (void **)&s2); IDXGISwapChain1_Release(s1);
        CK(IDXGISwapChain2_SetMaximumFrameLatency(s2, 1) == DXGI_ERROR_INVALID_CALL, "plain: set latency refused");
        CK(IDXGISwapChain2_GetMaximumFrameLatency(s2, &lat) == DXGI_ERROR_INVALID_CALL && lat == 77, "plain: get latency refused");
        CK(!IDXGISwapChain2_GetFrameLatencyWaitableObject(s2), "plain: no object");
        CK(!IDXGISwapChain2_Release(s2), "plain: freed");
        /* with it */
        d.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
        hr = IDXGIFactory2_CreateSwapChainForHwnd(f, dev, w, &d, NULL, NULL, &s1); CK(hr == S_OK, "swapchain with the object %#lx", hr);
        IDXGISwapChain1_QueryInterface(s1, &IID_IDXGISwapChain2, (void **)&s2); IDXGISwapChain1_Release(s1);
        hr = IDXGISwapChain2_SetMaximumFrameLatency(s2, 1); CK(hr == S_OK, "set latency 1: %#lx", hr);
        a = IDXGISwapChain2_GetFrameLatencyWaitableObject(s2); b = IDXGISwapChain2_GetFrameLatencyWaitableObject(s2);
        CK(a && b && a != b, "a new handle each time"); CloseHandle(b);
        CK(!IDXGISwapChain2_GetDesc1(s2, &got) && got.Flags == d.Flags, "flags in the description %#x", got.Flags);
        CK(!WaitForSingleObject(a, 0), "first frame may start"); CK(WaitForSingleObject(a, 0) == WAIT_TIMEOUT, "second one must wait");
        CK(IDXGISwapChain2_SetMaximumFrameLatency(s2, 0) == DXGI_ERROR_INVALID_CALL, "latency 0 refused");
        CK(!IDXGISwapChain2_SetMaximumFrameLatency(s2, 3) && !WaitForSingleObject(a, 0) && !WaitForSingleObject(a, 0) && WaitForSingleObject(a, 50) == WAIT_TIMEOUT, "latency 3 gives two more");
        CK(!IDXGISwapChain2_SetMaximumFrameLatency(s2, 1) && WaitForSingleObject(a, 50) == WAIT_TIMEOUT, "back to 1");
        for (i = 0, r = 0; i < 200; i++)
        {
            DXGI_PRESENT_PARAMETERS pp = {0};
            if (!k) { ID3D10Texture2D *t; ID3D10RenderTargetView *v; IDXGISwapChain2_GetBuffer(s2, 0, &IID_ID3D10Texture2D, (void **)&t);
                ID3D10Device1_CreateRenderTargetView(d10, (ID3D10Resource *)t, NULL, &v); ID3D10Device1_ClearRenderTargetView(d10, v, colour); ID3D10RenderTargetView_Release(v); ID3D10Texture2D_Release(t); }
            else { ID3D11Texture2D *t; ID3D11RenderTargetView *v; ID3D11DeviceContext *c; IDXGISwapChain2_GetBuffer(s2, 0, &IID_ID3D11Texture2D, (void **)&t);
                ID3D11Device_CreateRenderTargetView(d11, (ID3D11Resource *)t, NULL, &v); ID3D11Device_GetImmediateContext(d11, &c); ID3D11DeviceContext_ClearRenderTargetView(c, v, colour); ID3D11DeviceContext_Release(c); ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(t); }
            hr = IDXGISwapChain2_Present1(s2, 0, 0, &pp); if (hr) r++; if (WaitForSingleObject(a, 1000)) r += 1000;
            while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        }
        CK(!r, "200 frames presented and waited for (%lu)", r); CK(WaitForSingleObject(a, 50) == WAIT_TIMEOUT, "no extra frame");
        hr = IDXGISwapChain2_ResizeBuffers(s2, 0, 320, 240, DXGI_FORMAT_UNKNOWN, d.Flags); CK(!hr, "resize %#lx", hr);
        CK(IDXGISwapChain2_Present(s2, 0, DXGI_PRESENT_TEST) == S_OK && WaitForSingleObject(a, 50) == WAIT_TIMEOUT, "a test present does not count");
        ShowWindow(w, SW_MINIMIZE); hr = IDXGISwapChain2_Present(s2, 0, 0); CK(!WaitForSingleObject(a, 1000), "minimized window does not block (%#lx)", hr); ShowWindow(w, SW_RESTORE);
        IDXGISwapChain2_Present(s2, 0, 0); Sleep(300);
        CK(!IDXGISwapChain2_Release(s2), "freed"); CloseHandle(a);
    }
    printf("RESULT %d failures\n", bad); return bad;
}
