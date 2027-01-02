#!/usr/bin/env bash
# Installs the package like a user would and checks the Office fixes in it. usage: test.sh <output dir of bundle.sh>
set -euo pipefail
out=$1; here="$(cd "$(dirname "$0")" && pwd)"; w="$out/test"; mkdir -p "$w"
x86_64-w64-mingw32-dlltool -d "$here/webservices.def" -l "$w/libwebservices.a"
x86_64-w64-mingw32-gcc "$here/webservices-smoke.c" -O2 -w -o "$w/ws.exe" "$w/libwebservices.a"
x86_64-w64-mingw32-gcc "$here/dialog-smoke.c" -O2 -w -o "$w/dialog.exe" -lole32 -loleaut32 -lshell32 -lshlwapi -luuid -lcomdlg32 -lgdi32
x86_64-w64-mingw32-gcc "$here/file-window-smoke.c" -O2 -w -o "$w/filewindow.exe" -lole32 -luuid -lcomdlg32 -lshell32
x86_64-w64-mingw32-gcc "$here/../soda-office-winrt-smoke.c" -O2 -w -o "$w/winrt.exe" -lole32 -lruntimeobject
x86_64-w64-mingw32-gcc "$here/animation-smoke.c" -O2 -w -o "$w/animation.exe"
x86_64-w64-mingw32-g++ "$here/color-font-smoke.cpp" -municode -static -O2 -w -o "$w/colorfont.exe" -ldwrite
x86_64-w64-mingw32-gcc "$here/focus-event-smoke.c" -O2 -w -o "$w/focus.exe" -lole32 -loleaut32 -luuid
x86_64-w64-mingw32-g++ "$here/first-device-smoke.cpp" -static -O2 -w -o "$w/first.exe" -ld2d1 -ld3d11 -ldxgi -luuid
x86_64-w64-mingw32-gcc "$here/find-one-name-smoke.c" -municode -O2 -w -o "$w/find.exe"
x86_64-w64-mingw32-gcc "$here/palette-smoke.c" -O2 -w -o "$w/palette.exe" -luser32 -lgdi32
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
echo "== file dialogs in a window of the desktop"; C="$(readlink -f "$WINEPREFIX/drive_c")"; : > "$C/Doc2.txt"; chmod 755 "$here/file-window.py"; export FILE_WINDOW_LOG="$w/window.log"
window() { { WINE_FILE_DIALOG="$here/file-window.py" FILE_WINDOW_SAY="$1" timeout 90 "$r/bin/wine" "$w/filewindow.exe" $([ "${2:-}" != older ] || echo older) || true; } | tr -d '\r' | tee "$w/filewindow$2.log"; }
window "type|1;selected|7|3;toggled|9|1;file|$C/New.pdf;accept|" ""; cat "$w/window.log"
check "the file that was chosen there" 'path=C:\New.pdf type=2 checked=1' "$w/filewindow.log"
if grep -q 'types=2 menu=73 check=91' "$w/filewindow.log"; then echo "OK   the events of it"; else echo "FAIL the events of it"; bad=$((bad+1)); fi
check "the new extension is shown" 'name Doc1.pdf' "$w/window.log"
window "file|$C/Doc2;accept|" older; check "older functions, with a question about replacing" 'older=1 C:\Doc2.txt' "$w/filewindowolder.log"; check "that question is asked there" 'ask Doc2.txt' "$w/window.log"
rm -f "$C/Doc2.txt"
U="$(mktemp -d)/My files"; mkdir -p "$U"
D="path=Z:$(printf %s "$U/New.docx" | tr / '\\') type=1 checked=0"
window "folder|$U|;file|$U/New.docx;accept|" local; check "a folder of Ubuntu" "$D" "$w/filewindowlocal.log"
export FILE_WINDOW_BLOCK=1; window "folder|$U|;file|$U/New.docx;accept|" office; unset FILE_WINDOW_BLOCK
check "a folder of Ubuntu, inside Office" "$D" "$w/filewindowoffice.log"
echo "== window animation setting"
for v in "" 0 "" 1 ""; do timeout 60 "$r/bin/wine" "$w/animation.exe" $v || true; done | tr -d '\r' | tee "$w/animation.log"
if [ "$(tr '\n' ' ' < "$w/animation.log")" = "animation=1 animation=0 animation=0 animation=1 animation=1 " ]; then echo "OK   on by default, kept when changed"; else echo "FAIL window animation setting"; bad=$((bad+1)); fi
echo "== color icons"; cp "$here/colors-out-of-order.ttf" "$w/"; { (cd "$w" && timeout 60 "$r/bin/wine" colorfont.exe colors-out-of-order.ttf) || true; } | tr -d '\r' | tee "$w/colorfont.log"
check "colors listed out of order" 'colored=40 layers=80' "$w/colorfont.log"
echo "== focus events"
for v in 0 1; do timeout 90 "$r/bin/wine" "$w/focus.exe" $v || true; done | tr -d '\r' | tee "$w/focus.log"
if [ "$(grep -cFx 'RESULT not frozen' "$w/focus.log")" = 2 ]; then echo "OK   a focus event comes to an end"; else echo "FAIL focus events"; bad=$((bad+1)); fi
echo "== focus and the palette"; run 90 palette; check "no wait for windows that do not answer about the palette" 'RESULT no wait' "$w/palette.log"
echo "== the first Direct2D device"; run 120 first; check "the shaders of d2d1 are ready" 'RESULT no shader was compiled' "$w/first.log"; check "shapes drawn with them" 'RESULT the shapes were drawn' "$w/first.log"
{ WINEDEBUG=+d2d timeout 120 "$r/bin/wine" "$w/first.exe" 2>&1 || true; } | tr -d '\r' | grep -a 'shape_shaders\.h' | sed 's/.*Shader/Shader/' | sort -u > "$w/shaders.log"; cat "$w/shaders.log"
echo "$(grep -c ' is the one in ' "$w/shaders.log") the same, $(grep -c ' is not the one in ' "$w/shaders.log") different" > "$w/shaders2.log"; check "they are what the compiler gives" '6 the same, 0 different' "$w/shaders2.log"
echo "== a file by its exact name"; { timeout 300 "$r/bin/wine" "$w/find.exe" 'C:\windows' 'C:\Program Files' 'C:\users' || true; } | tr -d '\r' | tail -24 | tee "$w/find.log"; check "the same answer as in the listing of the folder" 'RESULT the same answers' "$w/find.log"
echo "== windows.ui used with Office 2108"
cp "$r/share/office365/windows.ui.2108.dll" "$WINEPREFIX/drive_c/windows/system32/"
"$r/bin/wine" reg add 'HKLM\Software\Microsoft\WindowsRuntime\ActivatableClassId\Windows.UI.Composition.CompositionEffectSourceParameter' /v DllPath /d 'C:\windows\system32\windows.ui.2108.dll' /f
{ WINEDEBUG=+loaddll timeout 120 "$r/bin/wine" "$w/winrt.exe" 2> "$w/winrt.err.log" || true; } | tr -d '\r' | tee "$w/winrt.log"
check "composition class from the second windows.ui" 'composition_effect_source_parameter:00000000' "$w/winrt.log"
grep -i 'windows.ui' "$w/winrt.err.log" | tr -d '\r' | sort -u | tee "$w/winrt-dll.log"
if grep -qi 'windows.ui.2108.dll' "$w/winrt-dll.log"; then echo "OK   second windows.ui loaded"; else echo "FAIL second windows.ui loaded"; bad=$((bad+1)); fi
"$r/bin/wineserver" -k || true; "$r/bin/wineserver" -w || true
echo "PACKAGE TEST failures=$bad"; exit "$((bad > 0))"
