#!/usr/bin/env bash
# cost of each passage between native ARM64EC and x64 code: published FEX, its L2 cache switched on, and the patched one
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; N="$Q/runners/new"; cp -al "$R" "$N"; cp --remove-destination "$here/libarm64ecfex.dll" "$N/lib/wine/aarch64-windows/"
gcc -O2 -w -o "$Q/prof" "$here/prof.c"; sudo sysctl -w kernel.perf_event_paranoid=-1 >/dev/null; grep -m1 -E "CPU part" /proc/cpuinfo; grep -m1 Features /proc/cpuinfo | tr ' ' '\n' | grep -E "afp|lrcpc|sve" | tr '\n' ' '; echo
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d"
go() { local r="$1"; shift; WINEPREFIX="$Q/pfx-$(basename "$r")" FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu" timeout 300 "$r/bin/wine" "$@"; }
for r in "$R" "$N"; do go "$r" wineboot -u >/dev/null 2>&1; done
cd "$here"
for i in 1 2; do
  echo "published:               $(go "$R" ./bench.exe 2000000 2>/dev/null)"
  echo "published, L2 on:        $(FEX_DISABLEL2CACHE=0 go "$R" ./bench.exe 2000000 2>/dev/null)"
  echo "published, no counters:  $(FEX_PROFILESTATS=0 go "$R" ./bench.exe 2000000 2>/dev/null)"
  echo "patched:                 $(go "$N" ./bench.exe 2000000 2>/dev/null)"
  echo "patched, L2 on:          $(FEX_DISABLEL2CACHE=0 go "$N" ./bench.exe 2000000 2>/dev/null)"
done
cd "$Q/out"; rm -f p.txt; ( sleep 2; "$Q/prof" 3 p.txt bench.exe ) & go "$R" "$here/bench.exe" 9000000 >/dev/null 2>&1; wait; head -24 p.txt | cut -c1-330
C="$(ls -d "$Q"/llvm/*/bin/clang++.exe | head -1)"
printf '#include <regex>\n#include <map>\n#include <iostream>\n#include <functional>\nint main(){std::regex r("a(b|c)*d");std::cout<<std::regex_match("abcd",r);}\n' > a.cpp
for i in 1 2 3; do for k in "R $R 1" "R+L2 $R 0" "N $N 1" "N+L2 $N 0"; do set -- $k; a=$(date +%s%N); FEX_DISABLEL2CACHE=$3 go "$2" "$C" -target x86_64-w64-mingw32 -O2 -c a.cpp -o a.o 2>/dev/null; b=$(date +%s%N); echo "clang $1 $(( (b-a)/1000000 )) ms $(sha256sum a.o | cut -c1-12)"; done; done
curl -fsSL -o py.zip https://www.python.org/ftp/python/3.13.5/python-3.13.5-embed-amd64.zip && mkdir -p py && unzip -qo py.zip -d py; git -C "$here" show HEAD~1:.github/quick-test/test.sh | sed -n "/^cat > t.py/,/^X$/p" | sed '1d;$d' > t.py; wc -l t.py
for i in 1 2 3; do for k in "R $R 1" "R+L2 $R 0" "N $N 1" "N+L2 $N 0"; do set -- $k; a=$(date +%s%N); o=$(FEX_DISABLEL2CACHE=$3 go "$2" py/python.exe t.py 2>/dev/null | tr -d '\r'); b=$(date +%s%N); echo "python $1 $(( (b-a)/1000000 )) ms $o"; done; done
rm -rf py py.zip *.o
