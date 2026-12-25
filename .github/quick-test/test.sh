#!/usr/bin/env bash
# published and new Soda on ARM64: same pixels after each random change, and time for each frame
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$Q/runners/trial"
cp -al "$R" "$N"
put() { mkdir -p "$(dirname "$N/$2")"; cp --remove-destination "$1" "$N/$2"; }
for a in aarch64-windows x86_64-windows i386-windows; do put "$Q/dll/lib/wine/$a/windows.ui.dll" "lib/wine/$a/windows.ui.dll"; done
for f in win32u.so winex11.so; do put "$Q/dll/lib/wine/aarch64-unix/$f" "lib/wine/aarch64-unix/$f"; done
gcc -shared -fPIC -o "$Q/noshm.so" "$here/noshm.c"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe WINE_UI_SERIAL=1
go() {  # go RUNNER args...
  local r="$1"; shift
  WINEPREFIX="$Q/pfx-$(basename "$r")" FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 400 "$r/bin/wine" "$here/scene.exe" 'C:\windows\system32\windows.ui.dll' "$@"
}
for r in "$R" "$N"; do WINEPREFIX="$Q/pfx-$(basename "$r")" timeout 300 "$r/bin/wine" wineboot -u >/dev/null 2>&1; done
for i in 1 2; do
  echo "published:        $(go "$R" 100 7 1 2>/dev/null)"
  echo "new, socket:      $(LD_PRELOAD="$Q/noshm.so" WINE_X11_SHM_FD=0 go "$N" 100 7 1 2>/dev/null)"
  echo "new, descriptor:  $(LD_PRELOAD="$Q/noshm.so" WINE_UI_PERF='C:\perf.txt' go "$N" 100 7 1 2>/dev/null)"
done
tail -5 "$Q/pfx-trial/drive_c/perf.txt"
export STEP=430
for seed in 31 32 33 34; do
  go "$R" 130 $seed > "$Q/out/old$seed.txt" 2> "$Q/out/old$seed.err"; LD_PRELOAD="$Q/noshm.so" go "$N" 130 $seed > "$Q/out/new$seed.txt" 2> "$Q/out/new$seed.err"
  echo "seed $seed: old $(wc -l < "$Q/out/old$seed.txt") new $(wc -l < "$Q/out/new$seed.txt") different: $(diff "$Q/out/old$seed.txt" "$Q/out/new$seed.txt" | grep -c '^<') $(diff "$Q/out/old$seed.txt" "$Q/out/new$seed.txt" | grep '^<' | head -4 | cut -c1-60 | tr '\n' ';')"
done
WINEDEBUG=+bitblt LD_PRELOAD="$Q/noshm.so" go "$N" 2 2 2>&1 | grep -a "shared memory" | head -2
