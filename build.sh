#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
BUILD="${BUILD:-$ROOT/build}"
WINE_VERSION="${WINE_VERSION:-12.0-rc2}"
WINE_TARBALL_URL="${WINE_TARBALL_URL:-https://github.com/Kron4ek/Wine-Builds/releases/download/$WINE_VERSION/wine-$WINE_VERSION-staging-amd64-wow64.tar.xz}"
WINE_TARBALL_SHA256="${WINE_TARBALL_SHA256:-50844ef4b170df5184c1c88f42d6946982502ddeb16be0a2972398b999b5e311}"
WINE_SOURCE_URL="${WINE_SOURCE_URL:-https://gitlab.winehq.org/wine/wine.git}"
WINE_SOURCE_TAG="${WINE_SOURCE_TAG:-wine-$WINE_VERSION}"
APPIMAGETOOL_URL="${APPIMAGETOOL_URL:-https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage}"
UPDATE_INFO="${UPDATE_INFO:-gh-releases-zsync|soumathings|itunes-wine|latest|iTunes-Wine-*-x86_64.AppImage.zsync}"
APPIMAGE="${APPIMAGE:-$ROOT/iTunes-Wine-$WINE_VERSION-x86_64.AppImage}"

WINE_DIR="$BUILD/wine"
OVERLAY="$BUILD/overlay"
BRIDGE_EXE="$BUILD/bridge/usbmuxd-bridge.exe"
APPDIR="$BUILD/AppDir"
APPIMAGETOOL="$BUILD/tools/appimagetool-x86_64.AppImage"

info() { printf '\033[1;34miTunes-Wine:\033[0m %s\n' "$*"; }
die() { printf '\033[1;31miTunes-Wine:\033[0m %s\n' "$*" >&2; exit 1; }
need() { command -v "$1" >/dev/null || die "Missing dependency: $1. Install it with your package manager and run this script again."; }

fetch_wine() {
    need curl
    need sha256sum
    need tar
    local tarball="$BUILD/wine-$WINE_VERSION.tar.xz"

    if [ -x "$WINE_DIR/bin/wine" ]; then return; fi
    mkdir -p "$BUILD"
    if [ ! -s "$tarball" ]; then
        info "Downloading Wine $WINE_VERSION..."
        curl -fL --retry 3 -o "$tarball.part" "$WINE_TARBALL_URL" || die "Download of $WINE_TARBALL_URL failed"
        mv "$tarball.part" "$tarball"
    fi
    echo "$WINE_TARBALL_SHA256  $tarball" | sha256sum -c --status ||
        die "$tarball does not match the pinned hash. Delete it and run again, or update WINE_TARBALL_SHA256 on purpose."
    info "Unpacking Wine..."
    rm -rf "$WINE_DIR"
    mkdir -p "$WINE_DIR"
    tar -xf "$tarball" -C "$WINE_DIR" --strip-components=1
    rm -rf "$WINE_DIR/include"
}

build_dlls() {
    need git
    need make
    need gcc
    need bison
    need flex
    need x86_64-w64-mingw32-gcc
    need i686-w64-mingw32-gcc
    local src="$BUILD/wine-src" out="$BUILD/wine-obj"

    if [ ! -d "$src/.git" ]; then
        info "Fetching Wine source $WINE_SOURCE_TAG..."
        git clone -q --depth 1 --branch "$WINE_SOURCE_TAG" "$WINE_SOURCE_URL" "$src"
    fi
    git -C "$src" checkout -q -- .
    git -C "$src" apply "$ROOT"/patches/*.patch

    info "Building patched sechost.dll (32 and 64 bit) and services.exe..."
    rm -rf "$out" "$OVERLAY"
    mkdir -p "$out" "$OVERLAY/x86_64-windows" "$OVERLAY/i386-windows"
    (
        cd "$out"
        "$src/configure" --enable-archs=i386,x86_64 --disable-tests \
            --without-x --without-freetype --without-alsa --without-pulse --without-vulkan \
            --without-wayland --without-gstreamer --without-cups --without-sdl --without-usb \
            --without-v4l2 --without-pcap --without-opencl --without-gphoto --without-sane \
            --without-krb5 --without-ffmpeg >configure.log 2>&1 || { tail -20 configure.log; exit 1; }
        make -j"$(nproc)" dlls/sechost/x86_64-windows/sechost.dll dlls/sechost/i386-windows/sechost.dll \
            programs/services/x86_64-windows/services.exe >make.log 2>&1 || { tail -20 make.log; exit 1; }
    ) || die "Building the patched Wine modules failed"
    cp "$out/dlls/sechost/x86_64-windows/sechost.dll" "$out/programs/services/x86_64-windows/services.exe" "$OVERLAY/x86_64-windows/"
    cp "$out/dlls/sechost/i386-windows/sechost.dll" "$OVERLAY/i386-windows/"
}

build_bridge() {
    need x86_64-w64-mingw32-gcc

    mkdir -p "$(dirname "$BRIDGE_EXE")"
    x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -Wno-unused-parameter -s \
        -o "$BRIDGE_EXE" "$ROOT/bridge/usbmuxd-bridge.c" -lws2_32
    info "Built $BRIDGE_EXE"
}

build_appimage() {
    need curl
    [ -x "$WINE_DIR/bin/wine" ] || fetch_wine
    [ -f "$OVERLAY/x86_64-windows/sechost.dll" ] && [ -f "$OVERLAY/i386-windows/sechost.dll" ] || build_dlls
    [ -f "$BRIDGE_EXE" ] || build_bridge

    info "Assembling AppDir..."
    rm -rf "$APPDIR"
    mkdir -p "$APPDIR/usr/lib/iTunes-Wine"
    cp -a "$WINE_DIR" "$APPDIR/usr/lib/wine-itunes"
    cp "$OVERLAY"/x86_64-windows/* "$APPDIR/usr/lib/wine-itunes/lib/wine/x86_64-windows/"
    cp "$OVERLAY"/i386-windows/* "$APPDIR/usr/lib/wine-itunes/lib/wine/i386-windows/"
    cp "$BRIDGE_EXE" "$APPDIR/usr/lib/iTunes-Wine/"
    install -m 755 "$ROOT/bin/itunes-wine-gui" "$APPDIR/usr/lib/iTunes-Wine/itunes-wine-gui"
    install -m 755 "$ROOT/appimage/AppRun" "$APPDIR/AppRun"
    cp "$ROOT/appimage/itunes-wine.desktop" "$ROOT/appimage/itunes-wine.svg" "$APPDIR/"
    ln -sf itunes-wine.svg "$APPDIR/.DirIcon"

    if [ ! -x "$APPIMAGETOOL" ]; then
        info "Downloading appimagetool..."
        mkdir -p "$(dirname "$APPIMAGETOOL")"
        curl -fL --retry 3 -o "$APPIMAGETOOL.part" "$APPIMAGETOOL_URL" || die "appimagetool download failed"
        mv "$APPIMAGETOOL.part" "$APPIMAGETOOL"
        chmod +x "$APPIMAGETOOL"
    fi

    info "Packaging $APPIMAGE..."
    rm -f "$APPIMAGE" "$APPIMAGE.zsync"
    (
        cd "$(dirname "$APPIMAGE")"
        ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGETOOL" --no-appstream \
            -u "$UPDATE_INFO" "$APPDIR" "$(basename "$APPIMAGE")"
    )
    [ -f "$APPIMAGE.zsync" ] || info "No .zsync file was made (install zsync to enable delta updates)"
    info "Done: $APPIMAGE"
}

case "${1:-all}" in
    wine) fetch_wine ;;
    dlls) build_dlls ;;
    bridge) build_bridge ;;
    appimage) build_appimage ;;
    all) fetch_wine; build_dlls; build_bridge; build_appimage ;;
    *) die "Usage: $0 [wine|dlls|bridge|appimage|all]" ;;
esac
