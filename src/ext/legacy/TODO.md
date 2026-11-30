# Vrutti IDE — src/ext/legacy/ TODO

**Scope:** `vrutti_ide/src/ext/legacy/` only. Parent `vrutti/` never touched.

## Purpose
The way the extension host was started before the real host of the reference
editor was used, and the shim of the `vscode` API that went with it.

## Files
| File | What it does | State |
|------|--------------|-------|
| `bootstrapper.js` | The old starter of the host | Dead |
| `api.js` | The old shim of the `vscode` API | Dead |

## Why it is dead
- `bootstrapper.js` asks for `./ipc`, `./dap-client` and `./lsp-client`.
  Those three live in `src/ext/`, not next to it, so the file cannot even
  be loaded.
- `api.js` is the second implementation of the `vscode` API. The real host
  gives the extensions the real API, so a second one can only be wrong.
- The editor never asks for anything in this folder. The one exception is
  `src/ext/test_runner.js`, which still requires `./legacy/api`; that
  harness is the old one too.

## Tasks (Priority Order)

- [ ] **LEG1.** Put a note at the top of both files saying that they are
      kept only as a record and that they must not be used.
- [ ] **LEG2.** Let `src/ext/test_runner.js` go without the old shim. The
      harness is the only thing that still reaches into this folder.
- [ ] **LEG3.** Delete the folder once the decision about the shim is made.
      The plan of the shim was closed as obsolete in `src/ext/api/TODO.md`;
      the files that were written to that plan should go with it.
- [ ] **LEG4.** Say in `docs/` that the shim is gone, so that a reader who
      remembers it does not look for it.

## Related
- `src/ext/api/TODO.md` — the plan of the shim, and why it is obsolete
- `src/ext/TODO.md` — the host that replaced these two files
- `src/ext/test_runner.js` — the last thing that uses them
