#!/bin/sh
set -eu
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cmake -S . -B "$build" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_C_FLAGS="-std=gnu11"
cmake --build "$build" -j 4
cc -Isrc tests/config.c src/init.c -lpcap -o "$build/config"
cc -Isrc tests/heartbeat.c src/mentohust_encryption/mento_myfun.c -o "$build/heartbeat"
cc -std=gnu11 -Isrc tests/session.c src/connectivity.c src/init.c src/functions.c src/construct_eap_frames.c \
  src/strnormalize.c "$build/lib/libmentohust_encryption.a" -lpcap -o "$build/session"
cc -Isrc tests/connectivity.c -o "$build/connectivity"
"$build/connectivity"
"$build/config"
"$build/heartbeat"
"$build/session"
echo "All tests passed"
