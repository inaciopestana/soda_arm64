#!/usr/bin/env bash
# usage: ring.sh NAME OUT WINE  (inside a dbus session with DISPLAY; xfwm4 is started here)
n=$1; o=$2; shift 2; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$o"
under() { xdotool mousemove $1 $2; sleep .3; eval "$(xdotool getmouselocation --shell)"; w=$WINDOW; echo "  pointer $1,$2 over: $(xprop -id $w WM_CLASS 2>/dev/null | sed 's/.*= //') $(xwininfo -id $w 2>/dev/null | grep -o 'Override Redirect State: .*\|Class: Input.*' | tr '\n' ' ')"; }
timeout 90 "$@" "$here/ring.exe" 34 > "$o/$n.log" 2> "$o/$n.err" & p=$!
for i in $(seq 60); do grep -q READY "$o/$n.log" && break; sleep 1; done; sleep 3
rect() { grep '^RECT' "$o/$n.log" | tail -1 | tr -d '\r'; }
import -window root "$o/$n-1-alone.png"; set -- $(rect); echo "main: $*"; L=$2 T=$3 R=$4 B=$5
under $((R+4)) $((T+100)); under $(((L+R)/2)) $((B+4)); under $((R-60)) $((T+100))
# resize by the right handle
xdotool mousemove $((R+4)) $((T+100)); sleep .3; xdotool mousedown 1; sleep .5; for k in 20 40 60 80; do xdotool mousemove $((R+4+k)) $((T+100)); sleep .2; done; xdotool mouseup 1; sleep 2; echo "after dragging the right handle by 80: $(rect)"; import -window root "$o/$n-2-wider.png"; set -- $(rect); L=$2 T=$3 R=$4 B=$5
# another program over the lower right part
xterm -geometry 60x20+$((R-200))+$((B-150)) -T other -bg '#224422' -e sleep 100 & x=$!; sleep 2; xdotool search --name '^other$' windowactivate; sleep 2; import -window root "$o/$n-3-covered.png"
under $((R+4)) $((B-60)); under $((R-100)) $((B+4)); under $((R+4)) $((T+60))
# back to the main window
xdotool mousemove $((L+60)) $((T+60)) click 1; sleep 2; import -window root "$o/$n-4-back.png"; under $((R+4)) $((B-60)); under $((R+4)) $((T+60))
for i in $(seq 40); do grep -q "STEP show" "$o/$n.log" && break; sleep 1; done; sleep 1; import -window root "$o/$n-5-show.png"; for i in $(seq 20); do grep -q "STEP back" "$o/$n.log" && break; sleep 1; done; sleep 1; import -window root "$o/$n-6-after.png"; set -- $(rect); under $(($4+4)) $(($3+60))
kill $x; wait $p; echo "exit $?; grips: $(grep -c GRIP "$o/$n.log")"; grep -i "x error\|badmatch\|protocol" "$o/$n.err" | head -5
