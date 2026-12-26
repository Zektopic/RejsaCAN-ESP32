#!/bin/sh
# Tests the parts of the examples that need no ESP32, on a computer with a C compiler:
#   sh host_tests/run.sh
set -e
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror \
    -I../components/rejsacan/include -I../emulate_car_v2.x/main -I../sd_card_v3.x/main \
    host_tests.c -o "$out/host_tests"
"$out/host_tests"
