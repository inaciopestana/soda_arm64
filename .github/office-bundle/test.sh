#!/usr/bin/env bash
# Installs the package like a user would and checks the Office fixes in it. usage: test.sh <output dir of bundle.sh>
set -euo pipefail
out=$1; here="$(cd "$(dirname "$0")" && pwd)"; w="$out/test"; mkdir -p "$w"
x86_64-w64-mingw32-dlltool -d "$here/webservices.def" -l "$w/libwebservices.a"
x86_64-w64-mingw32-gcc "$here/webservices-smoke.c" -O2 -w -o "$w/ws.exe" "$w/libwebservices.a"
x86_64-w64-mingw32-gcc "$here/dialog-smoke.c" -O2 -w -o "$w/dialog.exe" -lole32 -loleaut32 -lshell32 -lshlwapi -luuid -lcomdlg32 -lgdi32
x86_64-w64-mingw32-gcc "$here/../soda-office-winrt-smoke.c" -O2 -w -o "$w/winrt.exe" -lole32 -lruntimeobject
x86_64-w64-mingw32-gcc "$here/animation-smoke.c" -O2 -w -o "$w/animation.exe"
x86_64-w64-mingw32-g++ "$here/color-font-smoke.cpp" -municode -static -O2 -w -o "$w/colorfont.exe" -ldwrite
x86_64-w64-mingw32-gcc "$here/focus-event-smoke.c" -O2 -w -o "$w/focus.exe" -lole32 -loleaut32 -luuid
x86_64-w64-mingw32-gcc "$here/../soda-registry-notify.c" -O2 -w -o "$w/notify.exe" -ladvapi32
x86_64-w64-mingw32-gcc "$here/../soda-relative-security-descriptor-smoke.c" -O2 -w -o "$w/descriptor.exe" -ladvapi32
x86_64-w64-mingw32-g++ "$here/../soda-d2d-combine-smoke.cpp" -static -O2 -w -o "$w/combine.exe" -ld2d1 -lole32 -luuid
x86_64-w64-mingw32-gcc "$here/licensing-smoke.c" -O2 -w -o "$w/licensing.exe"
unzip -q "$out/soda-office365-arm64.zip" -d "$w/unzipped"
bash "$w/unzipped/soda-office365-arm64/install.sh" "$w/runners"
bash "$w/unzipped/soda-office365-arm64/install.sh" "$w/runners" | grep 'already installed'
r="$w/runners/$(cat "$out/name")"
export WINEPREFIX="$w/prefix" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder=d;mscoree=d;mshtml=d' LIBGL_ALWAYS_SOFTWARE=1
export FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu"
timeout 600 "$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
env -u WINEPREFIX bash "$here/mono-time.sh" "$r" "$w/mono"; exit 0
bad=0
check() { if grep -qFx "$2" "$3"; then echo "OK   $1"; else echo "FAIL $1"; bad=$((bad+1)); fi; }
echo "== fixes from the official Soda"
run() { { timeout "$1" "$r/bin/wine" "$w/$2.exe" || true; } | tr -d '\r' | tee "$w/$2.log"; }
run 90 notify; check "address given to the registry stays valid" 'registry-notify:ok' "$w/notify.log"
run 90 descriptor; check "security descriptors that Office's installer checks" "$(sed -n 's/ checks, .*/ checks, 0 failures/p' "$w/descriptor.log" | tail -1)" "$w/descriptor.log"
run 180 combine; check "Direct2D joins two shapes" 'Direct2D geometry combination: 0 failures' "$w/combine.log"
run 90 licensing; check "no license or grace period made up" 'status=none' "$w/licensing.log"; check "missing licensing functions return an error" 'policies=not supported' "$w/licensing.log"
{ timeout 400 python3 "$here/../tests/test-server-shutdown-connect.py" "$r/bin/wine" || true; } | tee "$w/shutdown.log"
check "opening while the previous server closes" 'server-shutdown-connect:pending:ok' "$w/shutdown.log"; check "opening just after the server accepted and closed" 'server-shutdown-connect:accepted:ok' "$w/shutdown.log"
echo "== webservices"; { timeout 120 "$r/bin/wine" "$w/ws.exe" || true; } | tr -d '\r' | tee "$w/ws.log"
check "empty optional string" 'empty=ok' "$w/ws.log"; check "WsReadChars stops at the end of the element" 'text=ok' "$w/ws.log"
echo "== file dialog"; { timeout 300 "$r/bin/wine" "$w/dialog.exe" || true; } | tr -d '\r' | tee "$w/dialog.log"
check "file dialog in local and cloud folders" 'END failures=0' "$w/dialog.log"
echo "== window animation setting"
for v in "" 0 "" 1 ""; do timeout 60 "$r/bin/wine" "$w/animation.exe" $v || true; done | tr -d '\r' | tee "$w/animation.log"
if [ "$(tr '\n' ' ' < "$w/animation.log")" = "animation=1 animation=0 animation=0 animation=1 animation=1 " ]; then echo "OK   on by default, kept when changed"; else echo "FAIL window animation setting"; bad=$((bad+1)); fi
echo "== color icons"; cp "$here/colors-out-of-order.ttf" "$w/"; { (cd "$w" && timeout 60 "$r/bin/wine" colorfont.exe colors-out-of-order.ttf) || true; } | tr -d '\r' | tee "$w/colorfont.log"
check "colors listed out of order" 'colored=40 layers=80' "$w/colorfont.log"
echo "== focus events"
for v in 0 1; do timeout 90 "$r/bin/wine" "$w/focus.exe" $v || true; done | tr -d '\r' | tee "$w/focus.log"
if [ "$(grep -cFx 'RESULT not frozen' "$w/focus.log")" = 2 ]; then echo "OK   a focus event comes to an end"; else echo "FAIL focus events"; bad=$((bad+1)); fi
echo "== windows.ui used with Office 2108"
cp "$r/share/office365/windows.ui.2108.dll" "$WINEPREFIX/drive_c/windows/system32/"
"$r/bin/wine" reg add 'HKLM\Software\Microsoft\WindowsRuntime\ActivatableClassId\Windows.UI.Composition.CompositionEffectSourceParameter' /v DllPath /d 'C:\windows\system32\windows.ui.2108.dll' /f
{ WINEDEBUG=+loaddll timeout 120 "$r/bin/wine" "$w/winrt.exe" 2> "$w/winrt.err.log" || true; } | tr -d '\r' | tee "$w/winrt.log"
check "composition class from the second windows.ui" 'composition_effect_source_parameter:00000000' "$w/winrt.log"
grep -i 'windows.ui' "$w/winrt.err.log" | tr -d '\r' | sort -u | tee "$w/winrt-dll.log"
if grep -qi 'windows.ui.2108.dll' "$w/winrt-dll.log"; then echo "OK   second windows.ui loaded"; else echo "FAIL second windows.ui loaded"; bad=$((bad+1)); fi
"$r/bin/wineserver" -k || true; "$r/bin/wineserver" -w || true
echo "PACKAGE TEST failures=$bad"; exit "$((bad > 0))"
