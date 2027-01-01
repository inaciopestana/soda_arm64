# the file dialogs in a window of the desktop, in folders of Ubuntu. usage: fw.sh SODA
r="$1"; here="$(cd "$(dirname "$0")" && pwd)"; w="$(mktemp -d)"; bad=0
install -m 755 "$here/comdlg32.dll" "$r/lib/wine/aarch64-windows/comdlg32.dll"; install -m 755 "$here/comdlg32-i386.dll" "$r/lib/wine/i386-windows/comdlg32.dll"; install -m 755 "$here/comdlg32.so" "$r/lib/wine/aarch64-unix/comdlg32.so"
x86_64-w64-mingw32-gcc "$here/file-window-smoke.c" -O2 -w -o "$w/fw.exe" -lole32 -luuid -lcomdlg32 -lshell32 || exit 1
export WINEPREFIX="$w/p" WINEDEBUG=-all WINEDLLOVERRIDES='winemenubuilder=d;mscoree=d;mshtml=d' LC_ALL=C.UTF-8
"$r/bin/wineboot" -i >/dev/null 2>&1; ls -l "$WINEPREFIX/dosdevices"; chmod 755 "$here/file-window.py"; export FILE_WINDOW_LOG="$w/log"
"$r/bin/wine" winepath -w "$HOME/Desktop" /tmp / 2>/dev/null
t() { echo "== $1"; : > "$FILE_WINDOW_LOG"; WINE_FILE_DIALOG="$here/file-window.py" FILE_WINDOW_SAY="$2" timeout 90 "$r/bin/wine" "$w/fw.exe" $3 | tr -d '\r' | tee "$w/out"; grep note: "$FILE_WINDOW_LOG" | grep -v "Customize\|Dialog\."; grep -q "$4" "$w/out" && echo "OK" || { echo "FAIL"; bad=$((bad+1)); }; }
D="$HOME/Area de Trabalho"; mkdir -p "$D" "$HOME/Desktop"; echo x > "$D/Velho.docx"
t "new file in a folder of Ubuntu" "file|$HOME/Desktop/Novo.docx;accept|" "" 'path=Z:.*Desktop.Novo.docx'
t "the folder first" "folder|$HOME/Desktop|;file|$HOME/Desktop/Novo.docx;accept|" "" 'path=Z:.*Desktop.Novo.docx'
t "accents" "folder|$D|;file|$D/Novo.docx;accept|" "" 'path=Z:.*Trabalho.Novo.docx'
t "replace" "folder|$D|;file|$D/Velho.docx;accept|" "" 'path=Z:.*Trabalho.Velho.docx'
export BLOCK=1; t "like in Office: no special names" "folder|$D|;file|$D/Novo.docx;accept|" "" 'path=Z:.*Trabalho.Novo.docx'
export BLOCK=2; t "like in Office: no folder can be opened" "folder|$D|;file|$D/Novo.docx;accept|" "" 'path=Z:.*Trabalho.Novo.docx'; unset BLOCK
t "older" "file|$D/Doc2;accept|" older 'older=1 Z:.*Doc2.txt'
"$r/bin/wineserver" -k; echo "FILE WINDOW failures=$bad"; exit $bad
