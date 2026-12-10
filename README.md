# Tizen YouTube Native

A ground-up, open-source native YouTube TV client for Samsung Smart TVs (**Tizen 5.5+ / 2020 models and newer**). It pairs a **C# TizenFX NUI** frontend matching the official YouTube TV layout with a **C++17** playback and networking engine (`libtvcore.so`) that bypasses the TV's browser and HTML5/MSE stack entirely.

## Features

- **Native Hardware Playback:** Feeds fragmented MP4 (H.264, AV1, AAC, AC-3/E-AC-3) and WebM (VP9, Opus) elementary streams directly to Samsung's `libesplusplayer.so` hardware decoders.
- **HDR10 / HLG & 5.1 Surround:** Parses `colr`, `mdcv`, and `clli` boxes for HDR10/HLG signaling and supports 5.1 Dolby Digital / Digital+ passthrough.
- **YouTube TV NUI Interface:** 60fps DALi-accelerated dark UI with collapsible left navigation rail, virtualized horizontal shelves, 16:9 focus-scaled video cards, split-screen A-Z search keyboard, Channel pages, Library, and 9:16 Shorts player.
- **SponsorBlock Integration:** Automatically detects and highlights sponsor, intro, outro, and self-promo segments on the seekbar with live skip toasts.
- **YouTube Music Mode:** Audio-only playback with album art and line-by-line synced lyrics via LRCLIB.
- **Google TV QR Sign-In:** Device-code OAuth 2.0 flow with automatic token refresh and local persistence.
- **QuickJS-ng Fallback Solver:** Sandboxed (32 MB RAM cap) ES2023 runtime for deciphering `signatureCipher` and `n`-throttling parameters when direct stream URLs are unavailable.
- **OTA Config (`remote-config.json`):** Update InnerTube client versions and endpoints without rebuilding the `.tpk`.

## Quick Start

### 1. Run Unit Tests & CLI on PC (No TV Required)
```bash
cmake -S core -B build/host -DCMAKE_BUILD_TYPE=Release
cmake --build build/host -j
ctest --test-dir build/host --output-on-failure

./build/host/cli_runner --home
./build/host/cli_runner --search "4k hdr demo"
./build/host/cli_runner --play dQw4w9WgXcQ
```

### 2. Cross-Compile `libtvcore.so` & Build `.tpk`
```bash
chmod +x scripts/*.sh toolchain/verify-glibc.sh
./scripts/build-core.sh
./scripts/build-tpk.sh
```

### 3. Sign & Install on Samsung TV
1. On your TV, open **Apps**, press `1 2 3 4 5`, enable **Developer Mode**, enter your PC's IP, and reboot the TV.
2. Run:
```bash
./scripts/deploy-tv.sh <TV_IP_ADDRESS> [CERT_PROFILE_NAME]
```
### 4. Can Install through Apps2Samsung
1. On your TV, open **Apps**, press `1 2 3 4 5`, enable **Developer Mode**, enter Host PC IP , and reboot the TV.
2. Open Apps2Samsung on your computer or phone and pick the TV.
3. Pick your own .wgt or .tpk, and press Install.
