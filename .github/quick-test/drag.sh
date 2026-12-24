#!/usr/bin/env bash
# drags the right handle several times. usage: drag.sh NAME OUT WINE [noact]
n=$1; o=$2; w=$3; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$o"
timeout 90 "$w" "$here/ring.exe" 45 $4 > "$o/$n.log" 2> "$o/$n.err" & p=$!
for i in $(seq 60); do grep -q READY "$o/$n.log" && break; sleep 1; done; sleep 3
rect() { grep '^RECT' "$o/$n.log" | tail -1 | tr -d '\r'; }
for t in 1 2 3 4; do set -- $(rect); R=$4 T=$3; echo "== drag $t from: $*, active $(xdotool getactivewindow getwindowname 2>/dev/null)"
  xdotool mousemove $((R+4)) $((T+100)); sleep .3; xdotool mousedown 1; sleep 1; for k in 10 20 30 40 50; do xdotool mousemove $((R+4+k)) $((T+100)); sleep .3; done; xdotool mouseup 1; sleep 1.5; echo "   to: $(rect)"; done
wait $p; tr -d '\r' < "$o/$n.log" | grep "GRIP\|ACTIVE" | tr '\n' ' '; echo
