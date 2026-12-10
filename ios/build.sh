#!/bin/bash
# [CHOSEN, not recovered] Builds OpenBF2.ipa, the iOS/iPadOS app (ios/README.md), unsigned apart
# from an ad-hoc signature, for Feather or another sideloading app to sign. Runs on a Mac with
# Xcode, CMake, Ninja and the native effect tools (.github/workflows/ios.yml installs them), from
# the repository's root. The IPA holds none of the game's files.
#   ios/build.sh [version] [build] [deps]    (deps: only the libraries, for the CI's cache)
set -euo pipefail

VERSION="${1:-0.1.0}"
BUILD="${2:-1}"
ONLY="${3:-}"
ROOT="$(pwd)"
SDL_TAG="release-3.4.22"
OPENAL_TAG="1.25.2"
DEPLOY="17.0"
IOS_FLAGS=(-G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64
	-DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOY" -DCMAKE_BUILD_TYPE=Release)
mkdir -p build

# SDL3 for iOS (window, input, controllers), static, installed into build/sdl-ios-prefix.
if [ ! -f build/sdl-ios-prefix/lib/cmake/SDL3/SDL3Config.cmake ]; then
	echo "== SDL3 $SDL_TAG"
	rm -rf build/sdl-src
	git clone --quiet --depth 1 --branch "$SDL_TAG" https://github.com/libsdl-org/SDL.git build/sdl-src
	cmake -S build/sdl-src -B build/sdl-ios "${IOS_FLAGS[@]}" -DSDL_SHARED=OFF -DSDL_STATIC=ON \
		-DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX="$ROOT/build/sdl-ios-prefix" > build/sdl-configure.log
	cmake --build build/sdl-ios > build/sdl-build.log || { tail -40 build/sdl-build.log; exit 1; }
	cmake --install build/sdl-ios > /dev/null
fi

# OpenAL Soft for iOS (the game's sound), static, installed into build/openal-ios-prefix. Its
# static library leaves out the fmt library it uses: merged in here.
if [ ! -f build/openal-ios-prefix/lib/libopenal.a ]; then
	echo "== OpenAL Soft $OPENAL_TAG"
	rm -rf build/openal-src
	git clone --quiet --depth 1 --branch "$OPENAL_TAG" https://github.com/kcat/openal-soft.git build/openal-src
	cmake -S build/openal-src -B build/openal-ios "${IOS_FLAGS[@]}" -DLIBTYPE=STATIC \
		-DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_ENABLE_MODULES=OFF \
		-DALSOFT_INSTALL_CONFIG=OFF -DALSOFT_INSTALL_HRTF_DATA=OFF -DALSOFT_INSTALL_AMBDEC_PRESETS=OFF \
		-DALSOFT_REQUIRE_COREAUDIO=ON -DCMAKE_INSTALL_PREFIX="$ROOT/build/openal-ios-prefix" \
		-DHAVE_WFUNCTION_EFFECTS=OFF > build/openal-configure.log # Xcode 26's clang rejects its 'nonblocking' callback otherwise
	cmake --build build/openal-ios > build/openal-build.log || { tail -40 build/openal-build.log; exit 1; }
	cmake --install build/openal-ios > /dev/null
	extra=$(find build/openal-ios -name '*fmt*.a' | tr '\n' ' ')
	if [ -n "$extra" ]; then
		echo "OpenAL Soft: merging $extra"
		libtool -static -o build/openal-ios-prefix/lib/libopenal-merged.a build/openal-ios-prefix/lib/libopenal.a $extra
		mv -f build/openal-ios-prefix/lib/libopenal-merged.a build/openal-ios-prefix/lib/libopenal.a
	fi
fi

# The native effect compiler (vkd3d-shader, MojoShader) for iOS: the game's shaders are compiled
# on the device while a level loads, as on the Mac.
echo "== native effect libraries"
bash ios/build-nativefx.sh "$ROOT/build/nativefx-ios" "$DEPLOY"
if [ "$ONLY" = deps ]; then
	exit 0
fi

# The game, as OpenBF2.app.
echo "== OpenBF2 $VERSION ($BUILD)"
cmake -S . -B build/ios "${IOS_FLAGS[@]}" \
	-DSDL3_DIR="$ROOT/build/sdl-ios-prefix/lib/cmake/SDL3" \
	-DOPENBF2_OPENAL_PREFIX="$ROOT/build/openal-ios-prefix" \
	-DBF2_FX_NATIVE_DEPS="$ROOT/build/nativefx-ios" \
	-DBF2_FRONTIER_DEFAULT_CONTINUE=ON -DBUILD_TESTING=OFF \
	-DBF2_GAME_DIR:PATH="$ROOT/build/no-game-content" \
	-DOPENBF2_VERSION="$VERSION" -DOPENBF2_BUILD="$BUILD" > build/ios-configure.log 2>&1 \
	|| { tail -80 build/ios-configure.log; exit 1; }
grep -E 'iOS|dice_py|SDL3|error|Error' build/ios-configure.log | head -20 || true
ninja -C build/ios -k 0 bf2_client

APP="$(find build/ios -maxdepth 3 -name 'OpenBF2.app' -type d | head -1)"
test -n "$APP" && test -x "$APP/OpenBF2"
plutil -lint "$APP/Info.plist"
otool -L "$APP/OpenBF2"
lipo "$APP/OpenBF2" -verify_arch arm64

# Ad-hoc signature (Feather signs it again with its certificate), then the IPA.
codesign --force --sign - --timestamp=none "$APP"
rm -rf build/ios/Payload "build/ios/OpenBF2-$VERSION.ipa"
mkdir -p build/ios/Payload
cp -R "$APP" build/ios/Payload/
(cd build/ios && zip -qry "OpenBF2-$VERSION.ipa" Payload)
ls -la "build/ios/OpenBF2-$VERSION.ipa"
du -sh "$APP"
