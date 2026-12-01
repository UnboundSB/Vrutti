# Vrutti IDE — System Architecture Manifest

This document is the architectural "Bible" of Vrutti IDE. Every future change **must** obey the principles, the boundaries and the communication protocols below. A change that breaks one of them is not accepted.

The companion document is `repor.md`, which holds the manifest of the tiers. This one holds the rules.

---

## 1. The core mandates

* **Nothing is hardcoded.** No environment path, no theme, no workspace structure may be written into the code. Everything is found at run time, from the place of the program or from the configuration of the user.
* **Node.js is not a backend service.** The only exception is the extension host process, which the upstream host requires. Every heavy task — the processes, the terminal, the file system, the archive of an extension — is done natively in C++.
* **The memory is watched.** The backend is split into services; the ones that are loaded at runtime are separate libraries that are loaded when they are needed and given back when they are not.
* **The page owns no state.** The core is the single source of truth. The page asks for the state and renders it.

---

## 2. The architectural matrix

Vrutti is a decoupled architecture of three parts and two transports:

```
[ the page: Lit + Vite, in the webview of the compositor ]
            <-- the bridge of the page: JSON over the webview -->
[ the core: C++20, the owner of the state ]
            <-- the bridge of the host: newline-delimited JSON over a private pipe -->
[ the extension host: Node.js, the real upstream host, the real vscode API ]
```

### 2.1 The page (the frontend)

* Built with Lit and native web components. A strict TypeScript environment.
* It talks to the core only through the bridge of the page: `window.sendIpcMessage(method, payload)` goes up, `window.vruttiIpcMessage(base64)` comes down.
* It owns no application state. Everything it shows comes from the core.
* The editor is CodeMirror 6; the text lives in the piece table of the core.

### 2.2 The core (the backend)

The core is the true core of Vrutti. It is the translation layer that lets the upstream extension host believe it is running inside the reference editor, without the host ever being patched.

It is composed of services; the ones that are loaded at runtime are separate libraries behind the `IPlugin` interface, and they expose the standard `createPlugin`/`destroyPlugin` entry points:

| Service | What it does |
|---|---|
| `DocumentSyncService` | The text of the documents. The piece table, and the delta that is fed to the host. |
| `FileSystemService` | The native file operations of the extensions. |
| `TerminalService` | The native pseudo-terminals. The real terminal of the editor is in `core/terminal`. |
| `DebugAdapterService` | The native client of the debug adapters. **Dead:** the real work is done by the host. |
| `LanguageFeatureService`, `DiagnosticService` | The bridge of the language features. **Dead:** the shapes of the protocol are not there yet. |
| `VSCodeExtHostService` | Builds the `IExtensionHostInitData` payload that wakes the extensions up. |
| `ThemeService` | The themes, the icons, the palette of the terminal. |
| `ExtensionManager`, `ExtensionScanner`, `ExtensionLifecycleManager` | The life of an extension. The real work is in `core/extensions`. |
| `WorkspaceService` | The folder that is open. The real work is in `core/workspace`. |
| `CommandHandlerService` | The registry of the commands. The real work is in `core/commands`. |

### 2.3 The extension host

* The real upstream extension host, bundled from the upstream tree into `src/ext/exthost/extensionHostProcess.mjs`.
* Vrutti does **not** modify it. The core speaks its protocol — the `MainThread*` and `ExtHost*` shapes — over a private pipe, one per window.
* A feature the core does not have is answered with the benign default of the type of the call. An error reply would make the host report the extension as broken.

---

## 3. The single source of truth

* The **core** is the owner of the application state: the text of the documents, the topology of the workspace, the settings, the themes, the list of the extensions, the sessions of the terminal.
* The **page** is a presentation layer. It asks the core for the state and renders it.
* The **extension host** is a worker process. It asks the core for the state and works on it.
* When there is a conflict — a file that changed under the editor — the piece table or the topology of the workspace decides, and the delta goes to the page and to the host at the same time.

---

## 4. The protocol

* **The bridge of the page** — the rules live in one place, `core/ipc/BridgeProtocol.cpp`. A message that is too big, that is not JSON, that has the wrong shape or that names a method the core does not know is refused.
* **The bridge of the host** — newline-delimited JSON, one object per line, over a pipe that belongs to the user of the session alone. The format is called *VruttiJSONBridge* and is **not** JSON-RPC 2.0.
* **The number of every shape** and **the benign answer of every call that is not implemented** are generated from the upstream tree. They are never written by hand.

---

## 5. Threads, lifetime and termination

* **The plugins** are loaded with `LoadLibrary`/`dlopen` and expose `createPlugin`/`destroyPlugin`. A plugin that takes the name of another one is shut down and given back first.
* **The streams** — the output of the terminal, the messages of the debug adapters — are read by threads of their own, and every one of them respects a flag of its own.
* **The termination** is graceful: a thread that is told to stop is waited for before the thing it belongs to is given back. The workers of the window are held by the window and are waited for before it goes away.
* **Nothing waits for ever.** Every request that the core sends has a deadline, and every call of the page is answered — the answer of the calls that are carried to the page is the one that is still open.
