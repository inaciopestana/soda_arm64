#!/usr/bin/env bash
# The slide show tests with the published runner, then with the new files over it. usage: test.sh <work dir>
set -u
q=$1; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$q/out"
x86_64-w64-mingw32-gcc "$here/latency.c" -O1 -w -o "$q/latency.exe" -ld3d11 -ldxgi -ldxguid -luuid -luser32 || exit 1
x86_64-w64-mingw32-gcc "$here/shadows.c" -O1 -w -o "$q/shadows.exe" -luser32 -lgdi32 || exit 1
r="$(ls -d "$q"/runners/soda-*-aarch64)"; echo "runner $r"
export WINEPREFIX="$q/prefix" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder=d;mscoree=d;mshtml=d' LIBGL_ALWAYS_SOFTWARE=1
export FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu"
xfconf-query -c xfwm4 -p /general/use_compositing -n -t bool -s false; xfwm4 --compositor=off & sleep 3
timeout 600 "$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
xsetroot -solid '#3060a0' 2>/dev/null
tests() {
  echo "===== $1: scene"; for i in 1 2; do timeout 120 "$r/bin/wine" "$here/scene.exe" "Z:$q/out/scene-$1.ppm" 100 2>/dev/null; done
  WINE_D2D_NO_AA=1 WINE_DWRITE_GRID_FIT=1 timeout 120 "$r/bin/wine" "$here/scene.exe" "Z:$q/out/scene-$1-off.ppm" 100 2>/dev/null
  for f in "$q"/out/*.ppm; do convert "$f" "${f%.ppm}.png"; rm "$f"; done
  timeout 60 "$r/bin/wine" "$here/menu.exe" "Z:$q/out/menu-$1.ppm" 2>/dev/null | head -2
  "$r/bin/wine" reg add 'HKCU\Software\Wine\Fonts' /v SmoothText /d Y /f >/dev/null 2>&1
  timeout 60 "$r/bin/wine" "$here/menu.exe" "Z:$q/out/menu-$1-smooth.ppm" 2>/dev/null | head -1
  "$r/bin/wine" reg delete 'HKCU\Software\Wine\Fonts' /v SmoothText /f >/dev/null 2>&1
  for f in "$q"/out/*.ppm; do convert "$f" "${f%.ppm}.png"; rm "$f"; done
  for t in "d2d1 d2d1" "dwrite font" "dwrite layout" "dwrite analyzer"; do set -- $1 $t
    timeout 300 "$r/bin/wine" "$here/$2_test.exe" "$3" > "$q/out/test-$1-$2-$3.txt" 2>/dev/null
    echo "== $1 $2 $3: $(grep -a 'tests executed' "$q/out/test-$1-$2-$3.txt" | tail -1 | tr -d '\r')"; done
  "$r/bin/wineserver" -k; "$r/bin/wineserver" -w
}
tests before
( cd "$q/new" && find lib -type f ) | while read -r f; do cp "$q/new/$f" "$r/$f"; done; echo "new files in place"
"$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
for a in system32 syswow64; do cp "$r/lib/wine/x86_64-windows/dxgi.dll" /dev/null; ls -la "$WINEPREFIX/drive_c/windows/$a/dxgi.dll"; done
tests after
kill %1 2>/dev/null; exit 0
