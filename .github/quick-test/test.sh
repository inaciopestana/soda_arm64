#!/usr/bin/env bash
# the profiler with Wine on ARM64, and more programs with the disk cache of FEX
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"
R="$(ls -d "$Q"/runners/soda-*-aarch64 | head -1)"; gcc -O2 -w -o "$Q/prof" "$here/prof.c"
sudo sysctl -w kernel.perf_event_paranoid=-1 kernel.kptr_restrict=0 >/dev/null
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx" FEX_APP_CONFIG="$R/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$R/share/fex-emu"
timeout 300 "$R/bin/wine" wineboot -u >/dev/null 2>&1
B="$(dirname "$(ls -d "$Q"/llvm/*/bin/clang++.exe | head -1)")"; cd "$Q/out"; W="Z:${Q//\//\\}\\fexcache\\"
for i in $(seq 40); do echo "#include <regex>"; done > /dev/null
printf '#include <regex>\n#include <map>\n#include <iostream>\n#include <functional>\nint main(){std::regex r("a(b|c)*d");std::cout<<std::regex_match("abcd",r);}\n' > a.cpp
rm -f profile.txt; ( sleep 1; "$Q/prof" 5 profile.txt clang wineserver; "$Q/prof" stats clang ) & timeout 300 "$R/bin/wine" "$B/clang++.exe" -target x86_64-w64-mingw32 -O2 -c a.cpp a.cpp a.cpp -o /dev/null 2>/dev/null; timeout 300 "$R/bin/wine" "$B/clang++.exe" -target x86_64-w64-mingw32 -O2 -c a.cpp -o a.o; wait
head -60 profile.txt
echo "== python and sqlite, x64, with threads: same output without the cache, filling it, and with it"
curl -fsSL -o py.zip https://www.python.org/ftp/python/3.13.5/python-3.13.5-embed-amd64.zip && mkdir -p py && unzip -qo py.zip -d py
cat > t.py <<'X'
import hashlib, json, random, re, sqlite3, struct, threading, zlib, decimal, fractions, math, time
random.seed(5); out = []
def job(k):
    r = random.Random(k); h = hashlib.sha256(); d = bytes(r.randrange(256) for _ in range(60000))
    for _ in range(6): h.update(zlib.decompress(zlib.compress(d, 6))); d = d[::-1]
    v = [r.random() * 1e6 - 5e5 for _ in range(4000)]; v.sort(); h.update(struct.pack("<%dd" % len(v), *v)); h.update(repr([math.sin(x) * math.exp(-abs(x) / 1e5) for x in v]).encode())
    h.update(json.dumps({str(i): [i, -i, i / 7] for i in range(900)}).encode()); h.update(repr(re.findall(r"(\w)(\d+)", "a1b22c333" * 500)).encode())
    h.update(str(sum(decimal.Decimal(i) / 7 for i in range(1, 400))).encode()); h.update(str(sum(fractions.Fraction(1, i) for i in range(1, 120))).encode()); h.update(str(pow(3, 5000 + k, 10**200 + 7)).encode())
    c = sqlite3.connect(":memory:"); c.execute("create table t(a integer, b text, c real)"); c.executemany("insert into t values(?,?,?)", ((i, str(r.randrange(10**9)), r.random()) for i in range(4000))); h.update(repr(c.execute("select b, sum(a), round(avg(c), 9) from t group by substr(b, 1, 2) order by b limit 60").fetchall()).encode())
    out.append((k, h.hexdigest()))
ts = [threading.Thread(target=job, args=(k,)) for k in range(6)]; [t.start() for t in ts]; [t.join() for t in ts]
print(hashlib.sha256(repr(sorted(out)).encode()).hexdigest()[:24])
X
p() { local a b; a=$(date +%s%N); o=$(env "$@" timeout 600 "$R/bin/wine" py/python.exe t.py 2>/dev/null | tr -d '\r'); b=$(date +%s%N); echo "  $o $(( (b-a)/1000000 )) ms"; }
for i in 1 2; do p A=1; done; for i in 1 2 3 4; do p FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"; done; python3 -c "import sys" ; python3 t.py
echo "== start of a small program, 5 times each"
for m in off on; do for i in 1 2 3 4 5; do a=$(date +%s%N); if [ $m = on ]; then export FEX_DISKCACHE=1 FEX_DISKCACHEPATH="$W"; else unset FEX_DISKCACHE FEX_DISKCACHEPATH; fi; timeout 60 "$R/bin/wine" py/python.exe -c "print(1)" >/dev/null 2>&1; b=$(date +%s%N); echo -n "$m $(( (b-a)/1000000 )) "; done; echo; done
du -sh "$Q/fexcache"; rm -rf py py.zip *.o
