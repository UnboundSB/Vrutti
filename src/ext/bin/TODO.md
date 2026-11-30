# Vrutti IDE — src/ext/bin/ TODO

**Scope:** `vrutti_ide/src/ext/bin/` only. Parent `vrutti/` never touched.

## Purpose
The runtime of Node.js in which the extension host runs. It ships with the
editor, so that the extensions run the same way on every machine.

## Files
| File | What it does | State |
|------|--------------|-------|
| `node.exe` | The runtime of Node.js, v26.7.0 | Real |
| `NODE_LICENSE` | The licence of Node.js | Real |

## Tasks (Priority Order)

- [ ] **BIN1.** Write down the version that is needed. The headers of
      `src/ext/bridge/` are of v26.7.0 and the runtime is of v26.7.0, but
      nothing says so, and nothing checks it. The version has to be in one
      place that the build and the check both read.
- [x] **BIN2.** Carry the runtime in the release. `package_release.ps1` and
      `build_installer.ps1` both copy `src/ext/bin/node.exe` into the
      release.
- [ ] **BIN3.** Check the version at the start-up. The host has to refuse to
      run when the runtime is not the one it was made for, and say why.
- [ ] **BIN4.** Carry the runtime of the other systems. There is a `node.exe`
      and nothing else, so the editor runs its extensions on windows only.

## Related
- `src/ext/bridge/TODO.md` — the headers of the same version
- `src/core/ipc/ExtensionHostSpawner.cpp` — starts the runtime
- `src/ext/bootstrapper.js` — the script that runs under it
