#!/usr/bin/env bash
# Compile an Arduino Uno sketch (.ino) with avr-gcc + the official ArduinoCore-avr,
# mirroring the Arduino IDE flags. Usage: build.sh <sketch_dir> <out_dir>
# Requires CORE_DIR (ArduinoCore-avr checkout) and SERVO_DIR (arduino-libraries/Servo).
set -euo pipefail
SK=$1; OUT=$2; mkdir -p "$OUT"
CORE=${CORE_DIR:?}/cores/arduino; VAR=${CORE_DIR}/variants/standard
SERVO=${SERVO_DIR:?}/src
FL="-mmcu=atmega328p -DF_CPU=16000000L -DARDUINO=10819 -DARDUINO_AVR_UNO -DARDUINO_ARCH_AVR -Os -g -w -ffunction-sections -fdata-sections -flto"
INC="-I$CORE -I$VAR -I$SERVO"
NAME=$(basename "$SK")
# Arduino-style preprocessing: prepend Arduino.h; prototypes are written in the sketch itself.
{ echo '#include <Arduino.h>'; echo "#line 1 \"$NAME.ino\""; cat "$SK/$NAME.ino"; } > "$OUT/$NAME.cpp"
OBJS=()
for f in "$CORE"/*.c "$SERVO"/avr/*.cpp; do o="$OUT/$(basename "$f").o"
  case $f in *.c) avr-gcc -std=gnu11 $FL $INC -c "$f" -o "$o";; *) avr-g++ -std=gnu++11 -fpermissive -fno-exceptions -fno-threadsafe-statics $FL $INC -c "$f" -o "$o";; esac; OBJS+=("$o"); done
for f in "$CORE"/*.cpp; do o="$OUT/$(basename "$f").o"; avr-g++ -std=gnu++11 -fpermissive -fno-exceptions -fno-threadsafe-statics $FL $INC -c "$f" -o "$o"; OBJS+=("$o"); done
for f in "$CORE"/*.S; do o="$OUT/$(basename "$f").o"; avr-gcc -x assembler-with-cpp $FL $INC -c "$f" -o "$o"; OBJS+=("$o"); done
avr-g++ -std=gnu++11 -fpermissive -fno-exceptions -fno-threadsafe-statics -Wall -Wextra $FL $INC -c "$OUT/$NAME.cpp" -o "$OUT/sketch.o"
avr-gcc -w -Os -g -flto -fuse-linker-plugin -Wl,--gc-sections -mmcu=atmega328p -o "$OUT/$NAME.elf" "$OUT/sketch.o" "${OBJS[@]}" -lm
avr-objcopy -O ihex -R .eeprom "$OUT/$NAME.elf" "$OUT/$NAME.hex"
avr-size -C --mcu=atmega328p "$OUT/$NAME.elf" | grep -E "Program|Data"
