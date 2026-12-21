# Instructions for AI coding agents

Read this before changing anything in this repository. Humans contributing by hand should read
[CONTRIBUTING.md](CONTRIBUTING.md) instead, though these rules are good for everyone.

## Project in one paragraph

iTunes-Wine packages a prebuilt Wine Staging with two patched modules and a small bridge, so
iTunes for Windows can sync an iPhone on Linux. The build is `build.sh` (bash, no comments, it
also runs in the workflows). The launcher is `appimage/AppRun`. The optional window is
`bin/itunes-wine-gui` (Python with GTK4 and libadwaita); it only runs the launcher and
read only checks and must never duplicate their logic. The bridge is `bridge/usbmuxd-bridge.c`
(C, MinGW). Docs are in `README.md` and `docs/`.

## Rules

1. **Commit identity.** Commits in this repository are made only as the repository owner
   (`soumathings`). Never change the git author or committer, never use another identity, and
   never rewrite history that has been pushed.
2. **No co-authorship trailers.** Do not add `Co-Authored-By` or any similar trailer to commits,
   pull requests or patch files. AI assistance is disclosed once, in the "AI disclosure"
   section of `README.md`.
3. **Do not push or publish** unless the maintainer asks you to in this session.
4. **No em dashes or en dashes** in any file (code, comments, docs, commit messages). Use a
   comma, a colon, parentheses or a new sentence.
5. **No hard coded personal values.** No home folders, user names, e-mail addresses, passwords,
   tokens or machine names in code or docs. Put tunable values in the "Settings" block at the
   top of a script, and derive paths from the user's environment.
6. **Write for beginners.** Plain words, short sentences, and an exact command the reader can
   copy. Error messages must say how to fix the problem. Explain jargon the first time it
   appears. Comments explain why. Exception: `build.sh` and the files in `.github/workflows/`
   have no comments at all; put their explanations in `docs/BUILDING.md`.
7. **Keep the scope honest.** The project exists for one application, so it is named where
   needed. Do not name other third party apps.
8. **Original code only.** Do not add Apple binaries or code. iTunes is downloaded from Apple
   at install time. Third party downloads in the build are pinned to a hash.
9. **Do not add detection or attestation bypasses.**
10. **Safety defaults.** The bridge listens on `127.0.0.1` only. Never ask for or store the
    user's password (the window uses `pkexec`). Deleting files must stay limited to the tool's
    own data folder and cache.

## Before you finish a change

* `bash -n build.sh appimage/AppRun` and `python3 -m py_compile bin/itunes-wine-gui` pass.
* If you touched `bridge/`, build it (`./build.sh bridge`) and run `bridge/test-bridge.py`.
* If you touched the patches or the Wine version, run `./build.sh dlls`.
* If you touched the window, run it and look at the result. Do not take screenshots of the
  whole desktop; render only the app's own window.
* Update `README.md` or `docs/` when behaviour changes. Say in your summary what you did and
  did not test.
* Search the repository for dash characters and personal values before committing.
