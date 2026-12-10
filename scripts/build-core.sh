#!/usr/bin/env bash
set -euo pipefail

docker build -t tizen-yt-toolchain ./toolchain

docker run --rm -v "$(pwd):/workspace" tizen-yt-toolchain bash -c "
    cmake -S core -B build/arm -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE=/workspace/toolchain/arm-tizen.cmake \
        -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build/arm && \
    arm-linux-gnueabi-strip build/arm/libtvcore.so && \
    bash toolchain/verify-glibc.sh build/arm/libtvcore.so
"
