#!/bin/sh
# Builds the web version of Doom Chosen into out/web and DoomChosen-<version>-web.zip (the download the
# relay serves at /play/). Needs the Emscripten SDK (EMSDK set, emcc on the PATH), vcpkg
# (VCPKG_INSTALLATION_ROOT or VCPKG_ROOT) for SDL3, cmake, ninja, zip.
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
VCPKG=${VCPKG_INSTALLATION_ROOT:-$VCPKG_ROOT}
VERSION=$(sed -n 's/#define CHOSEN_VERSION "\(.*\)"/\1/p' src/ch_online.h)

# OpenAL Soft's headers (the EFX types the sound code is compiled with)
AL=$ROOT/build/openal-include
mkdir -p "$AL"
for h in al.h alc.h alext.h efx.h efx-presets.h; do
    [ -f "$AL/$h" ] || curl -fsSL -o "$AL/$h" "https://raw.githubusercontent.com/kcat/openal-soft/1.24.3/include/AL/$h"
done

cmake -S . -B build/web -DWEB_OPENAL_INCLUDE="$AL" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG/scripts/buildsystems/vcpkg.cmake" \
    -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE="$EMSDK/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake" \
    -DVCPKG_TARGET_TRIPLET=wasm32-emscripten \
    -DVCPKG_MANIFEST_DIR="$ROOT/web" \
    -DWITH_SNDFILE=OFF -DWITH_FLUIDSYNTH=OFF -DWITH_XMP=OFF -DWITH_DISCORD_RPC=OFF
cmake --build build/web

PK3=$(find build/web -name "woof.pk3" | head -1)
sh web/launcher/build-site.sh "$ROOT/out/web" web/game.js "$VERSION" "$ROOT/DoomChosen-$VERSION-web.zip" \
    build/web/src/woof.js build/web/src/woof.wasm "$PK3"
