# Vrutti IDE — the summary of the work

**Scope:** `vrutti_ide/` only. The parent `vrutti/` is the upstream tree; it is read-only reference material and is never modified.

This file says what the editor is and what it does now. The architecture is in `repor.md`, the plan is in `tasks.md`, the proof is in `docs/VERIFICATION.md`, and the work that is open is in the `TODO.md` of the folder that owns it.

---

## The shape of it

Three parts and two transports:

| Part | Where | What it is |
|---|---|---|
| **The core** | `src/core/`, `src/app/` | C++20. The owner of the state: the documents, the files, the workspace, the terminal, the themes, the extensions. |
| **The page** | `src/ui/frontend/` | Lit + TypeScript + Vite. It owns no state; it renders what the core gives it. The editor is CodeMirror 6. |
| **The extension host** | `src/ext/exthost/` | Node.js. The real upstream host, running the real `vscode` API, so that an extension written against the reference editor runs here unchanged. |

The page talks to the core through the bridge of the compositor, one JSON message per call. The core talks to the host through a private pipe — `vrutti_pipe_<PID>`, one per window — that speaks the *VruttiJSONBridge* format: one JSON object per line. It is **not** JSON-RPC 2.0.

---

## What was built

### The editor itself

- **The window.** A native window with a webview: WebView2 on windows, WebKitGTK on the systems of the family of linux. It comes to the front when it opens, and it is shut down without leaving a worker behind.
- **The page.** The activity bar, the sidebar, the explorer, the editor, the menubar, the panel, the terminal and the view of the terminal, the search, the problems, the output, the source control and its graph, the debug console and the debug sidebar, the diff editor, the settings, the extensions and their details, the tree view, the webview, the task manager, the context menu, the quick pick and the quick input.
- **The terminal.** A real shell. On windows it is a console of windows behind the pipe of the core: the child is started with its own handles and without inheriting anything, so the shell writes its prompt and its colours into the pipe and not into the console of the editor.
- **The colours of the terminal.** The palette is worked out in the core, in `src/core/theme/TerminalPalette.cpp`: the background, the foreground, the cursor, the selection and the sixteen colours of the terminal. The core gives them to the page as `--vrutti-terminal-*` and the page draws the terminal in them.
- **The themes.** The built-in ones, the ones of the extensions, the chains of `include`, the mapping to the colours of the page, the icon themes. The choice of the user is written in the settings and survives a restart.
- **The search.** The files and the words of the folder, with `ripgrep`, started without a shell and with a pattern of its own.
- **The source control.** It asks git, and only git, and it asks it without a shell.

### The extension host

- **The real host.** The upstream extension host is bundled into a single ES module and is never patched. The core speaks its protocol.
- **The handshake.** Four steps: the data of the start, the configuration, the workspace, the waking up.
- **The extensions.** An extension is installed by the core: the archive is read by a reader that trusts nothing, the manifest is checked before anything is written, no file may leave the folder of the extension, and nothing goes through a shell. The host learns about the new extension through `$deltaExtensions` and wakes it up through `$activate` — even when the extension was installed while the editor was open.
- **The contract.** 87 shapes, 516 methods, 100 answered. A feature that the core does not have is answered with the benign default of its type: an error reply would make the host report the extension as broken instead of limited.
- **The pickers.** An extension may ask the user a question: the quick pick and the box in which something is written. The core owns the session, the page draws the picker, and the answer of the user comes back to the extension. A picker that nobody answers is given up on.

### The safety

- Every program is started without a shell. The source control asks git and nothing else; the address of an archive is an argument, never a part of a command.
- The pipe of the host belongs to the user of the session alone.
- Every message of the page is checked before it is acted upon: the size, the name of the method, the method itself, the shape of the parameters. The rules live in one place and the router obeys them.
- The paths of an installation, of a theme and of an extension may not leave their own root.
- Every limit has a number: the size of a frame, the size of a file, the number of the files of an archive, the depth of a tree, the number of the open calls, the time of a request.
- The parts that hold data — the payloads, the paths, the version ranges, the files, the documents, the settings, the themes, the plugins — were walked one by one, and every hole that was found was closed with a test.

### The proof

- **23 suites, 634 checks on windows and 636 on linux** (a link of a folder
  may be made there, and two more checks run).
- The four generators are in sync: the error codes, the proxy ids, the fallbacks, the structure of the folders.
- An extension is woken up in the real host, and an extension asks the user a question in the real host.
- The editor runs in the container and the host of the extensions shakes hands with it.

---

## What is not done

The honest list. None of it is a failure of the build; it is where the editor is less than it wants to be.

| | |
|---|---|
| **The shapes of the protocol** | 100 of the 516 methods are answered. The other 416 are answered with the default of their type, which is the rule of the editor: a feature that is not there is never an error. The backlog is printed by `scripts/audit_exthost_handlers.py` and written down in `src/core/ipc/TODO.md`. |
| **The answer of the calls that are carried to the page** | The commands, the configuration and the state of the terminal are carried to the page, and the host is told that the call succeeded whatever the page does with it. |
| **The code of an extension in the page** | The style and the code of an extension go into the document of the page. They have to go into a frame with `sandbox`. |
| **The page has no suite of its own** | The parts of the page that are seen and not measured. |
| **The letter outside Latin-1 in the terminal** | The page encodes the input with `btoa`, which throws above U+00FF. The shell itself is fine. |
| **The paths of the workspace** | They may still walk out of the workspace. |
| **The dead services** | Eight services of `src/core/plugins/` are dead and still carry the old shape. |
| **The release** | `0.0.4` was built before the backend of this round. It has to be built again. |

The order in which they are done is in `docs/BACKEND_HARDENING.md` and in `tasks.md`.
