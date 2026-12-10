#!/usr/bin/env bash
set -euo pipefail

SO_FILE="$1"
MAX_GLIBC="2.24"

BAD_SYMS=$(arm-linux-gnueabi-readelf -V "$SO_FILE" | grep -oE 'GLIBC_[0-9]+\.[0-9]+' | sort -u | while read -r sym; do
    ver="${sym#GLIBC_}"
    if [ "$(printf '%s\n%s\n' "$MAX_GLIBC" "$ver" | sort -V | tail -n1)" != "$MAX_GLIBC" ]; then
        echo "$sym"
    fi
done)

if [ -n "$BAD_SYMS" ]; then
    echo "ERROR: $SO_FILE requires glibc newer than $MAX_GLIBC:"
    echo "$BAD_SYMS"
    exit 1
fi
echo "OK: $SO_FILE meets glibc <= $MAX_GLIBC requirement."
