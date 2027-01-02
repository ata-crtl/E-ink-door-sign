#!/bin/sh
# Builds and runs the tests on a computer: sh build.sh
set -e
cd "$(dirname "$0")"
gcc -c -O1 ../door-sign/src/qr_code.c -o /tmp/qr.o
g++ -std=gnu++17 -Wall -Wextra -Wno-misleading-indentation -Wno-unused-result -O1 -g -fsanitize=address,undefined host.cpp ../door-sign/src/store.cpp ../door-sign/src/api.cpp ../door-sign/src/canvas.cpp ../door-sign/src/screens.cpp /tmp/qr.o -o /tmp/door-sign-host
rm -rf /tmp/door-sign-units && /tmp/door-sign-host units /tmp/door-sign-units
