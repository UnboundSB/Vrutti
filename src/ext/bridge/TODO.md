# Vrutti IDE — src/ext/bridge/ TODO

**Scope:** `vrutti_ide/src/ext/bridge/` only. Parent `vrutti/` never touched.

## Purpose
The headers of Node.js, and the old addon that let Node call into the core.

## Files
| File | What it does | State |
|------|--------------|-------|
| `headers/node-v26.7.0/` | The headers of Node.js v26.7.0 | Third party, read only |
| `headers.tar.gz` | The archive of the same headers | Third party |
| `lib/node.lib` | The import library of the same version | Third party |
| `bridge.cpp` | An N-API addon that calls the core from Node | Dead |
| `binding.gyp` | The build of the addon | Dead |
| `Makefile` | The other build of the addon | Dead |
| `build/Release/vrutti_bridge.node` | The built addon | Dead |

## What works
- The headers and the library are the ones of the runtime that ships in
  `src/ext/bin/`: `node.exe --version` says v26.7.0 and the headers say
  node-v26.7.0. The two match.

## Tasks (Priority Order)

- [ ] **BRG1.** Decide what happens to the addon. The folder was meant to
      hold nothing but the headers of a third party, and `bridge.cpp`,
      `binding.gyp` and `Makefile` are application code. The addon is loaded
      by the old shim of `src/ext/legacy/`, which nothing loads any more, so
      the three files are dead. Either delete them, or move them to the place
      where a live addon would live.
- [ ] **BRG2.** Write down the licence of V8. `THIRD_PARTY_NOTICES.md` says
      that Node.js is under the MIT licence; the engine that is inside it,
      V8, is under a BSD-style licence, and it is not named. A notice file
      has to sit next to the headers.
- [ ] **BRG3.** Say that the headers are not to be edited. The rule is
      right; it is written in a TODO that a generator may not read. It
      belongs in a `README.md` of the folder.
- [x] **BRG4.** Check that the version of the headers is the version of the
      runtime. They are both v26.7.0.

## Related
- `src/ext/bin/TODO.md` — the runtime of the same version
- `src/ext/legacy/TODO.md` — the only thing that loads the addon
- `src/core/utils/ErrorCodes.h` — the codes the core gives to the host
