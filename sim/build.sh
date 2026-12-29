#!/usr/bin/env bash
# Runs the real firmware code on a computer, with stand-ins for the board. Page: http://127.0.0.1:8099
cd "$(dirname "$0")" && mkdir -p build || exit 1
flags="-std=gnu++20 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -I. -iquote . -DEXPRESS_PORT=8100 -DPAGE_PORT=8099"
g++ $flags panel_test.cpp -o build/panel_test && ./build/panel_test && g++ $flags run.cpp -o build/difuse -lpthread && echo "Now run sim/build/difuse"
