#!/usr/bin/env bash
# Installs the Soda ARM64 runner with the Office 365 fixes. No arguments needed:
#     bash install.sh
# It goes to ~/.local/share/bottles/runners if that folder exists, otherwise to ~/.local/share/office365/runners.
# For another folder: bash install.sh /path/of/the/runners
# A runner that already exists with the same name is not touched, and neither are the others.
set -eu
NAME="@NOME@"
die() { echo "ERROR: $*" >&2; exit 1; }
[ "$(uname -m)" = aarch64 ] || die "this runner is only for ARM64 (aarch64); this machine is $(uname -m)"
here="$(cd "$(dirname "$0")" && pwd)"
if [ -n "${1:-}" ]; then D="$1"
elif [ -d "$HOME/.local/share/bottles/runners" ]; then D="$HOME/.local/share/bottles/runners"
else D="$HOME/.local/share/office365/runners"; fi
if [ -x "$D/$NAME/bin/wine" ]; then
  echo "RESULT: already installed in $D/$NAME (nothing was changed)"; exit 0
fi
[ ! -e "$D/$NAME" ] || die "$D/$NAME exists but is incomplete; check it and remove that folder first"
mkdir -p "$D"
free=$(df -Pk "$D" | awk 'NR==2 {print $4}')
[ "$free" -ge 4000000 ] || die "about 4 GB of free space are needed in $D"
echo "== checking the files"
( cd "$here" && sha256sum --quiet -c SHA256SUMS ) || die "a file is damaged; download the zip again"
P="$D/.$NAME.partial"
[ ! -e "$P" ] || rm -rf "${P:?}"
mkdir "$P"
echo "== unpacking (1 to 3 minutes)"
tar -xJf "$here/$NAME.tar.xz" -C "$P" || die "could not unpack"
install -D -m 644 "$here/windows.ui.2108.dll" "$P/$NAME/share/office365/windows.ui.2108.dll"
"$P/$NAME/bin/wine" --version || die "Wine did not start; the lines above say why"
mv "$P/$NAME" "$D/$NAME"
rmdir "$P"
echo "RESULT: ok, runner in $D/$NAME"
