#!/usr/bin/env bash
# How long the installation of Wine Mono takes on ARM64, with this package and with the published r7. usage: mono-time.sh RUNNER WORKDIR
set -uo pipefail
r8=$1; w=$2; mkdir -p "$w"
curl -fsSL -o "$w/r7.zip" "https://github.com/$GITHUB_REPOSITORY/releases/download/soda-office365-r7/soda-office365-arm64.zip" && unzip -q "$w/r7.zip" -d "$w/r7" && bash "$w/r7/soda-office365-arm64/install.sh" "$w/r7runners" > /dev/null
r7="$(find "$w/r7runners" -mindepth 1 -maxdepth 1 -type d | head -1)"
unset LD_PRELOAD; export WINEDEBUG=-all LIBGL_ALWAYS_SOFTWARE=1
watch_mono() { # NAME LIMIT
  local s=$SECONDS p
  while [ $((SECONDS - s)) -lt "$2" ]; do
    sleep 5; p="$(pgrep -f 'rundll32.*install_mono' | head -1)"
    echo "  $1 $((SECONDS - s)) s: files $(find "$WINEPREFIX/drive_c/windows/mono" -type f 2>/dev/null | wc -l) temp $(find "$WINEPREFIX/drive_c/users" "$WINEPREFIX/drive_c/windows/temp" "$WINEPREFIX/drive_c/windows/Installer" -type f 2>/dev/null | wc -l) $(ps -o time=,stat=,rss= -p "${p:-0}" 2>/dev/null)"
    [ -n "$p" ] || break
  done
}
for v in r8 r7; do
  r="${!v}"; echo "=== $v $(basename "$r")"
  export WINEPREFIX="$w/pfx-$v" FEX_APP_CONFIG="$r/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$r/share/fex-emu"
  WINEDLLOVERRIDES='winemenubuilder=d;mscoree=d;mshtml=d' timeout 600 "$r/bin/wine" wineboot -u; "$r/bin/wineserver" -w
  export WINEDLLOVERRIDES='winemenubuilder=d'
  WINEDEBUG=err+all,warn+msi timeout 400 "$r/bin/wine" control.exe appwiz.cpl install_mono > "$w/mono-$v.log" 2>&1 &
  watch_mono "$v install" 300
  if pgrep -f 'rundll32.*install_mono' > /dev/null; then
    echo "STUCK $v"; P="$(pgrep -f 'rundll32.*install_mono' | head -1)"
    for t in /proc/"$P"/task/*; do echo "   $(cat "$t/comm") $(cut -d' ' -f14,15 "$t/stat") $(cat "$t/wchan" 2>/dev/null)"; done
  fi
  "$r/bin/wineserver" -k; timeout 60 "$r/bin/wineserver" -w; wait
  echo "$v log: $(wc -l < "$w/mono-$v.log") lines"; sort "$w/mono-$v.log" | sed 's/^[0-9a-f]*://' | uniq -c | sort -rn | head -12 | cut -c1-220
done
