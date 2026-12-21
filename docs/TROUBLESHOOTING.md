# Troubleshooting

## "The software required for communicating with iPods and mobile phones was not installed correctly"

Click **No**. It appears because Apple's own service is replaced on purpose.

## "iTunes cannot read the contents of the iPhone... click Restore"

Never click **Restore**. It wipes the phone. Unplug it, unlock it, tap **Trust** and plug it in again.

## The window says usbmuxd is not installed or not running

Install the `usbmuxd` package, then press **Start usbmuxd** in the window or run
`sudo systemctl start usbmuxd`. Check that Linux sees the phone with `idevice_id -l`.

## "127.0.0.1:27015 is already in use"

Another program holds the port, often an old `socat` bridge. Find it with
`ss -ltnp | grep 27015` and stop it.

iTunes-Wine cleans up after itself: when iTunes closes, the launcher stops the whole Wine
session, including the bridge, so the port is free again. If an earlier run was killed
without a chance to clean up, the next start stops that leftover session first. Starting a
second copy of iTunes-Wine therefore stops the first one.

## The install fails and rolls back

The log is in `~/.cache/iTunes-Wine/` (`AppleMobileDeviceSupport64.log` or `iTunes64.log`).
Run `./iTunes-Wine-*.AppImage reinstall` after fixing the cause. Exit code 91 or 1627 usually
means the port above was busy.

## iTunes does not find the iPhone

1. Check that Linux itself sees it: `idevice_id -l` must print the phone's ID. If it prints
   nothing, iTunes cannot see it either.
2. Unplug the phone, plug it in again, unlock it and tap **Trust**.
3. Look at the `usbmuxd` log: `journalctl -b -u usbmuxd`. A line like `device unconfigured`
   means something else (often Wine's own USB driver) opened the phone first. The launcher
   disables that driver by default. If you set `WINEDLLOVERRIDES` yourself, keep `wineusb.sys=d` in it.
4. `usbmuxd` can be started from the window (**Start usbmuxd**) or with `sudo systemctl start usbmuxd`.

## Sync does not start

Enabling "Sync with this iPhone over Wi-Fi" in the Summary options made sync start working in
one test, although the phone's log showed the transfer went over USB. The reason is unknown.

## Known issues

* The iPhone can drop off USB every 0.5 to 5 minutes while iTunes is talking to it. The kernel
  logs only `USB disconnect`. The cause is unknown.
* iTunes 12.13 can crash when the phone disconnects (a page fault inside `iTunes.exe`).
* `usbmuxd` 1.1.1 exits after each disconnect and systemd restarts it. For a moment the socket
  is missing. The bridge retries for about five seconds.
* Both the AppImage and a normal Wine folder may map `Music` to `~/Music`. iTunes 12.13 upgrades
  the library, and an older iTunes may then refuse it. Back it up before the first run.
