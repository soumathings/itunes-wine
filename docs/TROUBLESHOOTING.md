# Troubleshooting

## "The software required for communicating with iPods and mobile phones was not installed correctly"

Click **No**. It appears because Apple's own service is replaced on purpose.

## "iTunes cannot read the contents of the iPhone... click Restore"

Never click **Restore**. It wipes the phone. Unplug it, unlock it, tap **Trust** and plug it in again.

## The window says usbmuxd is not installed or not running

Install the `usbmuxd` package, then press **Start usbmuxd** in the window or run
`sudo systemctl start usbmuxd`. Check that Linux sees the phone with `idevice_id -l`.

## "127.0.0.1:27015 is already in use"

Another program holds the port, often an old `socat` bridge or a second iTunes-Wine.
Find it with `ss -ltnp | grep 27015` and stop it.

## The install fails and rolls back

The log is in `~/.cache/iTunes-Wine/` (`AppleMobileDeviceSupport64.log` or `iTunes64.log`).
Run `./iTunes-Wine-*.AppImage reinstall` after fixing the cause. Exit code 91 or 1627 usually
means the port above was busy.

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
