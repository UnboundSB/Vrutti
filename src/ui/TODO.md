# Vrutti IDE — src/ui/ TODO

**Scope:** `vrutti_ide/src/ui/` only. Parent `vrutti/` never touched.

## Purpose
The part of the editor that the user sees: the native window that holds the
page, and the page itself.

## Files
| Folder | What it does | State |
|--------|--------------|-------|
| `compositor/` | The native window: WebView2, the bindings of the page, the window itself | Real |
| `frontend/` | The page: Lit and Vite, in TypeScript | Real |
| `vendor/` | The libraries of other people | Third party |

## What works
- The window is a real WebView2 window. It holds the page, and the page
  talks to the core through the bindings that the window gives it.
- Forty-eight bindings are given to the page: the window, the terminal, the
  files, the folders, the settings, the extensions, the search, the debug
  and the source control.
- The page is a real application: an editor with CodeMirror 6, a terminal
  with xterm.js, a search, a source control with a graph of git, the
  problems, the extensions, the settings, the quick pick, the tree of the
  files.
- The theme of the editor is put on the page as `--vrutti-*` variables, and
  the terminal takes its colours from the same set.
- The page is built into one file, so the release is one file and the page
  does not wait for the network.

## Tasks (Priority Order)

- [ ] **UI1.** Finish the join of the page and the core. The bindings are
      there and the shapes of the protocol are there, but the answers of
      thirty of the calls that the core carries to the page do not come back.
      See `src/core/ipc/TODO.md`, task P4.6.
- [ ] **UI2.** Let the page answer the messages of the core. The page
      listens for `window/showMessage` now, in `vrutti-notifications.ts`,
      and for the errors of the extensions with it; the buttons of a
      message have no way back yet, and the commands, the configuration and
      the state of the terminal are the same shape of problem.
- [ ] **UI3.** Give the page a test runner of its own. The core has 634
      checks on windows and 636 on linux; the page has 103 checks of its own
      safety, but they run in node and not with the suites of the core. See
      `src/tests/TODO.md`.
- [ ] **UI4.** Put the extensions of the user in a frame of their own. The
      page puts the style and the code of an extension into its own
      document; an extension can therefore read the page and change it. A
      frame with `sandbox` and a message channel is the safe way.
- [ ] **UI5.** Make the window answer when it is asked to go away. The
      window waits for its workers, but the pipe of the extension host is
      not given up on.
- [ ] **UI6.** Keep the state of the window -- its size, where it is, and
      whether it is big -- between two runs.

## Related
- `src/ui/compositor/TODO.md` — the window
- `src/ui/frontend/TODO.md` — the page
- `src/ui/vendor/TODO.md` — the libraries of other people
- `src/core/ipc/TODO.md` — the other side of the bridge
