#!/usr/bin/env bash
set -euo pipefail

dotnet build app/TizenYouTube/TizenYouTube.csproj -c Release
echo "Built .tpk under app/TizenYouTube/bin/Release/tizen60/"
