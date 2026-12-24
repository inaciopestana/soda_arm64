#!/usr/bin/env bash
# Office's shadow windows with the published runner and then with the new files over it. usage: test.sh <work dir>
set -u
q=$1; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$q/out"
x86_64-w64-mingw32-gcc "$here/ring.c" -O1 -w -o "$here/ring.exe" -luser32 -lgdi32 || exit 1
r="$(ls -d "$q"/runners/soda-*-aarch64)"; echo "runner $r"
export WINEPREFIX="$q/prefix" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder=d;mscoree=d;mshtml=d' LIBGL_ALWAYS_SOFTWARE=1
export FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu"
wm() { pkill -x xfwm4; sleep 1; xfconf-query -c xfwm4 -p /general/use_compositing -n -t bool -s $1 2>/dev/null || xfconf-query -c xfwm4 -p /general/use_compositing -s $1; xfwm4 --compositor=$2 >/dev/null 2>&1 & sleep 3; }
wm false off
timeout 600 "$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
xsetroot -solid '#3060a0'
echo "===== before"; bash "$here/ring.sh" before "$q/out" "$r/bin/wine"; "$r/bin/wineserver" -k; "$r/bin/wineserver" -w
( cd "$q/new" && find lib -type f ) | while read -r f; do cp "$q/new/$f" "$r/$f"; done; echo "new files in place"
"$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
echo "===== after"; bash "$here/ring.sh" after "$q/out" "$r/bin/wine"; "$r/bin/wineserver" -k; "$r/bin/wineserver" -w
wm true on
echo "===== after, with a compositor"; bash "$here/ring.sh" comp "$q/out" "$r/bin/wine"; "$r/bin/wineserver" -k
pkill -x xfwm4; exit 0
