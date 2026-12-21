# Building

Everything is done by one script: `./build.sh`. The same script runs in the GitHub workflows.

## What you need

* `curl`, `git`, `tar`, `make`, `gcc`, `bison`, `flex`
* the MinGW cross compilers for 64 and 32 bit (`x86_64-w64-mingw32-gcc` and `i686-w64-mingw32-gcc`; Arch: `mingw-w64-gcc`, Debian: `mingw-w64`)
* `zsync` (makes the update file; Debian and Arch package name: `zsync`)

About 3 GB of free disk space is used under `build/`.

## Steps

```bash
./build.sh            # everything
./build.sh wine       # download and check the prebuilt Wine
./build.sh dlls       # build the two patched Wine modules
./build.sh bridge     # build usbmuxd-bridge.exe
./build.sh appimage   # assemble and pack the AppImage
```

Output: `iTunes-Wine-<wine version>-x86_64.AppImage` and a `.zsync` file next to it.

## Settings

All settings are at the top of `build.sh` and can be overridden from the environment, for
example `WINE_VERSION=12.0-rc2` or `BUILD=/some/big/folder`.

## Changing the Wine version

1. Set `WINE_VERSION` (it must exist as a release of the prebuilt Wine and as a Wine source tag).
2. Set `WINE_TARBALL_SHA256` to the hash of the new download. Do this on purpose: the build
   refuses a download that does not match the pinned hash.
3. Check that the patches still apply (`./build.sh dlls`).

## Updates

The AppImage carries the address of its releases (`UPDATE_INFO` in `build.sh`) and ships with
a `.zsync` file, so AppImage managers can download only what changed. Releases must upload
both files, which `.github/workflows/release.yml` does when you push a tag such as `v1.0.0`.

## Tests

* `bridge/test-bridge.py` checks the bridge against a fake usbmuxd (see the file header).
* `tools/afunix-probe.c` checks Unix sockets under Wine.
