# Vrutti IDE — installer/ TODO

**Scope:** `vrutti_ide/installer/` only. Parent `vrutti/` never touched.

## Purpose
The release: the folder that is put together, and the installer that is made
from it.

## Files
| File | What it does | State |
|------|--------------|-------|
| `VruttiSetup.iss` | The script of Inno Setup 6 | Real |
| `build_installer.ps1` | Puts the release together and calls Inno Setup | Real, at the root |
| `package_release.ps1` | Makes the portable folder and the zip | Real, at the root |
| `test_install.ps1` | Tries the installer | Real, at the root |

## What works
- The installer is made: `Vrutti_Alpha_0.0.4_SleepyRabbit_Setup.exe` is in
  the root of the tree, 32 MB.
- The release carries the program, the plugins, the page, the runtime of
  Node.js, the themes, the bundle of the host and the program of the
  search.
- The release is of version 0.0.4, and the product is of version 0.0.4.

## Tasks (Priority Order)

- [ ] **INS1.** Make the version one number. The version of the installer
      is of 0.0.4, the version of `product.json` is of 0.0.4, the version
      of `package.json` is of 0.0.1, and the name of the release says
      "SleepyRabbit", which says nothing. The version has to be in one
      place that the build and the installer both read.
- [ ] **INS2.** Make the release again. The release that is in the tree was
      made before the terminal was given the colours of the theme, and
      before the bridge of the page was fixed. The release is behind the
      code.
- [ ] **INS3.** Say what the release carries and what it does not. The
      scripts know; the document does not.
- [ ] **INS4.** Put the scripts of the release into this folder, or into
      `scripts/`. They are in the root today.
- [ ] **INS5.** Try the installer on a machine that has nothing of the
      development on it. Nothing has proved that the editor starts on a
      machine that has no compiler and no Node.js of its own.
- [ ] **INS6.** Sign the installer. The installer of a program that asks
      for a password has to say who made it.
- [ ] **INS7.** Let the installer leave the folder of the data when the
      user asks it to. The data of the user is in `.vrutti`.
- [ ] **INS8.** Make the portable folder work as a portable folder. The
      editor looks for its files next to the program, but the settings and
      the extensions still go to the folder of the user.

## Related
- `scripts/TODO.md` — the script of the release
- `bin/TODO.md` — the program of the search, which is carried
- `src/ext/bin/TODO.md` — the runtime of Node.js, which is carried
- `src/core/updates/TODO.md` — the update of the editor
