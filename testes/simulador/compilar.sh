#!/usr/bin/env bash
# Compila o programa do sensor para rodar no computador (Linux). Rode preparar.sh antes.
set -euo pipefail
cd "$(dirname "$0")"
FW=../../firmware/AuroraSensor
{ echo '#include "Arduino.h"'; cat "$FW/AuroraSensor.ino"; } > main_sim.cpp
g++ -std=c++17 -fpermissive -g -w -DARDUINO=10819 -DESP32 \
  -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 \
  -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0 -DARDUINOJSON_ENABLE_PROGMEM=0 \
  -I. -I"$FW" -Ilib/nucleo -Ilib/pubsubclient/src -Ilib/ArduinoJson/src \
  main_sim.cpp sim.cpp lib/nucleo/WString.cpp lib/pubsubclient/src/PubSubClient.cpp \
  -x c++ lib/nucleo/stdlib_noniso.c -x none -lpthread -lcrypto -o sim
echo "simulador compilado"
