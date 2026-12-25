// How many glyphs of a font are found in color? colors-out-of-order.ttf is a made-up font: 40 squares, each with two colored layers,
// listed out of order in its COLR table like the icons in the fonts of Office.
#include <windows.h>
#include <initguid.h>
#include <stdio.h>
#include <dwrite_2.h>
int wmain(int argc, WCHAR **argv)
{
    IDWriteFactory2 *factory; IDWriteFontFile *file; IDWriteFontFace *face; UINT found = 0, layers = 0; HRESULT hr; FLOAT advance = 0; WCHAR path[MAX_PATH];
    if (argc < 2 || !GetFullPathNameW(argv[1], MAX_PATH, path, NULL)) return 1;
    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory2), (IUnknown **)&factory);
    if (!hr) hr = factory->CreateFontFileReference(path, NULL, &file);
    if (!hr) hr = factory->CreateFontFace(DWRITE_FONT_FACE_TYPE_TRUETYPE, 1, &file, 0, DWRITE_FONT_SIMULATIONS_NONE, &face);
    if (hr) { printf("font: %08lx\n", hr); return 1; }
    for (UINT i = 0; i < face->GetGlyphCount(); i++)
    {
        UINT16 glyph = i; DWRITE_GLYPH_RUN run = { face, 16.0f, 1, &glyph, &advance }; IDWriteColorGlyphRunEnumerator *colors; BOOL more;
        if (factory->TranslateColorGlyphRun(0, 0, &run, NULL, DWRITE_MEASURING_MODE_NATURAL, NULL, 0, &colors)) continue;
        for (found++; !colors->MoveNext(&more) && more; ) layers++;
        colors->Release();
    }
    printf("colored=%u layers=%u\n", found, layers);
    return 0;
}
