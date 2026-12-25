#define COBJMACROS
#define INITGUID
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "windef.h"
#include "winbase.h"
#include "wingdi.h"
#include "winuser.h"
#include "winstring.h"
#include "roapi.h"
#include "d3d11.h"
#include "d2d1_1.h"
#include "dxgi.h"
#define WIDL_using_Windows_Foundation
#define WIDL_using_Windows_Foundation_Collections
#include "windows.foundation.h"
#define WIDL_using_Windows_Graphics_Effects
#include "windows.graphics.effects.h"
#define WIDL_using_Windows_Foundation_Numerics
#include "windows.foundation.numerics.h"
#define WIDL_using_Windows_Graphics
#include "windows.graphics.h"
#define WIDL_using_Windows_UI
#include "windows.ui.h"
#define WIDL_using_Windows_UI_Core
#define WIDL_using_Windows_UI_Composition
#include "windows.ui.composition.h"
#define WIDL_using_Windows_UI_Composition_Core
#include "windows.ui.composition.core.h"
#define WIDL_using_Windows_UI_Composition_Desktop
#include "windows.ui.composition.desktop.h"
#include "windows.ui.composition.interop.h"
#include "priv.h"

#define CHECK(x) do { HRESULT hr_ = (x); if (FAILED(hr_)) { printf( "FAIL %s:%d %#lx %s\n", __FILE__, __LINE__, hr_, #x ); fflush( stdout ); ExitProcess( 1 ); } } while (0)

static ICompositor *comp;
static struct compositor2_iface *comp2;
static struct compositor4_iface *comp4;
static struct compositor5_iface *comp5;
static struct compositor6_iface *comp6;
static ICompositorController *controller;
static ICompositionGraphicsDevice *gdev;
static ICompositionGraphicsDevice2 *gdev2;
static ID3D11Device *d3d;
static ID2D1Device *d2d;
static ICompositionPropertySet *props;
static HSTRING str( const WCHAR *t ) { HSTRING h; WindowsCreateString( t, wcslen( t ), &h ); return h; }

static unsigned int seed = 1;
static unsigned int rnd( unsigned int n ) { seed = seed * 1103515245 + 12345; return ((seed >> 16) & 0x7fff) % n; }
static FLOAT rf( FLOAT a, FLOAT b ) { return a + (b - a) * rnd( 1000 ) / 1000.0f; }
static struct Color rc(void) { struct Color c; c.A = 80 + rnd( 176 ); c.R = rnd( 256 ); c.G = rnd( 256 ); c.B = rnd( 256 ); return c; }

#define MAXV 64
static struct vis { IVisual *v; ISpriteVisual *sprite; ICompositionBrush *brush; int kind;
    ICompositionDrawingSurface *surface; int sw, sh; BOOL virt; ICompositionColorBrush *color;
    struct gradient_iface *grad; struct gradient_iface *stop; struct nine_grid_brush_iface *nine;
    ICompositionRectangleGeometry *rect; ICompositionSpriteShape *shape; IInsetClip *clip; int layer; BOOL out; } vis[MAXV];
static int nvis;
#define LAYERS 4
static IContainerVisual *roots[LAYERS];
static ICompositionTarget *targets[LAYERS];
static HWND wins[2];

static void paint_surface( struct vis *v, BOOL all )
{
    ICompositionDrawingSurfaceInterop *interop;
    ID2D1DeviceContext *dc;
    ID2D1SolidColorBrush *brush;
    POINT off;
    RECT r = {0, 0, v->sw, v->sh};
    D2D1_COLOR_F c = {rf(0,1), rf(0,1), rf(0,1), rf(0.3f,1)};
    D2D1_RECT_F f;
    struct Color dummy = rc();
    (void)dummy;

    if (!all) { r.left = rnd( v->sw / 2 ); r.top = rnd( v->sh / 2 ); r.right = r.left + 1 + rnd( v->sw / 2 - 1 ); r.bottom = r.top + 1 + rnd( v->sh / 2 - 1 ); }
    CHECK( ICompositionDrawingSurface_QueryInterface( v->surface, &IID_ICompositionDrawingSurfaceInterop, (void **)&interop ) );
    CHECK( ICompositionDrawingSurfaceInterop_BeginDraw( interop, &r, &IID_ID2D1DeviceContext, (void **)&dc, &off ) );
    f.left = off.x + 2; f.top = off.y + 2; f.right = off.x + r.right - r.left - 2; f.bottom = off.y + r.bottom - r.top - 2;
    CHECK( ID2D1DeviceContext_CreateSolidColorBrush( dc, &c, NULL, &brush ) );
    ID2D1DeviceContext_FillRectangle( dc, &f, (ID2D1Brush *)brush );
    ID2D1SolidColorBrush_Release( brush );
    ID2D1DeviceContext_Release( dc );
    CHECK( ICompositionDrawingSurfaceInterop_EndDraw( interop ) );
    ICompositionDrawingSurfaceInterop_Release( interop );
}

static void make_surface( struct vis *v, BOOL virt )
{
    ICompositionSurfaceBrush *sb;
    ICompositionSurface *surface;
    v->sw = 40 + rnd( 260 ); v->sh = 40 + rnd( 200 ); v->virt = virt;
    if (virt)
    {
        struct SizeInt32 s = {v->sw, v->sh};
        ICompositionVirtualDrawingSurface *vs;
        CHECK( ICompositionGraphicsDevice2_CreateVirtualDrawingSurface( gdev2, s, DirectXPixelFormat_B8G8R8A8UIntNormalized,
                DirectXAlphaMode_Premultiplied, &vs ) );
        CHECK( ICompositionVirtualDrawingSurface_QueryInterface( vs, &IID_ICompositionDrawingSurface, (void **)&v->surface ) );
        ICompositionVirtualDrawingSurface_Release( vs );
    }
    else
    {
        Size s = {v->sw, v->sh};
        CHECK( ICompositionGraphicsDevice_CreateDrawingSurface( gdev, s, DirectXPixelFormat_B8G8R8A8UIntNormalized,
                DirectXAlphaMode_Premultiplied, &v->surface ) );
    }
    paint_surface( v, TRUE );
    CHECK( ICompositionDrawingSurface_QueryInterface( v->surface, &IID_ICompositionSurface, (void **)&surface ) );
    CHECK( ICompositor_CreateSurfaceBrushWithSurface( comp, surface, &sb ) );
    ICompositionSurfaceBrush_put_Stretch( sb, rnd( 4 ) );
    CHECK( ICompositionSurfaceBrush_QueryInterface( sb, &IID_ICompositionBrush, (void **)&v->brush ) );
    ICompositionSurface_Release( surface );
    ICompositionSurfaceBrush_Release( sb );
}

static void add_visual(void)
{
    struct vis *v = &vis[nvis];
    IVisualCollection *children;
    IInspectable *insp;
    struct Vector3 off = {rf( -20, 400 ), rf( -20, 280 ), 0};
    struct Vector2 size = {rf( 30, 260 ), rf( 30, 200 )};

    if (nvis == MAXV) return;
    memset( v, 0, sizeof(*v) );
    v->kind = nvis < 7 ? nvis : rnd( 7 );
    v->layer = rnd( LAYERS );
    if (v->kind == 5)
    {
        IShapeVisual *shape_visual;
        IVector_CompositionShape *shapes;
        ICompositionGeometry *geometry;
        ICompositionShape *shape;
        struct Vector2 rs = {rf( 20, 200 ), rf( 20, 150 )}, ro = {rf( 0, 30 ), rf( 0, 30 )};
        CHECK( comp5->lpVtbl->CreateShapeVisual( comp5, &insp ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_IShapeVisual, (void **)&shape_visual ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_IVisual, (void **)&v->v ) );
        IInspectable_Release( insp );
        CHECK( comp5->lpVtbl->CreateRectangleGeometry( comp5, &insp ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionRectangleGeometry, (void **)&v->rect ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionGeometry, (void **)&geometry ) );
        IInspectable_Release( insp );
        ICompositionRectangleGeometry_put_Size( v->rect, rs );
        ICompositionRectangleGeometry_put_Offset( v->rect, ro );
        CHECK( comp5->lpVtbl->CreateSpriteShapeWithGeometry( comp5, (IInspectable *)geometry, &insp ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionSpriteShape, (void **)&v->shape ) );
        CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionShape, (void **)&shape ) );
        IInspectable_Release( insp );
        CHECK( ICompositor_CreateColorBrushWithColor( comp, rc(), &v->color ) );
        CHECK( ICompositionColorBrush_QueryInterface( v->color, &IID_ICompositionBrush, (void **)&v->brush ) );
        CHECK( ICompositionSpriteShape_put_FillBrush( v->shape, v->brush ) );
        CHECK( IShapeVisual_get_Shapes( shape_visual, &shapes ) );
        CHECK( IVector_CompositionShape_Append( shapes, shape ) );
    }
    else
    {
        CHECK( ICompositor_CreateSpriteVisual( comp, &v->sprite ) );
        CHECK( ISpriteVisual_QueryInterface( v->sprite, &IID_IVisual, (void **)&v->v ) );
        switch (v->kind)
        {
        case 0:
            CHECK( ICompositor_CreateColorBrushWithColor( comp, rc(), &v->color ) );
            CHECK( ICompositionColorBrush_QueryInterface( v->color, &IID_ICompositionBrush, (void **)&v->brush ) );
            break;
        case 1: make_surface( v, FALSE ); break;
        case 2: make_surface( v, TRUE ); break;
        case 3:
        {
            ICompositionBrush *source;
            make_surface( v, FALSE );
            source = v->brush;
            CHECK( comp2->lpVtbl->CreateNineGridBrush( comp2, &insp ) );
            CHECK( IInspectable_QueryInterface( insp, &composition_nine_grid_brush_iid, (void **)&v->nine ) );
            CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionBrush, (void **)&v->brush ) );
            v->nine->lpVtbl->SetInsets( v->nine, 8 );
            v->nine->lpVtbl->put_Source( v->nine, source );
            break;
        }
        case 4:
        {
            struct gradient_iface *stops, *base;
            struct Vector2 end = {1, 1};
            int i;
            CHECK( comp4->lpVtbl->CreateLinearGradientBrush( comp4, &insp ) );
            CHECK( IInspectable_QueryInterface( insp, &gradient_linear_iid, (void **)&v->grad ) );
            CHECK( IInspectable_QueryInterface( insp, &gradient_gradient_iid, (void **)&base ) );
            CHECK( IInspectable_QueryInterface( insp, &IID_ICompositionBrush, (void **)&v->brush ) );
            ((const struct gradient_linear_vtbl *)v->grad->lpVtbl)->put_EndPoint( v->grad, end );
            CHECK( ((const struct gradient_gradient_vtbl *)base->lpVtbl)->get_ColorStops( base, &stops ) );
            for (i = 0; i < 2; i++)
            {
                IInspectable *stop;
                CHECK( comp4->lpVtbl->CreateColorGradientStopWithOffsetAndColor( comp4, i, rc(), &stop ) );
                CHECK( IInspectable_QueryInterface( stop, &gradient_stop_iid, (void **)&v->stop ) );
                {
                    struct gradient_iface *vec;
                    CHECK( ((const struct gradient_vector_vtbl *)stops->lpVtbl)->QueryInterface( stops, &gradient_vector_iid, (void **)&vec ) );
                    CHECK( ((const struct gradient_vector_vtbl *)vec->lpVtbl)->Append( vec, v->stop ) );
                }
            }
            break;
        }
        case 6: /* redirect to another visual */
        {
            struct vis *s = &vis[rnd( 5 )];
            CHECK( comp6->lpVtbl->CreateRedirectVisualWithSourceVisual( comp6, (IInspectable *)s->v, &insp ) );
            IVisual_Release( v->v );
            CHECK( IInspectable_QueryInterface( insp, &IID_IVisual, (void **)&v->v ) );
            v->sprite = NULL;
            break;
        }
        }
        if (v->sprite) CHECK( ISpriteVisual_put_Brush( v->sprite, v->brush ) );
    }
    IVisual_put_Offset( v->v, off );
    IVisual_put_Size( v->v, size );
    CHECK( IContainerVisual_get_Children( roots[v->layer], &children ) );
    CHECK( IVisualCollection_InsertAtTop( children, v->v ) );
    IVisualCollection_Release( children );
    nvis++;
}

static const char *mutate(void)
{
    struct vis *v = &vis[rnd( nvis )];
    IVisualCollection *children;
    struct Vector3 v3 = {rf( -20, 400 ), rf( -20, 280 ), 0};
    struct Vector2 v2 = {rf( 30, 260 ), rf( 30, 200 )};

    switch (rnd( 26 ))
    {
    case 0: IVisual_put_Offset( v->v, v3 ); return "offset";
    case 1: IVisual_put_Size( v->v, v2 ); return "size";
    case 2: IVisual_put_Opacity( v->v, rf( 0.2f, 1 ) ); return "opacity";
    case 3: { boolean b; IVisual_get_IsVisible( v->v, &b ); IVisual_put_IsVisible( v->v, !b ); return "visible"; }
    case 4: if (v->color) { ICompositionColorBrush_put_Color( v->color, rc() ); return "color"; } break;
    case 5: case 6: case 7: if (v->surface) { paint_surface( v, FALSE ); return v->virt ? "virtual paint" : v->nine ? "nine paint" : "paint"; } break;
    case 8: if (v->nine) { v->nine->lpVtbl->SetInsets( v->nine, 1 + rnd( 20 ) ); return "insets"; } break;
    case 9: if (v->grad) { ((const struct gradient_linear_vtbl *)v->grad->lpVtbl)->put_EndPoint( v->grad, (struct Vector2){rf( 0.1f, 1 ), rf( 0.1f, 1 )} ); return "gradient end"; } break;
    case 10: if (v->stop) { ((const struct gradient_stop_vtbl *)v->stop->lpVtbl)->put_Color( v->stop, rc() ); return "gradient stop"; } break;
    case 11: if (v->rect) { ICompositionRectangleGeometry_put_Size( v->rect, v2 ); return "geometry"; } break;
    case 12: { struct Vector3 s = {rf( 0.5f, 1.6f ), rf( 0.5f, 1.6f ), 1}; IVisual_put_Scale( v->v, s ); return "scale"; }
    case 13:
        if (!v->clip) { ICompositionClip *clip; CHECK( ICompositor_CreateInsetClip( comp, &v->clip ) );
            CHECK( IInsetClip_QueryInterface( v->clip, &IID_ICompositionClip, (void **)&clip ) ); IVisual_put_Clip( v->v, clip ); }
        IInsetClip_put_LeftInset( v->clip, rf( 0, 40 ) ); IInsetClip_put_TopInset( v->clip, rf( 0, 40 ) ); return "clip";
    case 14:
        CHECK( IContainerVisual_get_Children( roots[v->layer], &children ) );
        if (v->out) IVisualCollection_InsertAtTop( children, v->v ); else IVisualCollection_Remove( children, v->v );
        v->out = !v->out; IVisualCollection_Release( children ); return v->out ? "remove" : "insert";
    case 15:
        if (v->surface && !v->virt) { ICompositionDrawingSurfaceInterop *interop; SIZE s;
            v->sw = 40 + rnd( 200 ); v->sh = 40 + rnd( 200 ); s.cx = v->sw; s.cy = v->sh;
            CHECK( ICompositionDrawingSurface_QueryInterface( v->surface, &IID_ICompositionDrawingSurfaceInterop, (void **)&interop ) );
            CHECK( ICompositionDrawingSurfaceInterop_Resize( interop, s ) ); ICompositionDrawingSurfaceInterop_Release( interop );
            if (rnd( 2 )) paint_surface( v, TRUE ); return "surface resize"; }
        break;
    case 16: return "nothing";
    case 17: if (nvis < MAXV) { add_visual(); return "add"; } break;
    case 18: { IVisual2 *v2i; struct vis *o = &vis[rnd( nvis )]; BOOL off = rnd( 3 ) == 0;
        if (FAILED(IVisual_QueryInterface( v->v, &IID_IVisual2, (void **)&v2i ))) break;
        IVisual2_put_ParentForTransform( v2i, off || o == v ? NULL : o->v ); IVisual2_Release( v2i ); return off ? "no transform parent" : "transform parent"; }
    case 19: { static const WCHAR *texts[] = {L"Vector3(p.X, p.X * 0.5, 0)", L"Vector3(this.CurrentValue.X, p.X, 0)", L"p.V + Vector3(5, 5, 0)"};
        IExpressionAnimation *e; ICompositionAnimation *a; ICompositionObject *o, *po;
        CHECK( ICompositor_CreateExpressionAnimationWithExpression( comp, str( texts[rnd( 3 )] ), &e ) );
        CHECK( IExpressionAnimation_QueryInterface( e, &IID_ICompositionAnimation, (void **)&a ) );
        CHECK( ICompositionPropertySet_QueryInterface( props, &IID_ICompositionObject, (void **)&po ) );
        CHECK( ICompositionAnimation_SetReferenceParameter( a, str( L"p" ), po ) );
        CHECK( IVisual_QueryInterface( v->v, &IID_ICompositionObject, (void **)&o ) );
        ICompositionObject_StartAnimation( o, str( L"Offset" ), a ); return "bind offset"; }
    case 20: case 21: CHECK( ICompositionPropertySet_InsertScalar( props, str( L"X" ), rf( 0, 300 ) ) );
        CHECK( ICompositionPropertySet_InsertVector3( props, str( L"V" ), v3 ) ); return "property";
    case 22: { struct Matrix4x4 m = {0}; m.M11 = m.M22 = rf( 0.7f, 1.3f ); m.M33 = m.M44 = 1; m.M41 = rf( -40, 40 ); m.M42 = rf( -40, 40 );
        IVisual_put_TransformMatrix( v->v, m ); return "matrix"; }
    case 23: { ICompositionObject *o; CHECK( IVisual_QueryInterface( v->v, &IID_ICompositionObject, (void **)&o ) );
        ICompositionObject_StopAnimation( o, str( L"Offset" ) ); return "unbind"; }
    case 24: if (v->surface) { ICompositionDrawingSurfaceInterop *interop;
        CHECK( ICompositionDrawingSurface_QueryInterface( v->surface, &IID_ICompositionDrawingSurfaceInterop, (void **)&interop ) );
        ICompositionDrawingSurfaceInterop_Scroll( interop, NULL, NULL, (int)rnd( 30 ) - 15, (int)rnd( 30 ) - 15 );
        ICompositionDrawingSurfaceInterop_Release( interop ); return "scroll"; } break;
    case 25: { IVisual2 *v2i; struct Vector2 r = {rf( 0, 0.4f ), rf( 0, 0.4f )}; CHECK( IVisual_QueryInterface( v->v, &IID_IVisual2, (void **)&v2i ) );
        IVisual2_put_RelativeSizeAdjustment( v2i, r ); IVisual2_Release( v2i ); return "relative size"; }
    }
    return "none";
}

static const char *window_change( int step )
{
    static BOOL hidden, noroot;
    switch (rnd( 40 ))
    {
    case 0: SetWindowPos( wins[0], 0, 0, 0, 420 + rnd( 120 ), 300 + rnd( 100 ), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE ); return "window size";
    case 1: SetWindowPos( wins[0], 0, 20 + rnd( 40 ), 20 + rnd( 40 ), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE ); return "window move";
    case 2: ShowWindow( wins[1], hidden ? SW_SHOWNOACTIVATE : SW_HIDE ); hidden = !hidden; return hidden ? "window hide" : "window show";
    case 3: { IVisual *r = NULL; if (noroot) IContainerVisual_QueryInterface( roots[1], &IID_IVisual, (void **)&r );
        ICompositionTarget_put_Root( targets[1], r ); noroot = !noroot; return noroot ? "root off" : "root on"; }
    case 4: RedrawWindow( wins[0], NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW ); return "redraw";
    case 5: SetWindowPos( wins[0], wins[1], 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ); return "z order";
    case 6: SetWindowPos( wins[1], wins[0], 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE ); return "z order 2";
    }
    return NULL;
}

static void pump(void) { MSG m; while (PeekMessageW( &m, 0, 0, 0, PM_REMOVE )) { TranslateMessage( &m ); DispatchMessageW( &m ); } }

static LRESULT CALLBACK wndproc( HWND hwnd, UINT msg, WPARAM wp, LPARAM lp )
{
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps; RECT r; HDC dc = BeginPaint( hwnd, &ps ); HBRUSH b = CreateSolidBrush( hwnd == wins[1] ? 0x60a040 : 0xc0b0a0 );
        GetClientRect( hwnd, &r ); FillRect( dc, &r, b ); DeleteObject( b ); EndPaint( hwnd, &ps ); return 0;
    }
    if (msg == WM_ERASEBKGND) return 1;
    return DefWindowProcW( hwnd, msg, wp, lp );
}

static unsigned long long shot( const char *dir, int step )
{
    static BYTE *bits; static HDC dc; static HBITMAP bmp;
    HDC screen = GetDC( 0 );
    unsigned long long h = 0xcbf29ce484222325ull;
    int i, n = 800 * 600;
    if (!dc)
    {
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), 800, -600, 1, 32, BI_RGB}};
        dc = CreateCompatibleDC( 0 ); bmp = CreateDIBSection( dc, &bi, 0, (void **)&bits, 0, 0 ); SelectObject( dc, bmp );
    }
    BitBlt( dc, 0, 0, 800, 600, screen, 0, 0, SRCCOPY );
    ReleaseDC( 0, screen );
    for (i = 0; i < n; i++) { h ^= ((DWORD *)bits)[i] & 0xffffff; h *= 0x100000001b3ull; }
    if (dir)
    {
        char p[MAX_PATH]; FILE *f; sprintf( p, "%s\\%04d.raw", dir, step ); f = fopen( p, "wb" );
        if (f) { fwrite( bits, 4, n, f ); fclose( f ); }
    }
    return h;
}

int main( int argc, char **argv )
{
    static const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    HRESULT (WINAPI *get_factory)( HSTRING, IActivationFactory ** );
    WNDCLASSW wc = {0};
    HMODULE mod;
    HSTRING name;
    IActivationFactory *factory;
    IInspectable *insp;
    ICompositorDesktopInterop *desktop;
    ICompositorInterop *interop;
    IDXGIDevice *dxgi;
    int i, step, steps = atoi( argv[2] ), bench = argc > 4 ? atoi( argv[4] ) : 0;
    const char *dir = argc > 5 ? argv[5] : NULL;
    LARGE_INTEGER t0, t1, freq;
    double total = 0;

    seed = atoi( argv[3] );
    RoInitialize( RO_INIT_SINGLETHREADED );
    if (!(mod = LoadLibraryA( argv[1] ))) { printf( "no dll %lu\n", GetLastError() ); return 1; }
    get_factory = (void *)GetProcAddress( mod, "DllGetActivationFactory" );
    WindowsCreateString( RuntimeClass_Windows_UI_Composition_Core_CompositorController,
            wcslen( RuntimeClass_Windows_UI_Composition_Core_CompositorController ), &name );
    CHECK( get_factory( name, &factory ) );
    CHECK( IActivationFactory_ActivateInstance( factory, &insp ) );
    CHECK( IInspectable_QueryInterface( insp, &IID_ICompositorController, (void **)&controller ) );
    CHECK( ICompositorController_get_Compositor( controller, &comp ) );
    CHECK( ICompositor_QueryInterface( comp, &compositor2_iid, (void **)&comp2 ) );
    CHECK( ICompositor_QueryInterface( comp, &compositor4_iid, (void **)&comp4 ) );
    CHECK( ICompositor_QueryInterface( comp, &compositor5_iid, (void **)&comp5 ) );
    CHECK( ICompositor_QueryInterface( comp, &compositor6_iid, (void **)&comp6 ) );
    CHECK( ICompositor_QueryInterface( comp, &IID_ICompositorDesktopInterop, (void **)&desktop ) );
    CHECK( ICompositor_QueryInterface( comp, &IID_ICompositorInterop, (void **)&interop ) );
    CHECK( D3D11CreateDevice( NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT, &level, 1, D3D11_SDK_VERSION, &d3d, NULL, NULL ) );
    CHECK( ID3D11Device_QueryInterface( d3d, &IID_IDXGIDevice, (void **)&dxgi ) );
    CHECK( D2D1CreateDevice( dxgi, NULL, &d2d ) );
    CHECK( ICompositorInterop_CreateGraphicsDevice( interop, (IUnknown *)d2d, &gdev ) );
    CHECK( ICompositionGraphicsDevice_QueryInterface( gdev, &IID_ICompositionGraphicsDevice2, (void **)&gdev2 ) );

    wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = wndproc; wc.lpszClassName = L"scene"; wc.hCursor = LoadCursorW( 0, (WCHAR *)IDC_ARROW );
    RegisterClassW( &wc );
    wins[0] = CreateWindowExW( WS_EX_NOACTIVATE, L"scene", L"a", WS_POPUP, 20, 20, bench ? 1700 : 500, bench ? 1000 : 380, 0, 0, 0, 0 );
    wins[1] = CreateWindowExW( WS_EX_NOACTIVATE, L"scene", L"b", WS_POPUP, 430, 250, 340, 300, 0, 0, 0, 0 );
    ShowWindow( wins[0], SW_SHOWNOACTIVATE ); ShowWindow( wins[1], SW_SHOWNOACTIVATE );
    pump();
    for (i = 0; i < LAYERS; i++)
    {
        IDesktopWindowTarget *dt;
        IVisual *rv;
        struct Vector2 size = {2000, 1200};
        CHECK( ICompositorDesktopInterop_CreateDesktopWindowTarget( desktop, wins[i == 3], i != 0, (void *)&dt ) );
        CHECK( IDesktopWindowTarget_QueryInterface( dt, &IID_ICompositionTarget, (void **)&targets[i] ) );
        CHECK( ICompositor_CreateContainerVisual( comp, &roots[i] ) );
        CHECK( IContainerVisual_QueryInterface( roots[i], &IID_IVisual, (void **)&rv ) );
        IVisual_put_Size( rv, size );
        CHECK( ICompositionTarget_put_Root( targets[i], rv ) );
        if (i == 0 || i == 3)
        {
            struct Color c = {255, 200, 210, (BYTE)(220 - i * 30)};
            ICompositionColorBrush *cb; ICompositionBrush *b; ISpriteVisual *sp; IVisual *sv; IVisualCollection *children;
            CHECK( ICompositor_CreateColorBrushWithColor( comp, c, &cb ) );
            CHECK( ICompositionColorBrush_QueryInterface( cb, &IID_ICompositionBrush, (void **)&b ) );
            CHECK( ICompositor_CreateSpriteVisual( comp, &sp ) );
            CHECK( ISpriteVisual_put_Brush( sp, b ) );
            CHECK( ISpriteVisual_QueryInterface( sp, &IID_IVisual, (void **)&sv ) );
            IVisual_put_Size( sv, size );
            CHECK( IContainerVisual_get_Children( roots[i], &children ) );
            CHECK( IVisualCollection_InsertAtTop( children, sv ) );
        }
    }
    CHECK( ICompositor_CreatePropertySet( comp, &props ) );
    CHECK( ICompositionPropertySet_InsertScalar( props, str( L"X" ), 50 ) );
    { struct Vector3 v = {100, 50, 0}; CHECK( ICompositionPropertySet_InsertVector3( props, str( L"V" ), v ) ); }
    for (i = 0; i < 16; i++) add_visual();
    QueryPerformanceFrequency( &freq );
    for (step = 0; step < steps; step++)
    {
        const char *what = NULL, *win = NULL;
        if (step && !bench) { win = window_change( step ); pump(); }
        if (step) what = mutate();
        QueryPerformanceCounter( &t0 );
        CHECK( ICompositorController_Commit( controller ) );
        QueryPerformanceCounter( &t1 );
        if (step > 2) total += (t1.QuadPart - t0.QuadPart) * 1000.0 / freq.QuadPart;
        pump();
        if (!bench)
        {
            GdiFlush(); Sleep( getenv( "STEP" ) ? atoi( getenv( "STEP" ) ) : 25 ); pump(); Sleep( 10 );
            printf( "%d %016llx %s %s\n", step, shot( dir, step ), what ? what : "-", win ? win : "" );
            fflush( stdout );
        }
    }
    if (bench) printf( "%d commits, %.2f ms each\n", steps - 3, total / (steps - 3) );
    return 0;
}
int _fltused = 0;
