# Vrutti IDE — Root TODO

**Scope:** `vrutti_ide/` only. Parent `vrutti/` (the upstream editor source)
is never touched.

## Purpose
The root of the editor: the build, the release, the product, and the
documents.

## Files
| File or folder | What it does | State |
|----------------|--------------|-------|
| `CMakeLists.txt` | The build of the C++ | Real |
| `Makefile` | The build of the C++ for the other systems | Real |
| `product.json` | The name of the editor, the folder of its data, the mutex | Real |
| `package.json` | The scripts of the build and the checks | Real |
| `README.md` | The readme of the editor | Real |
| `LICENSE` | The licence of the editor | Real |
| `THIRD_PARTY_NOTICES.md` | The notices of the libraries of other people | Real |
| `src/` | All the source | Real |
| `scripts/` | The generators, the checks and the tests | Real |
| `docs/` | The documents | Real |
| `bin/` | The program of the search | Real |
| `logos/` | The pictures | Real |
| `installer/` | The installer | Real |
| `ripgrep/` | The program of the search, as it was fetched | Real |
| `.agents/` | The rules of the work | Real |
| `docker/` | The container | Real |

## The documents
Every first-party folder has a `structure.md` -- the files, the public
methods and the child folders -- and a `TODO.md` -- the open work. **Both
are generated** by `scripts/generate_structure_docs.py`; the `structure.md`
files are never written by hand. Run it with `--check` to see that they are
in step with the code:

```
python scripts/generate_structure_docs.py --check
```

Not documented, because they are not ours to change: the vendored headers
and libraries under `src/ext/bridge/headers` and `src/ui/vendor`, the
downloaded tool under `ripgrep/`, the marketplace extensions under
`src/ext/test_exts`, and every build output (`build*`, `dist*`,
`Vrutti_Release/`).

## The site of the editor
The site is in `docs/`: `index.html` is the home, `assets/site.css` and
`assets/site.js` are its style and its little script, and `_layouts/doc.html`
is the frame every document is put into. The pages of GitHub build it from
the `main` branch with the `docs` folder as the source, and serve it at
`https://unboundsb.github.io/Vrutti/`.

It is plain html, css and one small script. It loads nothing from outside
the repository, so it works from a disk and from the pages of GitHub alike.
Its shape is checked by one script, and it is checked before every commit
of the site:

```
node scripts/check_docs_site.js
```

## What works
- The build is one command, the tests are one command, the checks of the
  generators are four commands, and the build of the page is one command.
- The release is made by `package_release.ps1` and `build_installer.ps1`.
- The product is described by one file, `product.json`.

## Tasks (Priority Order)

- [x] **R1.** Put the documents of the architecture in one place. The root
      holds `architecture.md`, `SYSTEM_ARCHITECTURE.md`, `problem.md`,
      `task.md`, `tasks.md`, `summary.md` and `repor.md`. They now describe
      the same editor and the same numbers, and `repor.md` says that it is
      the manifest and that the others are supplementary.
      `architecture.md` is the exception: it describes the upstream tree and
      says so, and it stays as it is.
- [ ] **R1b.** Keep them in step. The documents are written by hand, so they
      drift. The numbers that drift most often are the ones of the contract
      of the extension host (87 shapes, 516 methods, 100 answered, 416
      missing) and the number of the suites of the tests (23 suites, 634
      checks on windows and 636 on linux). They are printed by
      `scripts/audit_exthost_handlers.py` and by
      `ctest`, and they are written down in `docs/HANDOFF.md`,
      `docs/BACKEND_HARDENING.md`, `docs/VERIFICATION.md`,
      `src/core/ipc/TODO.md` and `src/tests/TODO.md`.
- [ ] **R2.** Move the scripts into `scripts/`. The root holds
      `build_installer.ps1`, `package_release.ps1`, `test_install.ps1`,
      `gen_docs.ps1`, `update_structures.js` and `fetch-icons.js`; the
      folder `scripts/` exists and holds the generators.
- [ ] **R3.** Take out the files of the root that are not ours.
      `test_scanner.cpp` and `test_scanner.exe` are a program of a probe
      that was run once; `out.json` is 155 kB of the answer of a tool; the
      `Vrutti_Alpha_0.0.4_SleepyRabbit_Setup.exe` and
      `vrutti_early_release.zip` are 90 MB of build output; `base64_logo.txt`
      is the logo as text.
- [ ] **R4.** Say what `product.json` has to have. The file is read by the
      extension host and by the installer, and nothing says what it must
      contain.
- [ ] **R5.** Keep `Vrutti_Release/` out of the tree, or say what it is.
      It is a copy of the editor that is made for the installer.
- [ ] **R6.** Make the release. The installer of the tree is of version
      0.0.4 and the release of the tree is of version 0.0.4; the version of
      `product.json` is of 0.0.4 and the version of `package.json` is of
      0.0.1. The four have to be one number, and the release has to be
      made again.
- [ ] **R7.** Give the root a test that runs everything. The `test` script
      of `package.json` says "no test specified" and fails.
- [x] **R8.** Give the editor a site of its own. It is in `docs/`, the pages
      of GitHub build it from the `main` branch and serve it from the `docs`
      folder, and `node scripts/check_docs_site.js` holds its shape.

## The state of the workbench

| What the user wants | Where it is |
|---------------------|-------------|
| The problems | `vrutti-problems-view.ts` |
| The editor in two pieces | `vrutti-editor-layout.ts` |
| The search | `vrutti-search.ts` and the plugin of the core |
| The graph of git | `vrutti-git-graph.ts` |
| The differences | `vrutti-diff-editor.ts` |
| The minimap | `@replit/codemirror-minimap` |
| The language server | — the shapes of the protocol are not answered |
| The debug adapters | — the shapes of the protocol are not answered |

## The three things that cross everything
- **The shape of the protocol.** Of the 516 calls of the upstream
  protocol, 100 are answered and 416 are not. The list is in
  `src/core/ipc/TODO.md`.
- **The extensions of the user in the page.** The style and the code of an
  extension go into the document of the page. They have to go into a frame
  of their own.
- **The tests of the page.** The core has 634 checks on windows and 636 on
  linux; the page has 103 checks of its own safety
  (`scripts/test_page_safety.js`), and no runner that runs them with the
  suites of the core.

## Related
- `src/TODO.md` — the source tree
- `docs/VERIFICATION.md` — the sweep of the whole editor
- `docs/HANDOFF.md` — what the next one has to do
- `docs/BACKEND_HARDENING.md` — the plan of the hardening of the core
- `scripts/TODO.md` — the generators and the checks
