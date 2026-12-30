#!/usr/bin/env bash
# Baixa as bibliotecas usadas pelo simulador, em versões fixas, para ./lib
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p lib
baixa() {  # pasta  repositorio  commit
  [ -d "lib/$1" ] && return
  mkdir -p "lib/$1.tmp"
  curl -fsSL "https://codeload.github.com/$2/tar.gz/$3" | tar xz --strip-components=1 -C "lib/$1.tmp"
  mv "lib/$1.tmp" "lib/$1"
}
baixa ArduinoJson bblanchon/ArduinoJson 7d842ebd45cabd908f0ea5575a590e44a8b05700
baixa pubsubclient knolleary/pubsubclient 4eb0dc703522f687bbe4629b8252b0d71e6771f2
mkdir -p lib/nucleo
for f in WString.cpp WString.h stdlib_noniso.c stdlib_noniso.h; do
  [ -f "lib/nucleo/$f" ] || curl -fsSL -o "lib/nucleo/$f" \
    "https://raw.githubusercontent.com/espressif/arduino-esp32/f26ae760903e2b19d8235984e2de3b488e0b90b8/cores/esp32/$f"
done
echo "bibliotecas prontas em $(pwd)/lib"
