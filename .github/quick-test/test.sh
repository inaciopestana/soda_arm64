#!/usr/bin/env bash
# calls between ARM64EC libraries whose exports start with the old fast-forward sequence (as in Office 2108)
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$R-new"; cp -al "$R" "$N"; F="$R-fex"; cp -al "$R" "$F"
for r in "$N" "$F"; do cp --remove-destination "$here/libarm64ecfex.dll" "$r/lib/wine/aarch64-windows/"; done
cp --remove-destination "$here/ntdll.dll" "$N/lib/wine/aarch64-windows/"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx"
go() { local r="$1"; shift; FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 300 "$r/bin/wine" "$@"; }
go "$R" wineboot -u >/dev/null 2>&1; cd "$here"
for d in ec_new.dll ec_old.dll x64.dll; do for k in "published $R" "FEX $F" "FEX+ntdll $N"; do set -- $k; echo "$d $1: $(go "$2" ./bench.exe 3000000 $d 2>/dev/null | tr -d '\r' | tr '\n' ' ')"; done; done
echo "== a new prefix with the new files"; export WINEPREFIX="$Q/pfx2"; go "$N" wineboot -u >/dev/null 2>&1; go "$N" ./bench.exe 1000000 ec_old.dll 2>/dev/null
C="$(ls -d "$Q"/llvm/*/bin/clang++.exe | head -1)"; cd "$Q/out"
printf '#include <regex>\n#include <map>\n#include <iostream>\nint main(){std::regex r("a(b|c)*d");std::cout<<std::regex_match("abcd",r);}\n' > a.cpp
export WINEPREFIX="$Q/pfx"; for r in "$R" "$N" "$R" "$N"; do a=$(date +%s%N); go "$r" "$C" -target x86_64-w64-mingw32 -O2 -c a.cpp -o a.o 2>/dev/null; b=$(date +%s%N); echo "clang $(( (b-a)/1000000 )) ms $(sha256sum a.o | cut -c1-12)"; done; rm -f *.o
