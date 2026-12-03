# Vrutti IDE — Architecture Manifest

**Scope:** This document describes the architecture of `vrutti_ide/` only. The parent `vrutti/` directory is the upstream source tree; it is read-only reference material and is never modified.

**Status:** Master architecture manifest. Every future change inside `vrutti_ide/` must obey the boundaries, the tiers and the communication protocols described here.

---

## 1. Executive summary

Vrutti IDE is a native code editor built from the ground up in `vrutti_ide/`. It has three parts and two transports:

| Part | Where | What it is |
|---|---|---|
| **The core** | `src/core/`, `src/app/` | C++20. The owner of the state: the documents, the files, the workspace, the terminal, the themes, the extensions. |
| **The page** | `src/ui/frontend/` | Lit + TypeScript + Vite. Presentation only. It owns no application state. |
| **The extension host** | `src/ext/exthost/` | Node.js. The real upstream extension host, running the real `vscode` API, so that an extension written against the reference editor runs here unchanged. |

| Transport | Between | Format |
|---|---|---|
| **The bridge of the page** | the page ↔ the core | One JSON message per call over the webview. The rules live in `src/core/ipc/BridgeProtocol.cpp`. |
| **The bridge of the host** | the core ↔ the extension host | Newline-delimited JSON over a private pipe, one per window. The format is called *VruttiJSONBridge*. |

Two things are deliberately **not** what the reference editor does:

* **The page is not Monaco.** It is CodeMirror 6, backed by the piece table of the core.
* **The extension host is not inside the renderer.** It is a separate Node.js process, started by the core, speaking the upstream protocol over a pipe.

> The wire format is **not** JSON-RPC 2.0. There is no `jsonrpc`, no `method`/`params` envelope and no `id` field. A frame is one JSON object on one line, with a `type` of its own. See `src/core/ipc/IPCClient.h`.

---

## 2. The architecture matrix

```
[ the page: Lit + Vite, in the webview of the compositor ]
            <-- the bridge of the page: JSON over the webview -->
[ the core: C++20, the owner of the state, the plugins of the core ]
            <-- the bridge of the host: newline-delimited JSON over a private pipe -->
[ the extension host: Node.js, the real upstream host, the real vscode API ]
```

### 2.1 The page (`src/ui/frontend/`)

Presentation only. It owns zero application state.

* Renders the shell: the activity bar, the sidebar, the panel, the editor, the status bar, the title bar, the menus.
* Renders the editor with CodeMirror 6 and syncs the text with the piece table of the core.
* Registers the contributions of the extensions in `Registry.ts`.
* Asks the core for everything: the settings, the themes, the files, the terminal, the pickers.

**Constraints**

* No direct file-system access. Every file operation goes through the core.
* Every message of the page is checked by the core before it is acted upon: the name of the method has to be a name, the method has to be one the core knows, and the parameters have to have the shape the core expects.
* The code of an extension never reaches the document of the page. The style is cleaned before it is drawn, and the view of an extension runs in a frame with no origin of the page and with a policy of its own. **Done.**

### 2.2 The core (`src/core/`, `src/app/`)

The owner of the state. It is composed of services; the ones that are loaded at runtime as plugins sit in `src/core/plugins/` behind the `IPlugin` interface.

| Folder | What it owns |
|---|---|
| `core/app` | The entry point: the pipe of the host, the start of the host, the window. |
| `core/commands` | The registry of the named actions: save, undo, the commands of the extensions. |
| `core/concurrency` | The thread pool and the async primitives. |
| `core/config`, `core/configuration` | The settings of the user: the model, the merge rules, the writer. |
| `core/di` | The container that builds the services and wires them together. |
| `core/editor` | The piece table, the text buffer, the store of the documents. |
| `core/events` | The bus of the events of the process. |
| `core/extensions` | What is installed: the reader of the archive, the manifest, the version range, the list. |
| `core/fs` | The files: read, write, create, delete, rename, copy, watch. |
| `core/ipc` | The transport, the router of the upstream protocol, the rules of the bridge of the page. |
| `core/memory` | The allocators and the shared buffers. |
| `core/notifications` | The progress and the messages. |
| `core/plugins` | The `IPlugin` interface, the loader, and the services that are loaded at runtime. |
| `core/secrets` | The values that may not lie in the settings of the user. |
| `core/storage` | The state of the workspace and of the editor on the disk. |
| `core/telemetry` | The optional, opt-in reporting. |
| `core/terminal` | The shell of the user: the process, its words, its colours. |
| `core/theme` | The themes, the icons, the palette of the terminal. |
| `core/updates` | The search for a newer version. |
| `core/utils` | The JSON, the paths, the base64, the archive, the runner of the programs, the registry of the error codes. |
| `core/webview`, `core/webviews` | The panel of the extensions, and the views they fill. |
| `core/workspace` | The folder that is open. |

**Constraints**

* No hardcoded path: everything is resolved from the place of the program.
* The heavy work — the processes, the terminal, the file system — is done in C++. Node.js is used only where the extension host needs it.
* A plugin is shut down and given back before another one takes its name.
* Every thread of the core respects a flag of its own, and the shutdown waits for it.

### 2.3 The extension host (`src/ext/`)

The real upstream extension host. It is built from the upstream tree into a single ES module, `src/ext/exthost/extensionHostProcess.mjs`, with esbuild, and it is not part of the repository: it is a build product that carries the code of a third party.

* It loads and wakes the extensions up, and it gives them the real `vscode` API.
* It keeps its own mirrors of the documents, of the editors and of the languages, and the core feeds them.
* It answers the calls of the protocol.

**Constraints**

* A feature that the core does not have is answered with the benign default of the type of the call. An error reply would look like a broken extension, not like a missing feature.
* Every request the core sends has a deadline.
* The host is never patched: the core speaks its protocol.

---

## 3. The communication protocols

### 3.1 The page ↔ the core — the bridge of the page

* **Transport:** the webview of the compositor. The page calls `window.sendIpcMessage(method, payload)`; the core answers through `window.vruttiIpcMessage(base64)`.
* **Shape:** the method is a name; the payload is a JSON text. A call that carries arguments sends them as a JSON list.
* **Rules:** `src/core/ipc/BridgeProtocol.cpp` is the only place that knows them. A message that is too big, that is not JSON, that has the wrong shape or that names a method the core does not know is refused.
* **Promise:** every call of the page is answered. The thirty calls of the protocol whose answer does not come back are the exception that is still open; the pickers of the extensions are the other exception, and there the answer does come back, because the user has to be asked first.

### 3.2 The core ↔ the extension host — the bridge of the host

* **Transport:** a named pipe on windows (`vrutti_pipe_<PID>`, one per window), a socket of the system on the other systems. The pipe is restricted to the user that owns the session.
* **Shape:** one JSON object per line. `{"type":"request","reqId":N,"proxyId":P,"method":"M","args":[...]}` and the answers `{"type":"reply","reqId":N,"res":...}`, `{"type":"replyErr",...}`, `{"type":"ack",...}`, `{"type":"cancel",...}`, `{"type":"terminate"}`. The host says `{"type":"ready"}` when it is ready for the data of the start.
* **The protocol itself** is the upstream one: the `MainThread*` and `ExtHost*` shapes, with the numeric proxy identifiers of `VsCodeProxyIds.generated.h`.
* **The data of the start** (`{"type":"init","data":{...}}`) must carry an object.

### 3.3 The extension ↔ the extension host

The standard API of the reference editor. Nothing of it is reimplemented in Vrutti: the host is the real one.

---

## 4. The contract of the extension host

This is the number that says how far the editor is from "an extension that works in the reference editor works in Vrutti".

```
upstream shapes:   87
upstream methods:  516
answered:          100
missing:           416
```

Of the 100 that are answered: 24 do the work in the core, 34 carry the call to the page, and 42 answer with a fixed value.

Sixty-five shapes have no handler at all; they carry the other 404 methods and are answered by the generated fallback table. The names are in `src/core/ipc/TODO.md`, and the live count is printed by `scripts/audit_exthost_handlers.py`.

The shapes of the features Vrutti does not have — chat, agents, embeddings, browsers, authentication, notebooks — stay on the fallback answer. That is a decision, not an oversight.

---

## 5. The ownership of the state

| State | Owner | Consumers |
|---|---|---|
| The text of the documents | The core (`core/editor`) | The page, the host (through the delta) |
| The folder that is open | The core (`core/workspace`) | The page, the host |
| The settings of the user | The core (`core/config`) | The page (read and write), the host (the configuration) |
| What is installed | The core (`core/extensions`) | The page (the list), the host (the delta) |
| The sessions of the terminal | The core (`core/terminal`) | The page (xterm.js) |
| The colours of the terminal | The core (`core/theme/TerminalPalette.cpp`) | The page (`--vrutti-terminal-*`) |
| The registry of the extensions | The host | The core (through the notifications) |
| The layout of the page | The page | — |

When a file changes under the editor, the piece table of the core decides and pushes the delta to the page and to the host at the same time.

---

## 6. The security boundary

| Threat | What is done | What is open |
|---|---|---|
| A command built out of a path | Every program is started without a shell. The source control asks git and nothing else; the address of an archive is an argument, never a part of a command. | — |
| A link that names a program | Only `http`, `https` and `mailto` are opened. | — |
| The code of an extension in the page | The code of an extension is refused and never reaches the page. The style is cleaned before it is drawn. The view of an extension runs in a frame with no origin of the page (`sandbox` without `allow-same-origin`) and with a policy of its own: no network, no frames, no objects. | The style of an extension still goes into the document of the page, cleaned. |
| The pipe of the host | The pipe is made with a security that only the user of the session and the system may open; the socket of the other systems belongs to the user alone. | — |
| A name of a file that walks out of its folder | Every path of an installation, of a theme and of an extension has to stay inside its own root. Every path that comes from the page is resolved inside a root that the editor owns: the folder that is open, the folder of the extensions, the file that the user has opened. | — |
| An archive that expands without end | The number of the files, the size of a file, the size of the archive and the ratio between the archive and its content all have a limit; the checksum of every file is checked. | — |
| A message of the page that lies | The size, the name of the method, the method itself and the shape of the parameters are all checked, in one place. | — |
| A frame of the host that lies | The frame has a limit; a frame that is broken is dropped and the connection continues. | — |
| A program that never ends | It is put in a group of its own, so that stopping it stops everything it started, and it is stopped after two minutes. | — |
| The settings of the user | The file is written in one go and then put in place; a broken file is never written. | — |
| The output of the terminal on windows | The child is started with its own handles and without inheriting anything, so the shell writes into the pipe of the terminal and not into the console of the editor. | — |
| A letter outside Latin-1 in the terminal | — | The page encodes the input with `btoa`, which throws above U+00FF. |

The proof of the parts that hold data is `src/tests/integration/CoreHardeningTest.cpp`.

---

## 7. The details of the tiers

### 7.1 The entry point (`src/app/main.cpp`)

Resolves the paths from the place of the program, makes the name of the pipe of the host out of the number of the process, starts the extension host, wires the protocol and opens the window.

### 7.2 The window (`src/ui/compositor/Window.cpp`)

The native window and the webview: WebView2 on windows, WebKitGTK on the systems of the family of linux. It holds the bindings of the page, it forwards the messages of the page to the core, and it forwards the events of the core to the page. The workers of the window are held by the window and are waited for before it goes away.

### 7.3 The transport (`src/core/ipc/`)

| File | What it does |
|---|---|
| `IPCClient.cpp` | The pipe and the socket: the frames, the deadlines, the answers, the table of the open calls. |
| `VSCodeProtocol.cpp` | The router of the upstream protocol: the 100 methods that are answered, and the handshake of the start. |
| `BridgeProtocol.cpp` | The rules of the messages that travel between the page and the core. |
| `QuickInputService.cpp` | The pickers of the extensions: the sessions, the wait, the answer of the user. |
| `VsCodeProxyIds.generated.h` | The number of every shape. Generated from the upstream tree. |
| `VsCodeProxyFallbacks.generated.h` | The benign answer of every call that is not implemented. Generated from the upstream signatures. |

### 7.4 The plugins of the core (`src/core/plugins/`)

The services that are loaded at runtime as libraries: `CommandHandlerService`, `DebugAdapterService`, `DiagnosticService`, `DocumentSyncService`, `ExtensionLifecycleManager`, `ExtensionManager`, `ExtensionScanner`, `FileSystemService`, `LanguageFeatureService`, `MediaController`, `TerminalService`, `ThemeService`, `VSCodeExtHostService`, `VSXRegistryService`, `WorkspaceService`.

Eight of them are dead: the real work is done in `src/core/commands/`, `src/core/extensions/`, `src/core/fs/`, `src/core/theme/` and `src/core/terminal/`. They are listed in `src/core/plugins/TODO.md`.

### 7.5 The page (`src/ui/frontend/src/`)

The components are in `src/ui/frontend/src/components/`: the sidebar, the explorer, the editor, the layout of the editor, the menubar, the panel, the terminal and the view of the terminal, the search, the problems, the output, the source control, the debug console and the debug sidebar, the diff editor, the settings, the extensions and their details, the tree view, the webview, the task manager, the context menu, the quick pick and the quick input.

There is no suite of the page. The parts of the page that are seen and not measured are listed in `docs/VERIFICATION.md`.

---

## 8. What is missing, against the reference editor

| Area | The state |
|---|---|
| **The shapes of the protocol** | 100 of the 516 methods are answered. The backlog, in the order in which it is worth doing, is in `docs/BACKEND_HARDENING.md` and in `src/core/ipc/TODO.md`. |
| **The answer of the calls that are carried to the page** | The commands, the configuration and the state of the terminal are carried to the page, and the host is told that the call succeeded whatever the page does with it. |
| **The code of an extension in the page** | It goes into the document of the page instead of a frame of its own. |
| **The service layer** | There is no secret storage that an extension can use, no notification that reaches the page, no progress, no telemetry that is turned on, no update that is applied. The folders exist; the work is not done. |
| **The editor** | There is no minimap, no breadcrumb, no find widget in the editor, no notebook editor and no merge editor. The diff editor is a component without a diff service behind it. |
| **The page** | The layout is one editor and one panel at the bottom; there are no editor groups that can be dragged apart. |
| **The remote** | There is no remote development, no tunnel, no profile, no roaming of the settings. |
| **The measurement** | The page has no suite of its own. |

---

## 9. The order of the work

The plan is in `docs/BACKEND_HARDENING.md`. In short:

| Phase | What | State |
|---|---|---|
| **P0** | The contract of the extension host: a missing feature is never an error, and the gap is known. | done, and the gap keeps shrinking |
| **P1** | Nothing may hang: the deadlines, the cancelled reply, the shutdown of the terminal, the writer of the settings. | everything but the cancelled reply |
| **P2** | Nothing may crash: the JSON layer, the frames, the handlers. | done |
| **P3** | Nothing may leak: the table of the open calls, the plugins that are not used, the buffers of a document that is closed. | the table only |
| **P4** | Nothing may be reached that should not be: the pipe, the webview, the paths of the workspace. | done — the paths of the page are resolved inside the roots that the editor owns, and the view of an extension has no origin of the page |

After that, the shapes of the protocol that an ordinary extension touches, in the order of `docs/BACKEND_HARDENING.md`.

**The rule that drives every increment:** the backend comes first. A feature lands as a C++ service → a method of the protocol → a component of the page. No work on the page before the service and the method exist.

---

## Appendix A — The messages of the bridge of the page

The list of the methods the page may send is in `src/core/ipc/BridgeProtocol.cpp`; it is the contract, and nothing else is allowed. The ones that matter most:

| Direction | Method | What it does |
|---|---|---|
| Page → core | `extensions/request_installed` | The list of the extensions that are installed. |
| Page → core | `extensions/install`, `extensions/uninstall`, `extensions/enable`, `extensions/disable` | The life of an extension. The core does the work and tells the host about it. |
| Page → core | `extensions/activateEvent` | The event that wakes an extension up. |
| Page → core | `theme/set`, `icon_theme/set` | The theme that is chosen. |
| Page → core | `command/execute` | A command of the registry. |
| Page → core | `quickinput/answer` | The answer of the user to a picker. |
| Page → core | `webviewView/resolve`, `webview/receiveMessage` | The messages of the views of the extensions. |
| Core → page | `extensions/installed` | The list of the extensions, for the sidebar. |
| Core → page | `quickinput/show`, `quickinput/items`, `quickinput/error` | The picker of the extensions. |
| Core → page | `window/showMessage` | A message of the host. **Nothing listens for it yet.** |

## Appendix B — The build

| Artifact | Where |
|---|---|
| The core and its tests | `CMakeLists.txt`, `Makefile`, `build/`, `build-linux/` |
| The page | `src/ui/frontend/` (Vite + TypeScript) |
| The extension host | `src/ext/exthost/extensionHostProcess.mjs`, built from the upstream tree with `npm run build:exthost` |
| The container | `Dockerfile`, `docker/entrypoint.sh`, `docker-compose.yml` |
| The portable archive | `package_release.ps1` |
| The installer | `build_installer.ps1`, Inno Setup 6 |

## Appendix C — The index of the folders

| Tier | Folder |
|---|---|
| The entry point | `src/app/` |
| The core | `src/core/` |
| The plugins of the core | `src/core/plugins/`, `src/plugins/` |
| The extension host | `src/ext/` |
| The page | `src/ui/frontend/` |
| The window | `src/ui/compositor/` |
| The scripts | `scripts/` |
| The container | `docker/` |
| The documents | `docs/` |

## Appendix D — The governance

1. **Nothing is hardcoded.** Every path, every theme and every workspace is found at run time.
2. **Node.js is not a backend service.** The extension host is the only exception.
3. **The memory is watched.** The plugins are loaded and given back on demand.
4. **The termination is graceful.** Every thread of the core respects a flag of its own, and the shutdown waits for it.

Any change that moves a boundary between the tiers, adds a service or changes the protocol has to change this document too. The other documents — `docs/HANDOFF.md`, `docs/BACKEND_HARDENING.md`, `docs/VERIFICATION.md`, `SYSTEM_ARCHITECTURE.md`, `problem.md`, `task.md`, `tasks.md` — are supplementary; they do not overrule it.

End of the manifest.
