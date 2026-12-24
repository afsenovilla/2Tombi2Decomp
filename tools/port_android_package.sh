#!/bin/bash
# The Android app of the port as one APK for 64-bit and 32-bit ARM devices (docs/PORT.md 0.9).
#   bash tools/port_android_package.sh OUT.apk [abis]      (default arm64-v8a,armeabi-v7a; x86_64 for the emulator)
# Needs: the matching build, the disc (game/usa.img, for the icon), ANDROID_HOME with platform 34, build-tools 34 and NDK
# 27.2.12479018, SDL2_SOURCE (an SDL2 2.30.x source tree), gradle, Java 17+, and what port/wasm/build.py needs.
# KEYSTORE=FILE signs with that key (made here when the file does not exist): an update installs over an older version only
# with the same key, so keep the file, and never commit it.  Never commit the APK either: it holds the game's code.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=$(realpath -m "$1"); ABIS=${2:-arm64-v8a,armeabi-v7a}
: "${ANDROID_HOME:?}" "${SDL2_SOURCE:?}"
[ "${SKIP_WASM:-0}" = 1 ] || python3 port/wasm/build.py --until w2c
# PUBLIC=1: a published APK holds no picture of the game, its icon is the painted 2
if [ "${PUBLIC:-0}" = 1 ]; then QT_QPA_PLATFORM=offscreen python3 tools/port_launcher.py --write-android-icon port/android/app/src/main/res
else python3 -I tools/android_icon.py game/usa.img port/android/app/src/main/res; fi
ARGS=()
if [ -n "${KEYSTORE:-}" ]; then
  [ -f "$KEYSTORE" ] || keytool -genkeypair -keystore "$KEYSTORE" -storepass tomba2-port -keypass tomba2-port -alias tomba2 -keyalg RSA -keysize 2048 \
    -validity 20000 -dname "CN=tomba2 port"
  ARGS+=("-Pkeystore=$(realpath "$KEYSTORE")")
fi
gradle -q -p port/android assembleRelease "-Psdl2Source=$SDL2_SOURCE" "-Pabis=$ABIS" "-PversionCode=$(git rev-list --count HEAD)" \
  "-PversionName=$(cat VERSION)$([ "${PUBLIC:-0}" = 1 ] || echo "-$(git rev-parse --short HEAD)")" "${ARGS[@]}"
mkdir -p "$(dirname "$OUT")"
cp port/android/app/build/outputs/apk/release/app-release.apk "$OUT"
ls -l "$OUT"
