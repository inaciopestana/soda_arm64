#!/usr/bin/env bash
# FEX's own disk cache of translated x64 code, with the published Soda on ARM64: is it right, and how much does it save?
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; gcc -O2 -o "$Q/fexstat" "$here/fexstat.c"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx" FEX_APP_CONFIG="$R/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$R/share/fex-emu"
cat "$FEX_APP_CONFIG"; nproc
timeout 300 "$R/bin/wine" wineboot -u >/dev/null 2>&1
C="$(ls -d "$Q"/llvm/*/bin/clang++.exe | head -1)"; file "$C"; cd "$Q/out"
cat > big.cpp <<'X'
#include <regex>
#include <map>
#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include <functional>
int main(int c, char **v) { std::map<std::string, std::vector<int>> m; std::regex r("a(b|c)*d"); for (int i = 0; i < c; i++) if (std::regex_match(v[i], r)) m[v[i]].push_back(i);
  for (auto &p : m) { std::sort(p.second.begin(), p.second.end(), std::greater<int>()); std::cout << p.first << p.second.size() << "\n"; } }
X
cat > small.c <<'X'
int f(int a) { return a * 3; }
X
W="Z:${Q//\//\\}\\fexcache/"
one() {  # one LABEL OUT FILE [env...]
  local l="$1" o="$2" f="$3" a b; shift 3
  "$Q/fexstat" 0 > st.txt & local s=$!
  a=$(date +%s%N); /usr/bin/time -f '%U %S %M' -o t.txt env "$@" timeout 300 "$R/bin/wine" "$C" -target x86_64-w64-mingw32 -O2 -c "$f" -o "$o" 2> err.txt; local rc=$?; b=$(date +%s%N)
  kill $s; wait $s 2>/dev/null
  echo "$l: rc=$rc wall=$(( (b-a)/1000000 ))ms cpu=$(awk '{printf "%.0f", ($1+$2)*1000}' t.txt)ms sha=$(sha256sum "$o" 2>/dev/null | cut -c1-12)"; grep -v wineserver st.txt | tail -1
}
"$R/bin/wine" "$C" --version 2>&1 | head -2
for f in small.c big.cpp; do
  echo "== $f"
  for i in 1 2 3; do one "off $i" o.o $f; done
  rm -rf "$Q/fexcache"
  for i in 1 2 3 4; do one "cache $i" c.o $f FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"; done
  du -sh "$Q/fexcache" 2>/dev/null | cut -f1; find "$Q/fexcache" -type f -printf '%f %s\n'
  one "cache, files not mapped" c.o $f FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W" FEX_DISKCACHEFILEMAPPING=0
done
echo "== four at the same time on an empty cache"
rm -rf "$Q/fexcache"; for i in 1 2 3 4; do FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W" timeout 300 "$R/bin/wine" "$C" -target x86_64-w64-mingw32 -O2 -c big.cpp -o p$i.o 2>/dev/null & done; wait; sha256sum p?.o | cut -c1-12 | sort | uniq -c
one "after four" c.o big.cpp FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"
echo "== validation: does the saved code equal the code made now?"
FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W" FEX_DISKCACHEVALIDATION=1 FEX_SILENTLOG=0 timeout 600 "$R/bin/wine" "$C" -target x86_64-w64-mingw32 -O2 -c big.cpp -o v.o > val.txt 2>&1; sha256sum v.o | cut -c1-12
grep -a -c "DiskCache" val.txt; grep -a "DiskCache" val.txt | sed 's/key=.*//' | sort | uniq -c | head; grep -a DiskCache val.txt | head -3 | cut -c1-300
echo "== damaged files: cut in the middle, then garbage"
for f in $(find "$Q/fexcache" -name '*.foz'); do truncate -s "$(( $(stat -c %s "$f") * 2 / 3 + 5 ))" "$f"; done; one "cut 1" c.o big.cpp FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"; one "cut 2" c.o big.cpp FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"
for f in $(find "$Q/fexcache" -name '*DB_*.foz' ! -name '*idx*'); do s=$(stat -c %s "$f"); dd if=/dev/urandom of="$f" bs=1024 seek=$((s/3072)) count=$((s/6144)) conv=notrunc 2>/dev/null; done; one "garbage in the saved code" c.o big.cpp FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"
rm -f *.o; cp val.txt "$Q/out/" 2>/dev/null; true
