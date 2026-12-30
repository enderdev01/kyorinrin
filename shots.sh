#!/bin/sh
# Compila y guarda capturas del documento de ejemplo en claro y oscuro: ./shots.sh SALIDA
set -e
mkdir -p "$1/minima"
blood build kyorinrin.main -o "$1/kyorinrin" --dev
"$1/kyorinrin" --capturas "$1" "$PWD/ejemplo/ejemplo.md"
"$1/kyorinrin" --capturas "$1/minima" "$PWD/ejemplo/ejemplo.md" --minima
