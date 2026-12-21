# Contributing to iTunes-Wine

Thank you for helping. You do not need to be an expert. If something here is unclear, that is a
bug in the docs, so please open an issue.

## Ways to help

* **Test it** on your distribution and phone model and report what worked.
* **Improve the docs.** If you got stuck, write down what would have helped you.
* **Fix a bug or add a feature.** Small, focused changes are easiest to review.

## Ideas worth trying

* Confirm a full first run install of iTunes on the current Wine build, then update the status
  in the README.
* Find out why the iPhone drops off USB (`idevicesyslog` around a disconnect is the place to start).
* Check whether iTunes still crashes on disconnect without Wine's own USB driver.
* Add a test for `ChangeServiceConfig2A` with `SERVICE_CONFIG_REQUIRED_PRIVILEGES_INFO` and
  `SERVICE_CONFIG_SERVICE_SID_INFO` in Wine's `advapi32` tests, and check what Windows returns.
  Store `RequiredPrivileges` in the service key like Windows does, instead of only logging it.
* Wireless sync: `usbmuxd` 1.1.1 is USB only.
* Package the window with a proper icon and translations.

## Getting set up

```bash
git clone https://github.com/soumathings/itunes-wine.git
cd itunes-wine
./build.sh
./iTunes-Wine-*-x86_64.AppImage gui
```

Build requirements are in [docs/BUILDING.md](docs/BUILDING.md).

## Making a change

1. Fork the repository and create a branch.
2. Make your change. Keep it simple.
3. Check it: `bash -n build.sh appimage/AppRun`, `python3 -m py_compile bin/itunes-wine-gui`,
   and build what you touched.
4. Open a pull request and describe what you changed and how you tested it.

## Style

* Plain words and short sentences, in code comments and docs. Assume the reader is new.
* No em dashes or en dashes. Use commas, colons or parentheses.
* No personal values (home folders, names, e-mail addresses) in files.
* Error messages should say how to fix the problem.
* `build.sh` and the workflows have no comments; explain them in `docs/BUILDING.md`.
* See [AGENTS.md](AGENTS.md) for the full rules.

## Using AI tools

AI assistants are fine to use. You are responsible for what you submit: read it, run it and
make sure you understand it. Say in the pull request if an assistant wrote a large part.
