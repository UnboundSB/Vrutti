# Vrutti IDE — the tracker of the project

**Scope:** `vrutti_ide/` only. The parent `vrutti/` is the upstream tree; it is read-only reference material and is never modified.

This file says where the project stands. The plan is in `tasks.md`, the architecture is in `repor.md`, the proof is in `docs/VERIFICATION.md`, and the work that is open is in the `TODO.md` of the folder that owns it.

---

## The shape of the editor

| Part | Where | State |
|---|---|---|
| The core | `src/core/`, `src/app/` | C++20. The owner of the state. |
| The page | `src/ui/frontend/` | Lit + TypeScript + Vite. Presentation only. |
| The extension host | `src/ext/exthost/` | The real upstream host, running the real `vscode` API. |
| The window | `src/ui/compositor/` | WebView2 on windows, WebKitGTK on the systems of the family of linux. |
| The container | `Dockerfile`, `docker/` | The whole editor in one image, with a screen. |

The transport to the extension host is a private pipe per window
(`vrutti_pipe_<PID>`) that speaks the *VruttiJSONBridge* format: one JSON
object per line. It is **not** JSON-RPC 2.0.

---

## What is done

### The foundation

- [x] The paths are resolved from the place of the program, not from the working directory.
- [x] The build is one entry: CMake for the core, Vite for the page, esbuild for the extension host.
- [x] The pipe of the host carries the number of the process, so two editors never share it.
- [x] The JSON layer of the core is a real parser and a real writer. The escapes are decoded once, the keys are owned, the unknown escapes are kept, and a document that is nested too deep is refused.
- [x] The error codes live in one registry, `src/core/utils/ErrorCodes.h`, and the registry of the host is generated from it.
- [x] Every folder of the tree has a `structure.md` and a `TODO.md`, both written from the code by `scripts/generate_structure_docs.py`.

### The extension host

- [x] The host is the real upstream one, bundled into a single ES module. It is never patched.
- [x] The handshake has its four steps: the data of the start, the configuration, the workspace, the waking up.
- [x] An extension is woken up through the real protocol, and the reason of the wake-up is the one of the upstream workbench.
- [x] A feature that the core does not have is answered with the benign default of the type of the call. An error reply would make the host report the extension as broken.
- [x] Every request the core sends has a deadline.
- [x] An extension that is installed while the editor is open reaches the host through `$deltaExtensions` and is woken up through `$activate`.

### The services of the core

- [x] The file system: stat, read, write, create, delete, rename, copy, watch — with the error names of the upstream.
- [x] The documents: open, change, save. The text lives in the core and is mirrored to the host with the delta.
- [x] The terminal: a real shell, on windows and on the systems of the family of linux.
- [x] The palette of the terminal is worked out in the core, in `src/core/theme/TerminalPalette.cpp`, and given to the page as `--vrutti-terminal-*`.
- [x] The themes: the built-in ones, the ones of the extensions, the chains of `include`, the mapping to the colours of the page, the icon themes. The choice of the user survives a restart.
- [x] The words of the extensions are in the language of the user.
- [x] The installation of an extension is safe: the archive is read by a reader that trusts nothing, no file may leave the folder of the extension, the manifest is checked before anything is written, and nothing goes through a shell.
- [x] The state of the workspace: the folder that is open, its name, closing it.
- [x] The views of the extensions.
- [x] The pickers of the extensions: the quick pick and the box in which something is written. The answer of the user comes back to the extension.
- [x] The search: the files and the words of the folder, with `ripgrep`, started without a shell.

### The safety

- [x] Every program is started without a shell. The source control asks git and nothing else.
- [x] The pipe of the host belongs to the user of the session alone.
- [x] Every message of the page is checked before it is acted upon: the size, the name of the method, the method itself, the shape of the parameters.
- [x] The paths of an installation, of a theme and of an extension may not leave their own root.
- [x] The limits: the size of a frame, the size of a file, the number of the files of an archive, the depth of a tree, the number of the open calls.
- [x] The parts that hold data were walked one by one, and every hole that was found was closed with a test.

### The proof

- [x] **23 suites, 634 checks**, on windows and in the container.
- [x] The four generators are in sync: the error codes, the proxy ids, the fallbacks, the structure of the folders.
- [x] An extension is woken up in the real host: `node scripts/test_exthost_activation.js`.
- [x] An extension asks the user a question in the real host: `node scripts/test_exthost_quick_pick.js`.
- [x] The editor runs in the container and the host of the extensions shakes hands with it.

---

## What is open

The plan is in `docs/BACKEND_HARDENING.md` and in `tasks.md`. In short:

| # | What | Why |
|---|---|---|
| 1 | The shapes of the protocol that an ordinary extension touches — `MainThreadTextEditors`, `MainThreadLanguages`, `MainThreadLanguageFeatures`, `MainThreadTerminal`, `MainThreadTask`, `MainThreadQuickOpen` (the picker the extension owns), `MainThreadNotification`, `MainThreadMessageService`, `MainThreadDebugService`, `MainThreadSearch`, `MainThreadWebviewPanels`, `MainThreadConsole`. | The contract of the host: 100 of the 516 methods are answered. The backlog is printed by `scripts/audit_exthost_handlers.py`. |
| 2 | The answer of the calls that are carried to the page. | Thirty calls are answered to the host as if they had succeeded, whatever the page does with them. |
| 3 | The code of an extension in the page. | The style and the code of an extension go into the document of the page. They have to go into a frame with `sandbox`. |
| 4 | The reply of a cancelled request. | The host is told that the call succeeded when the caller does not want it any more. |
| 5 | The paths of the workspace. | The paths of an installation, of a theme and of an extension are resolved inside their own root. The paths of the workspace are not yet. |
| 6 | The plugins that are not used any more, and the buffers of a document that is closed. | The eight dead services of `src/core/plugins/` are still there, and the buffer of a document that is closed is not given back. |
| 7 | The page has no suite of its own. | The parts of the page that are seen and not measured. |
| 8 | The release `0.0.4` with the new backend. | The release that exists was made before the backend of this round. |

---

## The rules of the work

1. **The backend comes first.** A feature lands as a C++ service → a method of the protocol → a component of the page. No work on the page before the service and the method exist.
2. **One file per commit, and a push after every commit.**
3. **`structure.md` and `TODO.md` are generated.** Run `scripts/generate_structure_docs.py`; never write them by hand.
4. **Every error code** lives in `src/core/utils/ErrorCodes.h`.
5. **The tree is clean at the end of a session.**
