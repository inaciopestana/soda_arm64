#!/usr/bin/env bash
# the published runner against the same runner with the files of the performance build
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out" "$Q/set"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$R-new"; cp -al "$R" "$N"; S="$(ls -d "$Q"/new/*/lib "$Q"/new/lib 2>/dev/null | head -1)"; S="${S%/lib}"
L="lib/wine/aarch64-windows/ntdll.dll lib/wine/aarch64-windows/wined3d.dll lib/wine/aarch64-windows/dwrite.dll lib/wine/aarch64-windows/libarm64ecfex.dll lib/wine/aarch64-windows/windows.ui.dll lib/wine/aarch64-unix/ntdll.so lib/wine/aarch64-unix/win32u.so lib/wine/aarch64-unix/winex11.so lib/wine/aarch64-unix/dwrite.so bin/wineserver"
for f in $L; do cp --remove-destination "$S/$f" "$N/$f" || echo "MISSING $f"; chmod 755 "$N/$f"; install -Dm755 "$S/$f" "$Q/set/$f"; done; du -sh "$Q/set"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx" LIBGL_ALWAYS_SOFTWARE=1
go() { local r="$1"; shift; FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 300 "$r/bin/wine" "$@" 2>/dev/null | tr -d '\r'; }
stop() { "$1/bin/wineserver" -k; "$1/bin/wineserver" -w; }
go "$R" wineboot -u >/dev/null; stop "$R"; cd "$here"
all() { local n="$1" r="$2" s a
  echo "== $n"; for a in ec_new.dll ec_old.dll x64.dll; do echo "calls $a: $(go "$r" ./bench.exe 3000000 $a | tr '\n' ' ')"; done
  for s in 1 2 3; do echo "windows: $(go "$r" ./tree.exe $s 3000)"; done; echo "windows, two threads: $(go "$r" ./tree.exe 7 2000 1)"
  echo "text: $(go "$r" ./dw.exe 5 | tr '\n' ' ')"; echo "text: $(go "$r" ./dw.exe 40 | tr '\n' ' ')"
  for a in "300 4294967295 0" "300 4294967295 5" "300 0 0"; do echo "pictures: $(go "$r" ./km.exe $a | grep -v "^closed" | tr '\n' ' ')"; done
  for a in "2 4 200 4294967295" "3 6 150 4294967295" "3 6 100 0" "4 8 60 3" "4 5 150 4294967295 64" "4 5 150 0 64"; do echo "ring: $(go "$r" ./kr.exe $a | tr '\n' ' ')"; done
  echo "owner: $(go "$r" ./kab.exe | tr '\n' ';')"; stop "$r"; }
all "published, its prefix" "$R"; all "new files, the same prefix" "$N"; all "published again, the same prefix" "$R" | grep "==\|text\|windows"
echo "== a new prefix with the new files"; export WINEPREFIX="$Q/pfx2"; go "$N" wineboot -u >/dev/null; echo "calls $(go "$N" ./bench.exe 1000000 ec_old.dll | tr '\n' ' ')"; echo "reg $(go "$N" reg query 'HKCU\Control Panel\Desktop' /v FontSmoothing | tr '\n' ' ')"
C="$(ls -d "$Q"/llvm/*/bin/clang++.exe | head -1)"; cd "$Q/out"
printf '#include <regex>\n#include <map>\n#include <iostream>\nint main(){std::regex r("a(b|c)*d");std::cout<<std::regex_match("abcd",r);}\n' > a.cpp
for r in "$R" "$N" "$R" "$N"; do stop "$N"; stop "$R"; a=$(date +%s%N); go "$r" "$C" -target x86_64-w64-mingw32 -O2 -c a.cpp -o a.o; b=$(date +%s%N); echo "clang $(( (b-a)/1000000 )) ms $(sha256sum a.o | cut -c1-12)"; done; rm -f *.o
