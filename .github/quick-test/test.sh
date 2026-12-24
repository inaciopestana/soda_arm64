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
  echo "===== $1: frame latency"; timeout 180 "$r/bin/wine" "$q/latency.exe" 2>&1 | tr -d '\r' | tee "$q/out/latency-$1.txt"
  echo "===== $1: shadows"
  timeout 180 "$r/bin/wine" "$q/shadows.exe" 2>/dev/null | while read -r _ s; do s=${s%$'\r'}; sleep 0.5; import -window root "$q/out/$1-$s.png"
    # a dark outline 4 pixels outside the window: count its pixels on the row through the middle of the top shadow
    echo "$s: $(convert "$q/out/$1-$s.png" -crop 400x1+250+145 -depth 8 -unique-colors txt: | tail -n +2 | awk '{print $3}' | tr '\n' ' ')"; done
  "$r/bin/wineserver" -k; "$r/bin/wineserver" -w
}
tests before
( cd "$q/new" && find lib -type f ) | while read -r f; do cp "$q/new/$f" "$r/$f"; done; echo "new files in place"
"$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
for a in system32 syswow64; do cp "$r/lib/wine/x86_64-windows/dxgi.dll" /dev/null; ls -la "$WINEPREFIX/drive_c/windows/$a/dxgi.dll"; done
tests after
kill %1 2>/dev/null; exit 0
