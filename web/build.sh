#!/usr/bin/env bash
# Übersetzt die Oberfläche der Firmware für den Browser: docs/demo/ui.js und ui.wasm.
# Braucht Emscripten (https://emscripten.org) und einmal "pio run -e debug" (lädt LVGL und ArduinoJson).
set -euo pipefail
cd "$(dirname "$0")/.."
[ -f ~/emsdk/emsdk_env.sh ] && source ~/emsdk/emsdk_env.sh >/dev/null 2>&1
LIBS=.pio/libdeps/debug
OUT=.pio/web
export FLAGS="-O2 -DUI_DEBUG -DLV_CONF_INCLUDE_SIMPLE -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -D_GNU_SOURCE -Iweb/shim -Isrc -I$LIBS/lvgl -I$LIBS/ArduinoJson/src"
mkdir -p "$OUT" docs/demo

compile() {   # nur, was sich geändert hat
  local obj=".pio/web/$(echo "$1" | tr / _).o"
  if [ "$obj" -nt "$1" ] && [ -f "$obj.d" ] && ! find $(sed 's/^[^:]*://; s/\\$//' "$obj.d") -newer "$obj" 2>/dev/null | grep -q .; then return; fi
  case "$1" in
    *.cpp) em++ $FLAGS -std=gnu++20 -Wno-deprecated-enum-enum-conversion -MMD -MF "$obj.d" -c "$1" -o "$obj" ;;
    *)     emcc $FLAGS -MMD -MF "$obj.d" -c "$1" -o "$obj" ;;
  esac
}
export -f compile

SOURCES=$(find "$LIBS/lvgl/src" -name '*.c'
  ls src/main.cpp src/config/*.cpp src/api/*.cpp src/hardware/Encoders.cpp src/hardware/FaderTarget.cpp src/network/WiFiSetup.cpp \
     src/ui/Theme.cpp src/ui/Lang.cpp src/ui/fonts_umlaut.c src/ui/views/*.cpp web/runtime.cpp)
echo "$SOURCES" | xargs -P "$(( $(nproc) > 2 ? $(nproc) - 2 : 1 ))" -I{} bash -c 'compile {}'

# Die Tasks der Firmware wechseln sich über Fibers ab, LVGL selbst wird nie unterbrochen
echo "$SOURCES" | sed "s|/|_|g; s|^|$OUT/|; s|$|.o|" > "$OUT/objs.txt"
em++ -O2 @"$OUT/objs.txt" -o docs/demo/ui.js \
  -sASYNCIFY -sASYNCIFY_REMOVE='["lv_*"]' -sSTACK_SIZE=1MB -sINITIAL_MEMORY=48MB \
  -sMODULARIZE -sEXPORT_NAME=createDisplay -sENVIRONMENT=web -sFILESYSTEM=0 \
  -sEXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8 -sEXPORTED_FUNCTIONS=_malloc,_free \
  -sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE='$stringToNewUTF8'
ls -l docs/demo
