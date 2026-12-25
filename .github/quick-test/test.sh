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
sha256sum "$Q/ui/lib/wine/aarch64-windows/windows.ui.dll" "$R/share/office365/windows.ui.2108.dll" "$N/share/office365/windows.ui.2108.dll" "$Q"/pfx-*/drive_c/windows/system32/windows.ui.2108.dll
echo "old: $(go "$R" 100 7 1 2>/dev/null)"
echo "new: $(WINE_UI_PERF='C:\perf.txt' go "$N" 100 7 1 2>/dev/null)"
ls -la "$Q/pfx-trial/drive_c"; tail -5 "$Q/pfx-trial/drive_c/perf.txt"
WINEDEBUG=+file,+environ WINE_UI_PERF='C:\perf.txt' go "$N" 6 7 1 2>&1 | grep -a -i "perf" | head
cp -a "$Q/pfx-trial/drive_c/windows/system32/windows.ui.2108.dll" "$Q/out/"
