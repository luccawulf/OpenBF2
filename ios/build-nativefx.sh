#!/bin/bash
# [CHOSEN, not recovered] iOS port (ios/README.md): the native effect compiler's libraries for
# iOS arm64, as tools/macos/nativefx/build.sh and build-vkd3d.sh build them for the Mac:
# vkd3d-shader 2.1 (LGPL-2.1+) with tools/macos/vkd3d-patches, and MojoShader (zlib) with
# tools/macos/d3dxfx/patches, both from pinned sources. Writes the layout
# Code/BF2/Platform/Gfx/Effect/CMakeLists.txt expects (BF2_FX_NATIVE_DEPS):
#   <out>/vkd3d-src/include, <out>/vkd3d-src/.bf2-patches, <out>/vkd3d/.libs/libvkd3d-{shader,common}.a,
#   <out>/mojo-src/mojoshader.h, <out>/mojo/libmojoshader.a
# Needs flex, bison, widl (mingw-w64), autotools, Perl's JSON module and the Vulkan/SPIR-V headers,
# as the Mac CI job installs them (.github/workflows/build.yml).
#   ios/build-nativefx.sh <out> <deployment target>
set -euo pipefail

OUT="$1"
DEPLOY="$2"
ROOT="$(pwd)"
VKD3D_COMMIT="fb7f9ff3c1f8d972ee6f1b8c6a92caf6c8ba1e10" # tag vkd3d-2.1
MOJO_COMMIT="ad5dff84830c2863c841f4b1f4e3df78c705b383"
SDK="$(xcrun --sdk iphoneos --show-sdk-path)"
CLANG="$(xcrun --sdk iphoneos -f clang)"
IOS_CFLAGS="-arch arm64 -isysroot $SDK -miphoneos-version-min=$DEPLOY"
mkdir -p "$OUT/logs" build/third_party

if [ ! -f build/third_party/vkd3d/configure ]; then
	rm -rf build/third_party/vkd3d
	git clone --quiet --depth 1 --branch vkd3d-2.1 https://gitlab.winehq.org/wine/vkd3d.git build/third_party/vkd3d
	test "$(git -C build/third_party/vkd3d rev-parse HEAD)" = "$VKD3D_COMMIT"
	(cd build/third_party/vkd3d && ./autogen.sh) > "$OUT/logs/vkd3d-autogen.log" 2>&1
fi
if [ ! -f build/third_party/mojoshader/mojoshader.h ]; then
	rm -rf build/third_party/mojoshader
	git clone --quiet https://github.com/icculus/mojoshader.git build/third_party/mojoshader
	git -C build/third_party/mojoshader checkout --quiet --detach "$MOJO_COMMIT"
fi

# vkd3d-shader: patched copy, cross-configured for iOS, only the two static libraries built.
src="$OUT/vkd3d-src"
bld="$OUT/vkd3d"
if [ ! -f "$bld/.libs/libvkd3d-shader.a" ]; then
	rm -rf "$src" "$bld"
	mkdir -p "$src" "$bld"
	rsync -a --exclude .git build/third_party/vkd3d/ "$src/"
	for p in "$ROOT"/tools/macos/vkd3d-patches/*.patch; do
		(cd "$src" && patch -p1 -F0 --no-backup-if-mismatch -s < "$p")
	done
	(cd "$ROOT/tools/macos/vkd3d-patches" && ls *.patch) > "$src/.bf2-patches"
	cflags="-O2 -g $IOS_CFLAGS -DVKD3D_NO_TRACE_MESSAGES -DVKD3D_NO_DEBUG_MESSAGES"
	if ! (cd "$bld" && CC="$CLANG" OBJC="$CLANG" CFLAGS="$cflags" LDFLAGS="$IOS_CFLAGS" \
		SONAME_LIBVULKAN=libvulkan.dylib \
		"$ROOT/$src/configure" --build="$(sh "$ROOT/$src/bin/config.guess")" --host=aarch64-apple-darwin \
		--disable-tests --disable-demos --disable-shared \
		--without-ncurses --without-opengl --without-xcb --without-spirv-tools) > "$OUT/logs/vkd3d-configure.log" 2>&1; then
		tail -60 "$OUT/logs/vkd3d-configure.log"
		exit 1
	fi
	(cd "$bld" && make -f Makefile -f "$ROOT/tools/macos/nativefx/headers.mk" nativefx-headers) > "$OUT/logs/vkd3d-generated.log" 2>&1 \
		|| { tail -60 "$OUT/logs/vkd3d-generated.log"; exit 1; }
	(cd "$bld" && make -j4 libvkd3d-shader.la) > "$OUT/logs/vkd3d-build.log" 2>&1 \
		|| { tail -80 "$OUT/logs/vkd3d-build.log"; exit 1; }
fi
for lib in libvkd3d-shader.a libvkd3d-common.a; do
	test -f "$bld/.libs/$lib" || { echo "missing $bld/.libs/$lib"; ls "$bld/.libs"; exit 1; }
	lipo "$bld/.libs/$lib" -verify_arch arm64
done

# MojoShader: patched copy, CMake for iOS, the static library only.
if [ ! -f "$OUT/mojo/libmojoshader.a" ]; then
	rm -rf "$OUT/mojo-src" "$OUT/mojo"
	mkdir -p "$OUT/mojo-src"
	rsync -a --exclude .git build/third_party/mojoshader/ "$OUT/mojo-src/"
	python3 tools/macos/nativefx/patch-mojo.py "$OUT/mojo-src" "$OUT/mojo-patches.json"
	cmake -S "$OUT/mojo-src" -B "$OUT/mojo" -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
		-DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET="$DEPLOY" -DCMAKE_BUILD_TYPE=Release \
		-DPROFILE_METAL=ON -DPROFILE_BYTECODE=ON -DEFFECT_SUPPORT=ON \
		-DFLIP_VIEWPORT=OFF -DDEPTH_CLIPPING=OFF -DXNA4_VERTEXTEXTURE=OFF -DGIT=GIT-NOTFOUND > "$OUT/logs/mojo-configure.log" 2>&1 \
		|| { tail -40 "$OUT/logs/mojo-configure.log"; exit 1; }
	cmake --build "$OUT/mojo" --target mojoshader > "$OUT/logs/mojo-build.log" 2>&1 \
		|| { tail -60 "$OUT/logs/mojo-build.log"; exit 1; }
fi
lipo "$OUT/mojo/libmojoshader.a" -verify_arch arm64
echo "native effect libraries for iOS in $OUT"
