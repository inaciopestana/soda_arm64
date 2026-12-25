#!/usr/bin/env bash
# Builds the single Office 365 package: runner + windows.ui used with Office 2108 + patches + installer.
# usage: bundle.sh <dir with downloaded artifacts> <output dir>
set -euo pipefail
dl=$1; out=$2; here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "$here/../.." && pwd)"
archive="$(find "$dl/new" -type f -name 'soda-*-aarch64.tar.xz' -print -quit)"; test -n "$archive"
name="$(basename "$archive" .tar.xz)"
old="$(find "$dl/old" -type f -name 'soda-*-d41f80e-aarch64.tar.xz' -print -quit)"; test -n "$old"
pkg="$out/soda-office365-arm64"; mkdir -p "$pkg" "$out/tmp"
tar -xJf "$old" -C "$out/tmp" --wildcards '*/lib/wine/aarch64-windows/windows.ui.dll'
ui="$(find "$out/tmp" -name windows.ui.dll -print -quit)"
sha256sum "$ui" | grep -E '^d2420daf1e60beac5171'
cp "$ui" "$pkg/windows.ui.2108.dll"
cp "$archive" "$pkg/"
tar -C "$repo" -cJf "$pkg/patches.tar.xz" wine-tkg-userpatches fex-userpatches
sed "s/@NOME@/$name/g" "$here/install.sh" > "$pkg/install.sh"; chmod 755 "$pkg/install.sh"
sha="$(tar -xJOf "$archive" "$name/share/soda/build.json" | jq -r .source_identities.recipe.revision)"
sed "s/@NOME@/$name/g; s/@SHA@/$sha/g; s/@WINE@/${VALVE_WINE_COMMIT:-0509a0b}/g" "$here/README.txt" > "$pkg/README.txt"
( cd "$pkg" && sha256sum "$name.tar.xz" windows.ui.2108.dll patches.tar.xz > SHA256SUMS )
( cd "$out" && zip -0 -q -r soda-office365-arm64.zip soda-office365-arm64 && sha256sum soda-office365-arm64.zip | tee soda-office365-arm64.zip.sha256 )
echo "$name" > "$out/name"; ls -la "$out" "$pkg"
