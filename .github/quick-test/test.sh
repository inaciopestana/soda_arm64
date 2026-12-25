#!/usr/bin/env bash
# the patched FEX with a prefix made by the published Soda; and what a waiting thread looks like in the profiler
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$R-fex"; cp -al "$R" "$N"; cp --remove-destination "$here/libarm64ecfex.dll" "$N/lib/wine/aarch64-windows/"
gcc -O2 -w -o "$Q/prof" "$here/prof.c"; sudo sysctl -w kernel.perf_event_paranoid=-1 >/dev/null
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx"
go() { local r="$1"; shift; FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 300 "$r/bin/wine" "$@"; }
go "$R" wineboot -u >/dev/null 2>&1; cd "$here"; ls -la "$WINEPREFIX/drive_c/windows/system32/libarm64ecfex.dll"
for i in 1 2; do echo "published:                  $(go "$R" ./bench.exe 2000000 2>/dev/null)"; echo "patched, published prefix:  $(go "$N" ./bench.exe 2000000 2>/dev/null)"; done
sha256sum "$R/lib/wine/aarch64-windows/libarm64ecfex.dll" "$N/lib/wine/aarch64-windows/libarm64ecfex.dll" | cut -c1-16
