# two monitors: the released Soda, and a copy with the corrected files of a build
Q=$1; H=$(cd "$(dirname "$0")" && pwd); O=$Q/out; mkdir -p $O; R=$(ls -d $Q/new/*/ | head -1); R=${R%/}; [ -x $R/bin/wine ] || R=$(dirname $(dirname $(find $Q/new -path '*/bin/wine' | head -1))); echo "runner $R"
sudo sh -c "Xorg :9 -config $H/xorg.conf -noreset -ac -nolisten tcp vt7 > /tmp/xo.log 2>&1 &"; sleep 4; export DISPLAY=:9; xrandr --addmode DUMMY1 1920x1080; xrandr --output DUMMY1 --mode 1920x1080 --right-of DUMMY0; xrandr | grep -E "^Screen|connected (primary )?[0-9]"
FB=$(xrandr | sed -nE "s/^DUMMY0 connected (primary )?([0-9]+x[0-9]+)\+.*/\2/p"); echo "main $FB"
xfwm4 --compositor=off > /dev/null 2>&1 & sleep 2
B=$(dirname $(dirname $(find $Q/build -path '*/bin/wine' | head -1))); echo "build $B"
cp -al $R $Q/trial; for f in aarch64-unix/winex11.so aarch64-unix/win32u.so aarch64-windows/uiautomationcore.dll x86_64-windows/uiautomationcore.dll i386-windows/uiautomationcore.dll; do if [ -f $B/lib/wine/$f ]; then cp --remove-destination $B/lib/wine/$f $Q/trial/lib/wine/$f; install -D $B/lib/wine/$f $O/files/lib/wine/$f; ls -la $Q/trial/lib/wine/$f | awk '{print $5, $9}'; else echo "missing $f"; fi; done
chmod +x $H/*.arm64; mkdir -p /tmp/w; cp $H/*.exe /tmp/w/
for v in released corrected; do
  [ $v = corrected ] && R=$Q/trial; export WINEPREFIX=$Q/p-$v FEX_APP_CONFIG=$R/share/fex-emu/Config.json FEX_APP_CONFIG_LOCATION=$R/share/fex-emu WINEDLLOVERRIDES="winemenubuilder=d;mscoree,mshtml=" WINEDEBUG=-all
  timeout 200 $R/bin/wine wineboot -u > /dev/null 2>&1; $R/bin/wineserver -w; echo "== $v"
  for a in 0 1; do echo "-- focus event, first window takes events: $a"; timeout 90 $R/bin/wine /tmp/w/uialoop.exe $a 2>/dev/null | grep -a RESULT; done
  $R/bin/wineserver -k; sleep 1
  for s in 0 1; do echo "-- slide on monitor $((s + 1)), presenter on the other"; timeout 60 $R/bin/wine /tmp/w/full.exe $s 5 2>/dev/null & P=$!; sleep 11; $H/eye.arm64 tree | grep -A2 "class steam\|class wine" | grep -v input-only | tail -6; wait $P; done
  echo "-- monitor out and in while a program runs"; (timeout 60 $R/bin/wine /tmp/w/topo.exe 10 2>/dev/null) & P=$!; sleep 5; xrandr --output DUMMY1 --off --fb $FB; sleep 2.5; xrandr --output DUMMY1 --mode 1920x1080 --right-of DUMMY0; wait $P
  echo "-- monitor out while only the server lives"; $R/bin/wineserver -k; sleep 1; $R/bin/wineserver -p30; timeout 60 $R/bin/wine /tmp/w/topo.exe 2>/dev/null; sleep 5; xrandr --output DUMMY1 --off --fb $FB; sleep 1; timeout 60 $R/bin/wine /tmp/w/topo.exe 2>/dev/null; xrandr --output DUMMY1 --mode 1920x1080 --right-of DUMMY0; $R/bin/wineserver -k; sleep 1
done
