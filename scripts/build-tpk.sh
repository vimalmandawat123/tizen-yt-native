#!/usr/bin/env bash
set -euo pipefail

if [ ! -f build/arm/libtvcore.so ]; then
  echo "ERROR: build/arm/libtvcore.so not found. Run ./scripts/build-core.sh first."
  exit 1
fi

mkdir -p app/TizenYouTube/lib app/TizenYouTube/res app/TizenYouTube/shared/res
cp build/arm/libtvcore.so app/TizenYouTube/lib/libtvcore.so
cp remote-config.json app/TizenYouTube/res/remote-config.json

dotnet build app/TizenYouTube/TizenYouTube.csproj -c Release

TPK_PATH=$(ls app/TizenYouTube/bin/Release/tizen60/*.tpk | head -n 1)
if [ -z "$TPK_PATH" ] || [ ! -f "$TPK_PATH" ]; then
  echo "ERROR: No .tpk produced under app/TizenYouTube/bin/Release/tizen60/"
  exit 1
fi

REPACK_DIR=$(mktemp -d)
trap 'rm -rf "$REPACK_DIR"' EXIT

unzip -q "$TPK_PATH" -d "$REPACK_DIR"

# Fix Tizen.NET.Sdk + .NET 8 bug that places .deps.json in TPK root instead of bin/
if [ -f "$REPACK_DIR/TizenYouTube.deps.json" ]; then
  mv "$REPACK_DIR/TizenYouTube.deps.json" "$REPACK_DIR/bin/TizenYouTube.deps.json"
fi

for req in \
  "$REPACK_DIR/tizen-manifest.xml" \
  "$REPACK_DIR/bin/TizenYouTube.dll" \
  "$REPACK_DIR/bin/TizenYouTube.deps.json" \
  "$REPACK_DIR/lib/libtvcore.so" \
  "$REPACK_DIR/res/remote-config.json" \
  "$REPACK_DIR/shared/res/icon.png"; do
  if [ ! -f "$req" ]; then
    echo "ERROR: Missing required file in TPK: $req"
    exit 1
  fi
done

rm -f "$TPK_PATH"
if command -v python3 >/dev/null 2>&1; then
  python3 - "$TPK_PATH" "$REPACK_DIR" << 'PY'
import os, sys, zipfile
out_tpk = sys.argv[1]
root = sys.argv[2]
with zipfile.ZipFile(out_tpk, "w", zipfile.ZIP_DEFLATED) as zf:
    for dirpath, _, filenames in os.walk(root):
        for fn in filenames:
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, root).replace("\\", "/")
            zf.write(full, rel)
PY
elif command -v zip >/dev/null 2>&1; then
  (cd "$REPACK_DIR" && zip -rq - .) > "$TPK_PATH"
else
  powershell.exe -NoProfile -Command "Add-Type -AssemblyName System.IO.Compression.FileSystem; [System.IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path '$REPACK_DIR').Path, (Join-Path (Resolve-Path '.').Path '$TPK_PATH'))"
fi

echo "Verified and packaged .tpk at: $TPK_PATH"
