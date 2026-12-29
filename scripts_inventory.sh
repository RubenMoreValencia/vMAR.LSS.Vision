#!/bin/sh
set -eu
BASE="${1:?Uso: sh scripts_inventory.sh /ruta/a/carpetas_hermanas}"
for repo in vMAR.Image vMAR.Prototypes vMAR.LSS vMAR.LSS.ES vMAR.LSS.Lexico vMAR.LSS.PLN vMAR.MLP
do
  printf '\n=== %s ===\n' "$repo"
  if git -C "$BASE/$repo" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    git -C "$BASE/$repo" rev-parse HEAD
    git -C "$BASE/$repo" status --short
  else
    printf 'NO DISPONIBLE\n'
  fi
done
