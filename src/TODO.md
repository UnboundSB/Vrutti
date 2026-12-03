# Vrutti IDE — src/ TODO

**Scope:** `vrutti_ide/src/` only. Parent `vrutti/` never touched.

## Purpose
All the source of the editor: the C++ core, the Node.js extension host, the
plugins, the tests and the page.

## Files
| Folder | What it does | State |
|--------|--------------|-------|
| `app/` | The door: the program that starts everything | Real |
| `core/` | The heart: the services, the protocol, the files, the documents | Real |
| `ext/` | The extension host and the bridge around it | Real |
| `plugins/` | The plugins of the core | Real |
| `tests/` | The tests of the core | Real |
| `ui/` | The window and the page | Real |

## What works
- Every part of the tree has its own `TODO.md` and its own `structure.md`,
  and both are written by `scripts/generate_structure_docs.py`.
- The build is one command: `cmake --build build` gives the program, the
  core and the plugins.
- The page is built by `npm run build` in `src/ui/frontend`.
- The tests are one command: `ctest --test-dir build --output-on-failure`
  runs twenty-three suites of 634 checks on windows, 636 in the container.

## Tasks (Priority Order)

- [x] **S1.** Every folder of the tree has its own `TODO.md`.
- [x] **S2.** The build gives the program, the core and the plugins.
- [x] **S3.** `npm run build` gives the page.
- [ ] **S4.** Take out the paths that are written down. The page still
      reads a stylesheet from the disk of the reference editor, at
      `d:/vrutti/out/vs/workbench/workbench.desktop.main.css`, and puts it
      into the page. Nothing else in the tree hardcodes a path.
- [ ] **S5.** Keep the shell out of the C++. There is no `_popen` and no
      `system()` left in the C++ of the editor; the source control was the
      last one. This task is to keep it that way.
- [ ] **S6.** Make every promise of the page have an answer. The page asks
      the core for things over the bridge and waits; the core carries
      thirty of the calls to the page and does not bring the answer back.
      See `src/core/ipc/TODO.md`, task P4.6.
- [ ] **S7.** Build the page in the build of the editor, so that a release
      cannot be made with a page of the last month.
- [ ] **S8.** Give the page a test runner of its own.

## Related
- `src/app/TODO.md` — the door
- `src/core/TODO.md` — the heart
- `src/ext/TODO.md` — the extension host
- `src/plugins/TODO.md` — the plugins
- `src/tests/TODO.md` — the tests
- `src/ui/TODO.md` — the window and the page
