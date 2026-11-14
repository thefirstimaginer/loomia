#!/bin/sh
# Loomia — abre o cliente a partir de um link loomia://
#
# Instalação manual (quem não usa o AppImage):
#   cp loomia-launch.sh ~/.local/bin/loomia-launch
#   xdg-mime default loomia-cliente.desktop x-scheme-handler/loomia
URL="$1"
if [ -z "$URL" ]; then
  echo "uso: loomia-launch loomia://launch?server=host:porta&token=..." >&2
  exit 2
fi
exec "loomia-client" "$URL"
