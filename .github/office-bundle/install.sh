#!/usr/bin/env bash
# Instala o runner Soda ARM64 com as correcoes do Office 365. Nao precisa de argumentos:
#     bash install.sh
# Vai para ~/.local/share/bottles/runners se essa pasta existir; senao, ~/.local/share/office365/runners.
# Para outra pasta: bash install.sh /caminho/dos/runners
# Um runner que ja exista com o mesmo nome nao e tocado; os outros runners tambem nao.
set -eu
NOME="@NOME@"
morre() { echo "ERRO: $*" >&2; exit 1; }
[ "$(uname -m)" = aarch64 ] || morre "este runner e so para ARM64 (aarch64); aqui e $(uname -m)"
aqui="$(cd "$(dirname "$0")" && pwd)"
if [ -n "${1:-}" ]; then D="$1"
elif [ -d "$HOME/.local/share/bottles/runners" ]; then D="$HOME/.local/share/bottles/runners"
else D="$HOME/.local/share/office365/runners"; fi
if [ -x "$D/$NOME/bin/wine" ]; then
  echo "RESULTADO: ja instalado em $D/$NOME (nada foi mudado)"; exit 0
fi
[ ! -e "$D/$NOME" ] || morre "existe $D/$NOME, mas incompleto; confira e apague essa pasta antes"
mkdir -p "$D"
livre=$(df -Pk "$D" | awk 'NR==2 {print $4}')
[ "$livre" -ge 4000000 ] || morre "preciso de uns 4 GB livres em $D"
echo "== conferindo os arquivos"
( cd "$aqui" && sha256sum --quiet -c SHA256SUMS ) || morre "algum arquivo veio com defeito; baixe o zip de novo"
P="$D/.$NOME.parcial"
[ ! -e "$P" ] || rm -rf "${P:?}"
mkdir "$P"
echo "== extraindo (1 a 3 minutos)"
tar -xJf "$aqui/$NOME.tar.xz" -C "$P" || morre "nao consegui extrair"
install -D -m 644 "$aqui/windows.ui.2108.dll" "$P/$NOME/share/office365/windows.ui.2108.dll"
"$P/$NOME/bin/wine" --version || morre "o Wine nao abriu; me mande as linhas acima"
mv "$P/$NOME" "$D/$NOME"
rmdir "$P"
echo "RESULTADO: ok, runner em $D/$NOME"
