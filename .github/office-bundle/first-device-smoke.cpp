/* How long a program waits for its first Direct2D device, and the picture of some shapes drawn with it.
 * d2d1 used to compile its own shaders in each program: about half a second of every opening of Word, Excel and PowerPoint. */
#include <initguid.h>
#include <windows.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <stdio.h>
#define T(e) do { HRESULT h_ = (e); if (FAILED(h_)) { printf("failed: %s %#lx\n", #e, h_); return 1; } } while (0)
int main()
{
    ID3D11Device *d; IDXGIDevice *g; ID2D1Factory1 *f; ID2D1Device *dev; ID2D1DeviceContext *c; LARGE_INTEGER q, a, b; ID3D11Texture2D *t, *s; IDXGISurface *su; ID2D1Bitmap1 *bm; ID2D1SolidColorBrush *br; ID3D11DeviceContext *im;
    D3D11_TEXTURE2D_DESC td = { 256, 256, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 }; D2D1_COLOR_F col = { 0.2f, 0.5f, 0.9f, 0.7f }, bg = { 1, 1, 1, 1 }; D3D11_MAPPED_SUBRESOURCE m; unsigned h = 2166136261u, x, y, n = 0;
    ID2D1PathGeometry1 *p; ID2D1GeometrySink *k; D2D1_BEZIER_SEGMENT bz = { { 30, 10 }, { 200, 20 }, { 220, 220 } }; D2D1_ARC_SEGMENT ar = { { 40, 200 }, { 90, 60 }, 20, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL }; D2D1_POINT_2F p0 = { 20, 20 }; D2D1_ELLIPSE e = { { 128, 128 }, 70, 40 }; D2D1_RECT_F r = { 10.5f, 60.3f, 90.2f, 120.9f };
    QueryPerformanceFrequency(&q);
    T(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT, NULL, 0, D3D11_SDK_VERSION, &d, NULL, &im)); T(d->QueryInterface(IID_IDXGIDevice, (void **)&g));
    T(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_ID2D1Factory1, NULL, (void **)&f));
    QueryPerformanceCounter(&a); T(f->CreateDevice(g, &dev)); T(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &c)); QueryPerformanceCounter(&b);
    printf("first Direct2D device: %.1f ms\n", (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart);
    printf("RESULT %s\n", (b.QuadPart - a.QuadPart) * 1000 / q.QuadPart < 150 ? "no shader was compiled" : "slow");
    T(d->CreateTexture2D(&td, NULL, &t)); T(t->QueryInterface(IID_IDXGISurface, (void **)&su)); T(c->CreateBitmapFromDxgiSurface(su, NULL, &bm)); c->SetTarget(bm);
    T(c->CreateSolidColorBrush(&col, NULL, &br)); T(f->CreatePathGeometry(&p)); T(p->Open(&k));
    k->BeginFigure(p0, D2D1_FIGURE_BEGIN_FILLED); k->AddBezier(&bz); k->AddArc(&ar); k->EndFigure(D2D1_FIGURE_END_CLOSED); T(k->Close());
    c->BeginDraw(); c->Clear(&bg); c->FillGeometry(p, br, NULL); c->DrawGeometry(p, br, 5, NULL); c->DrawEllipse(&e, br, 3, NULL); c->FillRectangle(&r, br); T(c->EndDraw(NULL, NULL));
    td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ; T(d->CreateTexture2D(&td, NULL, &s)); im->CopyResource(s, t); T(im->Map(s, 0, D3D11_MAP_READ, 0, &m));
    for (y = 0; y < 256; y++) for (x = 0; x < 1024; x++) { BYTE v = ((BYTE *)m.pData)[y * m.RowPitch + x]; h = (h ^ v) * 16777619u; if (x % 4 == 2 && v != 255) n++; }
    printf("  picture %08x, %u points painted\nRESULT %s\n", h, n, n > 37000 && n < 39000 ? "the shapes were drawn" : "wrong picture"); fflush(stdout); TerminateProcess(GetCurrentProcess(), 0); return 0;
}
