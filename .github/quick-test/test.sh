#!/usr/bin/env bash
# old and new composition library on ARM64: same pixels after each random change, and time for each frame
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$Q/runners/trial"
cp -al "$R" "$N"
put() { mkdir -p "$(dirname "$N/$2")"; cp --remove-destination "$1" "$N/$2"; }
put "$Q/ui/lib/wine/aarch64-windows/windows.ui.dll" share/office365/windows.ui.2108.dll
for f in $(cd "$Q/dll/lib/wine/aarch64-unix" && ls); do [ "$f" = win32u.so ] || [ "$f" = winex11.so ] || continue; put "$Q/dll/lib/wine/aarch64-unix/$f" "lib/wine/aarch64-unix/$f"; done
cmp "$R/lib/wine/aarch64-unix/win32u.so" "$N/lib/wine/aarch64-unix/win32u.so" | head -1
gcc -shared -fPIC -o "$Q/noshm.so" "$here/noshm.c"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe
go() {  # go RUNNER args...
  local r="$1"; shift
  WINEPREFIX="$Q/pfx-$(basename "$r")" FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 400 "$r/bin/wine" "$here/scene.exe" 'C:\windows\system32\windows.ui.2108.dll' "$@"
}
for r in "$R" "$N"; do WINEPREFIX="$Q/pfx-$(basename "$r")" timeout 300 "$r/bin/wine" wineboot -u >/dev/null 2>&1; done
for r in "$R" "$N"; do
  cp "$r/share/office365/windows.ui.2108.dll" "$Q/pfx-$(basename "$r")/drive_c/windows/system32/windows.ui.2108.dll"
  echo "== $(basename "$r")"; WINEDEBUG=+loaddll go "$r" 2 1 2>&1 | grep -a -i "windows.ui\|no dll" | head -4
done
export STEP=430
for seed in 4 5; do
  go "$R" 90 $seed > "$Q/out/old$seed.txt" 2> "$Q/out/old$seed.err"; LD_PRELOAD="$Q/noshm.so" go "$N" 90 $seed > "$Q/out/new$seed.txt" 2> "$Q/out/new$seed.err"
  echo "seed $seed: old $(wc -l < "$Q/out/old$seed.txt") new $(wc -l < "$Q/out/new$seed.txt") different: $(diff "$Q/out/old$seed.txt" "$Q/out/new$seed.txt" | grep -c '^<') $(diff "$Q/out/old$seed.txt" "$Q/out/new$seed.txt" | grep '^<' | head -4 | cut -c1-60 | tr '\n' ';')"
done
unset STEP
for i in 1 2; do
  echo "old:              $(go "$R" 100 7 1 2>/dev/null)"
  echo "new, socket:      $(LD_PRELOAD="$Q/noshm.so" WINE_X11_SHM_FD=0 go "$N" 100 7 1 2>/dev/null)"
  echo "new, descriptor:  $(LD_PRELOAD="$Q/noshm.so" WINE_UI_PERF="Z:$(echo "$Q" | tr / '\\')\\out\\perf.txt" go "$N" 100 7 1 2>/dev/null)"
done
tail -5 "$Q/out/perf.txt"
WINEDEBUG=+bitblt LD_PRELOAD="$Q/noshm.so" go "$N" 2 2 2>&1 | grep -a "shared memory" | head -2
