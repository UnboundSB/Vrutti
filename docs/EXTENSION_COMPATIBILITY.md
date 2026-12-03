---
layout: doc
title: Extension compatibility
description: The contract of the extensions and the plan to keep it.
---

# Vrutti IDE — the compatibility of the extensions

**Status:** Architectural Decision Record (ADR) — a hard requirement
**Scope:** `vrutti_ide/` only. The parent `vrutti/` is never touched.

## The requirement

> **An extension that works in the reference editor works in Vrutti.**

This is not a goal, it is a contract. It changes the priority order completely: the extension host and the protocol of the extension host are **Tier 0 foundation**, not a nice-to-have at the end. The editor, the terminal, the settings and the page all exist to serve the extensions.

---

## How the requirement is met

The requirement is **not** met by writing a shim of the `vscode` API. A shim is a promise to keep in step with an API that changes, and it is a wall of code that answers calls it does not really understand.

Vrutti meets it the other way round:

* **The extension host is the real upstream host.** It is bundled from the upstream tree into `src/ext/exthost/extensionHostProcess.mjs` with esbuild, and it is never patched. An extension gets the whole `vscode` API, exactly as it would in the reference editor.
* **The core speaks the upstream protocol.** The `MainThread*` and `ExtHost*` shapes, with the numeric proxy identifiers of the upstream tree.
* **A feature the core does not have is answered with the benign default of its type.** The host turns an error reply into a rejected promise; most of those calls are not awaited, so the rejection becomes an unhandled rejection and the host reports the extension as broken. An extension that uses a feature Vrutti does not have must look *limited*, not *broken*.

So the surface that has to be built is **the protocol of the extension host**, not a copy of the API. The API is already there.

---

## The numbers that say how far it is

```
upstream shapes:   87
upstream methods:  516
answered:          100
missing:           416
```

Of the 100 that are answered: 24 do the work in the core, 34 carry the call to the page, and 42 answer with a fixed value.

Sixty-five shapes have no handler at all; they carry the other 404 methods and are answered by the generated fallback table. The live count is printed by `scripts/audit_exthost_handlers.py`; the names are in `src/core/ipc/TODO.md`.

The fallback table is generated from the upstream signatures by `scripts/generate_exthost_fallbacks.py`, and the numbers of the shapes by `scripts/generate_proxy_ids.py`. Neither can drift apart from the tree it was derived from.

---

## The state of the surfaces an extension touches

| Surface | What an extension expects | State |
|---|---|---|
| `vscode.workspace` | the folders, the file system, the text documents, the configuration | **the real API.** The parts the core owns are done: `workspace.fs` (stat, read, write, create, delete, rename, copy) and `workspace.openTextDocument()` (open, create, save). The delta of the documents keeps the mirror of the host in step. |
| `vscode.window` | the messages, the pickers, the terminals, the panels of the webview | **the real API.** The pickers are done: `showQuickPick()` and `showInputBox()` reach the page and the answer of the user comes back. The picker that the extension owns — `createQuickPick()` — is not. The terminals are made by the compositor and not through the host, so `createTerminal()` is answered with the default until the shape of the terminal is done. |
| `vscode.commands` | registering a command, running a command | **the real API.** The registry of the core is in `core/commands`. The answer of a command that is carried to the page does not come back yet. |
| `vscode.extensions` | the list, one extension, the path of an extension | **the real API.** The core owns the list, in `core/extensions`, and the host learns about a change through `$deltaExtensions`. |
| `vscode.languages` | the providers of the completion, of the hover, of the definition | **the real API.** The shapes of the host are not answered yet: `MainThreadLanguages` and `MainThreadLanguageFeatures`. |
| `vscode.debug` | starting a session, the factories of the adapters | **the real API.** The shape of the debug service is not answered yet. |
| `vscode.ui` | the panel of a webview, the view of a webview | **the real API.** The views are done and are proved by `WebviewServiceTest`. The panels are not: `MainThreadWebviewPanels` is open. |
| `vscode.Configuration` | reading and writing a setting | **the real API.** The settings live in the core, in `core/config`, and the writer does not block the caller. |
| `vscode.Memento` | the state of the extension | **the real API.** The storage of the core is in `core/storage`; the shape that carries it is open. |
| `vscode.SecretStorage` | the tokens of the extension | **the real API.** The folder `core/secrets` is there; the work is not done. |
| `vscode.TextDocument`, `vscode.TextEditor` | the text and the visible state of an editor | **the real API.** The text is done; the visible state — the selections, the visible ranges — is the shape `MainThreadTextEditors`, and it is open. |
| `vscode.StatusBarItem` | an item of the status bar | **the real API.** The registry of the page holds the items; the shape that carries them is open. |
| `vscode.TreeView` | a tree of its own | **the real API.** The component is there; the shape is open. |
| `vscode.ThemeColor`, `vscode.ThemeIcon` | the colours and the icons | **the real API.** The themes are native, in `core/theme`; the shape that carries them to the host is open. |

**Every row says the same thing: the API is the upstream one. What is missing is the answer of the core to the shapes that carry it.**

---

## The `contributes` of an extension

| `contributes` | State |
|---|---|
| `views`, `viewsContainers` | partly: the views reach the sidebar and the activity bar |
| `commands`, `menus`, `keybindings` | partly: the registry of the page holds them |
| `statusBar` | partly |
| `themes`, `iconThemes` | the themes are resolved natively, in `core/theme` |
| `languages`, `grammars` | open: the engine of the grammars is there, nothing calls it |
| `debuggers`, `problemMatchers` | open |
| `customEditors`, `notebookRenderer`, `walkthroughs`, `welcomePage` | open |

---

## The rules

1. **The parent `vrutti/` is never touched.** The compatibility work lives in `vrutti_ide/`.
2. **The backend comes first.** No shape is answered until the C++ that does the work exists.
3. **The degradation is graceful.** A shape that is not implemented is answered with the default of its type. Never with an error.
4. **One truth.** The protocol lives in the C++ router and in the generated tables. There is no second catalogue that could say something else.

---

## How it is verified

| Check | Command |
|---|---|
| The gap, printed | `python scripts/audit_exthost_handlers.py` |
| The table of the answers matches the signatures | `python scripts/generate_exthost_fallbacks.py --check` |
| The numbers of the shapes match the tree | `python scripts/generate_proxy_ids.py --check` |
| The host wakes an extension up | `node scripts/test_exthost_activation.js` |
| An extension asks the user a question | `node scripts/test_exthost_quick_pick.js` |
| The file system of the extensions | `build/vrutti_exthost_fs_test.exe` |
| The documents of the extensions | `build/vrutti_documents_test.exe` |
| The installation of an extension is safe | `build/vrutti_installer_test.exe` |
| An installed extension reaches the host | `build/vrutti_install_protocol_test.exe` |
| An installed extension really runs | `build/vrutti_install_e2e_test.exe` |
| The views of an extension | `build/vrutti_webview_service_test.exe` |
| The pickers of an extension | `build/vrutti_quick_input_test.exe` |
| A missing feature is never an error | `build/vrutti_protocol_fallback_test.exe` |

---

## The order of the work

The queue is in `docs/BACKEND_HARDENING.md` and in `src/core/ipc/TODO.md`. In short: the shapes an ordinary extension touches first — the editors, the languages, the language features, the terminal, the task, the pickers that the extension owns, the notifications, the debug service, the search, the panels of the webview, the output channel — and then the thirty calls whose answer does not come back.
