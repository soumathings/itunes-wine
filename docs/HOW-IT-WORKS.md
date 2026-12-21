# How it works

## The problem

On Windows, iTunes never touches the iPhone's USB port. Apple's background service, **Apple
Mobile Device Service**, owns the phone and listens on `127.0.0.1:27015`. iTunes connects
there and speaks the *usbmux* protocol (device list, pairing records, connections to services
on the phone).

Linux already has its own implementation of that protocol, `usbmuxd`. It talks to the phone
over USB and keeps the pairing record in `/var/lib/lockdown`. It only listens on a Unix
socket, `/run/usbmuxd`, not on TCP port 27015.

## The bridge

`bridge/usbmuxd-bridge.c` is a small Windows service that runs inside Wine in place of
Apple's service. It listens on `127.0.0.1:27015` and passes every connection on to
`/run/usbmuxd`:

```
iTunes (Wine) -> TCP 127.0.0.1:27015 -> usbmuxd-bridge.exe (Wine) -> /run/usbmuxd -> usbmuxd (Linux) -> iPhone
```

iTunes thinks it is talking to Apple's service, but Linux handles the phone. No `socat` and
no extra Linux service is needed.

The bridge needs Unix sockets (`AF_UNIX`) inside Wine. Upstream Wine does not have them, but
Wine Staging does (`ws2_32-af_unix`), which is why the AppImage is built on Staging.
`tools/afunix-probe.c` shows this on its own: it connects to `usbmuxd` and asks for the
device list.

## The Wine fixes

The Apple Mobile Device Support installer runs a step called
`SetAppleMobileDeviceServicePermissions64`. It calls `ChangeServiceConfig2A` with level 6
(required privileges). Wine answers with error 87, and the installer rolls everything back.
Patches `0003` and `0004` teach `services.exe` and `sechost.dll` to accept those levels.
Only these two files are rebuilt. They are copied over the matching files of the prebuilt Wine.

## What the launcher does

First run (`appimage/AppRun`):

1. Creates a private Wine folder (a "prefix") in `~/.local/share/iTunes-Wine/prefix`.
2. Downloads iTunes from Apple, unless `ITUNES_SETUP` points to a copy.
3. Extracts the two installers inside it with Wine (`/extract`).
4. Installs Apple Mobile Device Support, then iTunes, silently.
5. Points the `Apple Mobile Device Service` entry at the bridge program instead of Apple's own.

Every run: starts iTunes. The service starts with the prefix, so the bridge is listening
before iTunes looks for devices.

## Why the install refuses to start if port 27015 is busy

The Apple installer starts its service and waits for it to listen on 27015. If another
program already holds the port, the service never reports running, the install fails with
error 1053 and rolls back. The launcher checks first and tells you.
