#!/usr/bin/env bash
# the measuring tool on ARM64, with a terminal that answers after a known time
Q="$1"; cd "$(dirname "$0")"; mkdir -p "$Q/out"; chmod 755 measure
./measure probe
xterm -class steam_app_office365-winword -fa Monospace -fs 14 -geometry 100x36+40+40 -e python3 slowterm.py & X=$!
ID="$(./measure window office365-winword 20)"; echo "window $ID"; W="${ID%% *}"
./measure idle 2; ./measure quiet 3 10; ./measure click "$W" 50 50; sleep 1; ./measure page "$W" 20 Next Prior 20 35 60 40; kill $X
