# iTunes-Wine

Run iTunes for Windows on Linux and sync an iPhone over USB.

iTunes-Wine is one file (an AppImage). It contains Wine (the program that runs Windows software
on Linux), two small fixes for Wine, and a helper that connects iTunes to the USB support your
Linux PC already has. On first start it downloads iTunes from Apple and installs it for you.

Status: tested on 2026-12-21 with Wine 12.0-rc2 Staging, iTunes 12.13 and an iPhone on
iOS 27 (the latest at that date). The install works and iTunes finds the phone. Music sync was
last confirmed on 2026-09-11 with an earlier Wine build (iOS 26.6.2).

## What you get

* One AppImage, no system wide Wine install needed.
* An automatic first run install of iTunes into its own private folder.
* iPhone detection through the `usbmuxd` service that Linux already has.
* A small window to launch iTunes, start `usbmuxd` and see what is ready.
* Updates through any AppImage manager (the AppImage carries its update address).

## Before you start

You need:

* A 64 bit Linux PC.
* `usbmuxd` installed. It talks to the phone over USB and needs root, so it cannot live inside
  the AppImage. On Arch: `sudo pacman -S usbmuxd`.
* `curl` (the first run uses it to download iTunes).
* For the window: Python with GTK4 and libadwaita (on Arch: `sudo pacman -S python-gobject libadwaita`).
* An iPhone that you have already paired with this PC (tap "Trust" on the phone).

Check that Linux sees your phone before you try iTunes:

```bash
idevice_id -l
```

It should print one line with your phone's ID (the command comes from `libimobiledevice`).

## Quick start

Download the newest `iTunes-Wine-*-x86_64.AppImage` from the Releases page, then:

```bash
chmod +x iTunes-Wine-*-x86_64.AppImage
./iTunes-Wine-*-x86_64.AppImage
```

The window opens. Press **Launch iTunes**. The first start takes a few minutes while iTunes is
downloaded and installed. To start iTunes without the window, run the AppImage with the
argument `itunes`.

If you already downloaded Apple's installer, skip the download:

```bash
ITUNES_SETUP=/path/to/iTunes64Setup.exe ./iTunes-Wine-*-x86_64.AppImage itunes
```

To build it yourself instead, see [docs/BUILDING.md](docs/BUILDING.md).

## Everyday commands

| Command | What it does |
| --- | --- |
| `./iTunes-Wine-*.AppImage` | Opens the small window (starts iTunes directly if GTK4 is missing). |
| `./iTunes-Wine-*.AppImage itunes` | Starts iTunes without the window (installs it first if needed). |
| `./iTunes-Wine-*.AppImage reinstall` | Runs the installation again, then starts iTunes. Your music library is not touched. |
| `./iTunes-Wine-*.AppImage wine ARGS` | Runs the bundled Wine in the iTunes folder, for example `wine winecfg`. |

Settings (all optional environment variables):

| Variable | Meaning |
| --- | --- |
| `ITUNES_WINE_PREFIX` | Where the private Wine folder lives. Default: `~/.local/share/iTunes-Wine/prefix`. |
| `ITUNES_SETUP` | Path to an `iTunes64Setup.exe` you already have. |
| `ITUNES_SHA256` | Hash the installer must match. The install stops if it differs. |

## Good to know

* Use the 64 bit installer from Apple's download page (iTunes 12.13 or newer). The old
  "12.4.3 for older video cards" build sees the phone but cannot sync iOS 26.
* A message saying the software for communicating with iPods and phones "was not installed
  correctly" is expected. Click **No**. See [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).
* Never click **Restore** if iTunes says it cannot read the phone. That erases the phone.
* Do not run another program on port 27015 (for example an old `socat`). The install will
  refuse to start and the helper cannot listen.
* When iTunes closes, iTunes-Wine stops its whole Wine session so nothing keeps listening on
  port 27015. Starting a second copy stops the first one.

## How it works

Short version: iTunes expects a Windows service from Apple to own the phone. We replace that
service with a tiny program that passes iTunes' requests to the Linux `usbmuxd`. Read
[docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) for the full story.

## Repository layout

| Path | What it is |
| --- | --- |
| `build.sh` | Builds everything and packs the AppImage. Settings are at the top. |
| `bin/itunes-wine-gui` | The small window. It only runs the launcher and read only checks. |
| `appimage/` | The launcher (`AppRun`), desktop entry and icon (`itunes-wine.png`, made from the `.svg`). |
| `bridge/` | The usbmuxd bridge (`usbmuxd-bridge.c`) and its test (`test-bridge.py`). |
| `patches/` | Two small fixes for Wine (see below). |
| `tools/` | `afunix-probe.c`, a tiny test program for Unix sockets under Wine. |
| `docs/` | How it works, building, troubleshooting. |
| `.github/workflows/` | Build on every change, publish a release when a version tag is pushed. |

### Wine fixes

| Patch | What it does |
| --- | --- |
| `0003` | `services.exe` accepts info level 6 in `ChangeServiceConfig2W`. |
| `0004` | `ChangeServiceConfig2A` handles levels 5 and 6. |

Apple Mobile Device Support 20 needs both while it installs. Only `sechost.dll` and
`services.exe` are rebuilt; everything else in the AppImage is the unmodified Wine release.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Rules for AI assistants are in [AGENTS.md](AGENTS.md).

## Credits

* [Wine](https://www.winehq.org/) and [Wine Staging](https://gitlab.winehq.org/wine/wine-staging),
  whose `ws2_32-af_unix` patch set makes Unix sockets work inside Wine.
* [Kron4ek's Wine-Builds](https://github.com/Kron4ek/Wine-Builds), the prebuilt Wine Staging
  release used as the base of the AppImage.
* [usbmuxd](https://github.com/libimobiledevice/usbmuxd) and libimobiledevice, which talk to
  the phone on Linux.
* [appimagetool](https://github.com/AppImage/appimagetool) for packing the AppImage.

iTunes is Apple's software. This project does not include it: it is downloaded from Apple on
the first run.

## AI disclosure

This project was developed with the help of an AI coding assistant (Claude, by Anthropic). The
assistant wrote and tested much of the code and documentation under the direction of the
maintainer, who reviews and is responsible for everything published here. Commits are made
under the maintainer's name only. See [AGENTS.md](AGENTS.md) for the rules the assistant follows.

## License

MIT. See [LICENSE](LICENSE). The Wine patches are under Wine's own license (LGPL 2.1 or later).
