#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
deps=.pio/libdeps/m5stack-stamps3
m5=${M5CARDPUTER_SRC:-$deps/M5Cardputer/src}
json=${ARDUINOJSON_SRC:-$deps/ArduinoJson/src}
if [ ! -f "$m5/utility/Keyboard/Keyboard.cpp" ] || [ ! -f "$json/ArduinoJson.h" ]; then
  echo 'Provide M5Cardputer 1.1.1 and ArduinoJson 7.3.2 via PlatformIO or M5CARDPUTER_SRC and ARDUINOJSON_SRC.' >&2
  exit 2
fi
tmp=$(mktemp -d)
trap 'rm -f "$tmp/run"; rmdir "$tmp"' EXIT
if grep -nE 'Display->printf\(' src/Views/CardputerView.cpp; then
  echo "Display text must be passed literally" >&2
  exit 1
fi
"${CXX:-c++}" -std=c++17 -funsigned-char -O0 -g0 \
  -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
  -DARDUINO_USB_MODE=0 -Itests/host/fakes -Ilib/USBHIDKeyboard -Isrc -Itest \
  -I"$m5" -I"$json" "$m5/utility/Keyboard/Keyboard.cpp" tests/host/regression.cpp tests/host/storage.cpp \
  lib/USBHIDKeyboard/USBHIDKeyboard.cpp lib/USBHIDKeyboard/KeyboardLayout_*.cpp \
  src/Inputs/CardputerInput.cpp src/Selectors/*.cpp src/Services/UsbService.cpp \
  src/Repositories/EntryRepository.cpp src/Services/EntryService.cpp src/Repositories/CategoryRepository.cpp src/Services/CategoryService.cpp \
  src/Controllers/EntryController.cpp src/Transformers/ModelTransformer.cpp src/Controllers/UtilityController.cpp src/Services/NvsService.cpp \
  src/Transformers/TimeTransformer.cpp src/Transformers/JsonTransformer.cpp -o "$tmp/run"
"$tmp/run"
