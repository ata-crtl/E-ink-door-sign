#!/bin/sh
# Runs the firmware in Espressif's simulator. Needs PlatformIO, and QEMU=path to qemu-system-xtensa
set -e
cd "$(dirname "$0")"
pio run | grep -E "error|SUCCESS|FAILED|undefined" || true
B=/tmp/door-sign-sim/sim; P=$HOME/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin
python3 - "$B" "$P" <<'P'
import sys
b,p=sys.argv[1:]; f=bytearray(b'\xff'*0x800000)
for at,n in ((0,b+'/bootloader.bin'),(0x8000,b+'/partitions.bin'),(0xe000,p),(0x10000,b+'/firmware.bin')):
    d=open(n,'rb').read(); f[at:at+len(d)]=d
f[0x7F0000:0x7F0004]=len(d).to_bytes(4,'little')  # tells the pretend phone how long the update is
open(b+'/flash.bin','wb').write(f)
P
timeout ${SECS:-240} "$QEMU" -nographic -machine esp32s3 -drive file=$B/flash.bin,if=mtd,format=raw -serial file:/tmp/door-sign-sim.log -monitor none || true
