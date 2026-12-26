# two monitors: the released Soda, and the copy with the trial user32.dll
Q=$1; H=$(cd "$(dirname "$0")" && pwd); O=$Q/out; mkdir -p $O; R=$(ls -d $Q/new/*/ | head -1); R=${R%/}; [ -x $R/bin/wine ] || R=$(dirname $(dirname $(find $Q/new -path '*/bin/wine' | head -1))); echo "runner $R"
sudo sh -c "Xorg :9 -config $H/xorg.conf -noreset -ac -nolisten tcp vt7 > /tmp/xo.log 2>&1 &"; sleep 4; export DISPLAY=:9; xrandr --addmode DUMMY1 1920x1080; xrandr --output DUMMY1 --mode 1920x1080 --right-of DUMMY0; xrandr | grep -E "^Screen|connected (primary )?[0-9]"
xfwm4 --compositor=off > /dev/null 2>&1 & sleep 2
cp -al $R $Q/trial; cp --remove-destination $H/user32.dll $Q/trial/lib/wine/aarch64-windows/; chmod +x $H/*.arm64; mkdir -p /tmp/w; cp $H/fakeppt.exe /tmp/w/POWERPNT.EXE; cp $H/q.exe $H/monwatch.exe /tmp/w/
for v in released trial; do
  [ $v = trial ] && R=$Q/trial; export WINEPREFIX=$Q/p-$v FEX_APP_CONFIG=$R/share/fex-emu/Config.json FEX_APP_CONFIG_LOCATION=$R/share/fex-emu WINEDLLOVERRIDES="winemenubuilder=d;mscoree,mshtml=" SteamAppId=office365-powerpnt; [ $v = trial ] && export FAKEOK=1
  WINEDEBUG=-all timeout 200 $R/bin/wine wineboot -u > /dev/null 2>&1; echo "== $v"; WINEDEBUG=err+all timeout 90 $R/bin/wine /tmp/w/q.exe 2>&1 | grep -E "^[0-9]+ topo|^extend|^clone|^[0-9]+x|TRIAL" | cut -c1-240
  rm -f /tmp/w/stop; WINE_STACKDUMP=2 WINEDEBUG=err+all $R/bin/wine /tmp/w/POWERPNT.EXE > $O/$v.log 2>&1 & 
  ID=$($H/measure.arm64 window office365-powerpnt 60); echo "window $ID"; WINEDEBUG=-all $R/bin/wine /tmp/w/monwatch.exe "Z:\\tmp\\w\\follow.txt" "Z:\\tmp\\w\\stop" > /dev/null 2>&1 & sleep 5
  $H/measure.arm64 key F5; sleep 4; echo "second: $($H/eye.arm64 where 2048 0 1920 1080)"; $H/measure.arm64 key Escape; sleep 1; touch /tmp/wine-stackdump; sleep 4; touch /tmp/w/stop; sleep 1; $R/bin/wineserver -k; sleep 2; cat /tmp/w/follow.txt | cut -c1-230; grep -c "dump_thread_stack" $O/$v.log
done
