#!/usr/bin/env bash
# the recorder of the animation trial, against a stand-in library
Q="$1"; here="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$Q/out"; N="$(ls -d "$Q"/new/soda-*-aarch64 | head -1)"; F="$N-film"
cp -a "$N" "$F"; cp --remove-destination "$here/wined3d.dll" "$here/user32.dll" "$F/lib/wine/aarch64-windows/"
export WINEDEBUG=-all WINEDLLOVERRIDES="winemenubuilder=d;mscoree=d;mshtml=d" WINEPREFIX="$Q/pfx" LIBGL_ALWAYS_SOFTWARE=1
go() { FEX_APP_CONFIG="$F/share/fex-emu/Config.json" FEX_APP_CONFIG_LOCATION="$F/share/fex-emu" timeout -s KILL 90 "$F/bin/wine" "$@" 2>&1 | tr -d '\r'; }
go wineboot -u >/dev/null; cd "$here"; w() { printf 'Z:%s' "${1//\//\\}"; }
export FRAMEREC_DLL="$(w "$here/framerec.dll")" FRAMEREC_OUT="$(w "$Q/out/plain")"
echo "== stand-in library"; go ./host.exe
echo "== forced"; TRIAL_MINANIMATE=1 TRIAL_DRAGFULL=1 FRAMEREC_FORCE=1 FRAMEREC_OUT="$(w "$Q/out/forced")" go ./host.exe
echo "== Direct3D window"; FRAMEREC_OUT="$(w "$Q/out/window")" timeout 40 bash -c "$(declare -f go); F='$F'; go ./sw.exe" | tail -5
for f in "$Q"/out/*; do echo "== $(basename "$f") $(wc -l < "$f") lines"; head -n 14 "$f"; echo ...; tail -n 5 "$f"; grep "^S" "$f" | head -n 12; done
for f in "$Q"/out/*; do head -n 400 "$f" > "$f.short"; rm "$f"; done
"$F/bin/wineserver" -k; "$F/bin/wineserver" -w
