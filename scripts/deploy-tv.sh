#!/usr/bin/env bash
set -euo pipefail

TV_IP="${1:?Usage: ./scripts/deploy-tv.sh <TV_IP_ADDRESS> [CERT_PROFILE]}"
CERT_PROFILE="${2:-SamsungTV}"
APP_ID="org.tizenyt.native"
TPK_DIR="app/TizenYouTube/bin/Release/tizen55"

echo "==> 1. Building C++ core & C# .tpk..."
./scripts/build-core.sh
./scripts/build-tpk.sh

TPK_FILE=$(find "$TPK_DIR" -maxdepth 1 -name "*.tpk" | head -n 1)
if [ -z "$TPK_FILE" ]; then
    echo "ERROR: No .tpk found in $TPK_DIR"
    exit 1
fi

echo "==> 2. Signing $TPK_FILE with profile '$CERT_PROFILE'..."
tizen package -t tpk -s "$CERT_PROFILE" -- "$TPK_FILE"

echo "==> 3. Connecting to Samsung TV at $TV_IP:26101..."
sdb connect "${TV_IP}:26101"
sdb devices

echo "==> 4. Installing .tpk on TV..."
sdb -s "${TV_IP}:26101" install "$TPK_FILE"

echo "==> 5. Launching $APP_ID..."
sdb -s "${TV_IP}:26101" shell app_launcher -s "$APP_ID"

echo "==> 6. Tailing live TV logs (Ctrl+C to stop)..."
sdb -s "${TV_IP}:26101" dlog TizenYouTube:D
