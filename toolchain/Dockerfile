FROM debian:stretch-slim

RUN sed -i 's|deb.debian.org|archive.debian.org|g; s|security.debian.org|archive.debian.org|g; /stretch-updates/d' /etc/apt/sources.list && \
    apt-get -o Acquire::Check-Valid-Until=false update && \
    apt-get install -y --no-install-recommends \
        build-essential \
        curl \
        ninja-build \
        gcc-arm-linux-gnueabi \
        g++-arm-linux-gnueabi \
        binutils-arm-linux-gnueabi \
        pkg-config \
        git \
        ca-certificates && \
    curl -fsSL https://github.com/Kitware/CMake/releases/download/v3.16.9/cmake-3.16.9-Linux-x86_64.tar.gz \
        | tar -xz -C /usr/local --strip-components=1 && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
