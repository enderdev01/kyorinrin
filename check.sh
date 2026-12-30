#!/bin/sh
# Revisa el código y pasa las pruebas.
cd "$(dirname "$0")" && blood check $(ls *.blood | grep -v '^package.blood$') && blood test "$@"
