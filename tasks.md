# Vrutti IDE — the roadmap of the releases

**Scope:** `vrutti_ide/` only. The parent `vrutti/` is the upstream tree; it is read-only reference material and is never modified.

**Method:** the audit of every `.cpp`, `.h`, `.js` and `.ts` of `vrutti_ide/src/`, written down as a list of phases. The state of every item below was read from the code, and every claim that is marked *done* has a test behind it. The tests are listed in `docs/VERIFICATION.md`.

**Execution order:** the backend first, then the page, then the polish, then the release. A feature lands as a C++ service → a method of the protocol → a component of the page. **No work on the page starts before the service and the method exist.**

The state of the work is in `task.md`; the plan of the backend is in `docs/BACKEND_HARDENING.md`; the work that is open is in the `TODO.md` of the folder that owns it.

---

## The phase that is being worked on now — the contract of the extension host

**Goal:** an extension that works in the reference editor works in Vrutti.

The contract is the number that says how far the editor is:

```
upstream shapes:   87
upstream methods:  516
answered:          110
missing:           406
```

| # | Task | State |
|---|------|-------|
| **H1** | A feature that the core does not have is answered with the benign default of its type, never with an error. | done |
| **H2** | The gap is known: `scripts/audit_exthost_handlers.py` prints it. | done |
| **H3** | The number of every shape and the answer of every call that is not implemented are generated from the upstream tree, so they cannot drift apart. | done |
| **H4** | `MainThreadDocuments` — the text of a document lives in the core and is mirrored to the host with the delta. | done |
| **H5** | `MainThreadFileSystem` — the file system of the extensions. | done |
| **H6** | `MainThreadWebviewViews`, `MainThreadWebviews` — the views of the extensions. | done |
| **H7** | `MainThreadQuickOpen` — the quick pick and the box in which something is written. The answer of the user comes back. | done, except the picker that the extension owns (`createQuickPick()`) |
| **H8** | `MainThreadTextEditors` — the visible state of an editor: the selections, the visible ranges. | open |
| **H9** | `MainThreadLanguages` — the tokenization and the language of a document. The diagnostics are done: `MainThreadDiagnostics` (2 methods) carries the markers of a collection to the panel of the problems. | partly |
| **H10** | `MainThreadLanguageFeatures` — the completion, the hover, the signature providers. Forty-four methods are open; the providers of the hover and of the completions are answered, and the page shows the words of the one and the list of the other over the routes `languages/hover` and `languages/completion`. | partly |
| **H11** | `MainThreadTerminal` — the creation of a terminal and the shell. The shell itself is made by the compositor and not through the host. | open |
| **H12** | `MainThreadTask` — the providers of the tasks. | open |
| **H13** | `MainThreadNotification`, `MainThreadMessageService` — the progress and the messages. The one method of `MainThreadMessageService` writes `window/showMessage` to the page, and the page listens for it now; the progress and the way back of the buttons are not there. | partly |
| **H14** | `MainThreadDebugService` — the debug adapters. Twenty-one methods. | open |
| **H15** | `MainThreadSearch` — the providers of the search. The search of the editor is real (`plugins/search/`), but the host cannot use it. | open |
| **H16** | `MainThreadWebviewPanels` — the panels of the extensions, as opposed to the views. | open |
| **H17** | `MainThreadConsole` — the lines that an extension writes with the console. The channels of the output are done: `MainThreadOutputService` (5 methods) carries the words of a channel to the view of the output. | partly |

Sixty-four shapes have no handler at all; they carry the other 399 methods and are answered by the generated fallback table. The shapes of the features Vrutti does not have — chat, agents, embeddings, browsers, authentication, notebooks — stay on the fallback answer. That is a decision, not an oversight.

**How to answer one, every time:** read the shape in `../src/vr/workbench/api/common/extHost.protocol.ts`; do the work in C++; register the handler in `src/core/ipc/VSCodeProtocol.cpp` (`setAsyncHandler` when the answer comes later); write a test in `src/tests/integration/` that drives it over the real pipe; update the numbers, the `TODO.md` files and `docs/BACKEND_HARDENING.md`; commit and push.

**The trap:** a shape that has a *mirror* on the host side cannot be answered on the spot. `MainThreadDocuments` is the example: the host resolves `workspace.openTextDocument()` only when the document is in its mirror, so the delta has to reach the host *before* the call is answered. The same holds for the editors and the languages.

---

## The presentable bar — the order inside the queue

The public invitation to try Vrutti goes out when the bar below is cleared.
It adds no new work; it orders the work that exists. The rows carry the
numbers of the phases above, and the full table of the bar, with the
states, lives in the root `TODO.md`.

| Order | What | Rows |
|---|------|------|
| 1 | The messages and the progress of an extension reach the page. | PB1 |
| 2 | The output channel of an extension fills the view of the output. | PB2 |
| 3 | The thirty calls that are carried to the page bring their answer back. | PB3 |
| 4 | The line of the promise in the README made true, one version everywhere with the release made again, the root cleaned. | PB4, PB5, PB6 |
| 5 | The diagnostics of an extension fill the panel of the problems. | PB7 |
| 6 | The completion and the hover of an extension reach the editor; the mirror of the editors and of the languages is fed first. | PB8 |
| 7 | The widget of find and replace inside the editor, and the dialog of "save as". | PB9, PB10 |
| 8 | The cursors and the selections of the page and of the host agree. | PB11 |
| 9 | The page of welcome. | PB12 |
| 10 | The grammar an extension brings colours its language. | PB13 |
| 11 | The matrix of the five extensions a stranger tries first, written down honestly; the text of the release says what the first click holds. | PB14, PB15 |

Not on the bar: the client of the language server of our own (5.5) -- the
extensions of the marketplace carry their intelligence to the host, so the
bar needs no client of its own; the groups of the editor that are dragged
apart (6.2), the tabs of the terminal (8.6), the providers of the search that
the host may call (H15), the panels of the views (H16), the diff service
(8.3). They are the work after the invitation.

---

## Phase 1 — the foundation and the hygiene of the build

**Goal:** the core and the page build and link together; one entry for the build.

| # | Task | State |
|---|------|-------|
| 1.1 | Every plugin, every core library and the program are targets of the one build, with the same output folder. | done |
| 1.2 | A JSON library for the core. **Decided otherwise:** the core keeps its own parser and writer, in `core/utils/Json.cpp`, and it is fuzzed. The library of the tree is not used and is not a dependency. | decided |
| 1.3 | The writer of the settings does not block the caller and does not hold a lock while it waits. | done |
| 1.4 | The transport serializes and deserializes with a real parser, not with the text of the frame. | done |
| 1.5 | The loader of the plugins is behind a lock, and a plugin that takes the name of another one is shut down first. | done |
| 1.6 | The piece table is tested: the insert, the remove, the undo. | done |
| 1.7 | The allocators, the thread pool and the async primitives build and link. | done, except `CancellationToken.h`, which does not compile and is not used |
| 1.8 | The page builds: `npm run build` in `src/ui/frontend`. | done |

---

## Phase 2 — the hardening of the security

**Goal:** the critical holes of `problem.md` are closed.

| # | Task | State |
|---|------|-------|
| 2.1 | The installer of an extension does not go through a shell. | done |
| 2.2 | The source control and "run" start the program with an array of arguments, not with a string of a shell. | done |
| 2.3 | The parameters that go into the page are escaped, and the payload of the bridge is carried as base64. | done |
| 2.4 | The style and the code of an extension go into a frame with `sandbox`, not into the document of the page. | done -- the code of an extension is refused outright, the style is cleaned before it is drawn, and the view of an extension runs in a frame with no origin of the page |
| 2.5 | Every text that is drawn with `unsafeHTML` is cleaned first. | done |
| 2.6 | The base64 of the page is decoded with `TextDecoder` and not with the old trick of `escape`/`unescape`. | done |
| 2.7 | The pipe of the host carries the number of the process. | done |
| 2.8 | A program that is stopped takes its children with it. | done |

---

## Phase 3 — the stability and the correctness

**Goal:** no deadlock, no leak, no race, no promise that never settles.

| # | Task | State |
|---|------|-------|
| 3.1 | The terminal shuts down without a deadlock. | done |
| 3.2 | The sessions that are closed are taken out of their table. | partly: the eight dead services of `src/core/plugins/` are still there |
| 3.3 | The shutdown of the debug adapters waits with a condition variable and not with a sleep. | not done: the service is dead, the host has the client |
| 3.4 | Every call of the page is answered. | partly: the thirty calls of the protocol that are carried to the page are answered as if they had succeeded |
| 3.5 | The life of an extension is decided in one place, in the core. | done |
| 3.6 | The handlers of the components keep their `this`. | done |
| 3.7 | Every path is resolved from the place of the program. | done |

---

## Phase 4 — the services of the backend

**Goal:** the services do the real work instead of holding a shape.

| # | Task | State |
|---|------|-------|
| 4.1 | A real terminal: a console of windows behind the pipe of the core, a pseudo-terminal on the other systems. | done, in `core/terminal` |
| 4.2 | A real client of the debug adapters. | not done: the host has `dap-client.js`, the duplicate of the core is still there |
| 4.3 | The completion and the hover reach the extensions. | not done |
| 4.4 | The diagnostics carry every field of a marker. | not done |
| 4.5 | The folders of the workspace may be added and taken away. | done, in `core/workspace` |
| 4.6 | The file system returns the real content, and it watches the folders. | done, in `core/fs` |
| 4.7 | The life of an extension: install, uninstall, enable, disable, wake up. | done, in `core/extensions` |
| 4.8 | The changes of a document reach the host with the delta. | done, in `core/editor` |

---

## Phase 5 — the host of the extensions and the parity of the protocol

**Goal:** the host is stable and the router answers the shapes.

| # | Task | State |
|---|------|-------|
| 5.1 | The router of `VSCodeProtocol` answers the shapes of the protocol. | 110 of the 516 methods; the backlog is in `src/core/ipc/TODO.md` |
| 5.2 | The bridge of the host resolves every promise when the peer goes away. | done |
| 5.3 | The header of the debug adapters allows any spacing. | **open** |
| 5.4 | The duplicate of the debug adapters in the core is removed. | **open** |
| 5.5 | The client of the language server reaches the features of the language. | **open** |
| 5.6 | The engine of the grammars colours the editor. | **open**: the engine is there (`src/ext/textmate-engine.js`), the editor asks for tokens on the bus of the page, and the hop from the page to Node is the piece that is missing |
| 5.7 | The themes are resolved. | done, and natively: `core/theme` |

---

## Phase 6 — the shell of the page and the editor

**Goal:** the page is a real editor, wired to the core.

| # | Task | State |
|---|------|-------|
| 6.1 | The text of the editor and the piece table of the core are the same text. | done |
| 6.2 | The editor groups can be dragged apart. | **open**: the layout is one editor and one panel |
| 6.3 | The dialog of "save as" exists. | **open** |
| 6.4 | The search and the replace are backed by the plugin of the search. | done |
| 6.5 | The panel of the problems shows the diagnostics. | the component is there; the diagnostics of the extensions are not (shape H9) |
| 6.6 | The settings are read and written through the core. | done |
| 6.7 | The items of the status bar live. | done |
| 6.8 | The quick pick and the palette of the commands. | done |

---

## Phase 7 — the interface and the views of the extensions

**Goal:** an extension may bring its own views, its own commands and its own menus.

| # | Task | State |
|---|------|-------|
| 7.1 | The sidebar of the extensions: the list, the install from the registry, the removal, the switch on and off. | done |
| 7.2 | The contributions of an extension reach the registry of the page. | partly: the views, the activity bar and the status bar |
| 7.3 | The page of the details of an extension. | done |
| 7.4 | The source control asks git, and only git. | done |
| 7.5 | The panel of the output and the console of the debug. | done |

---

## Phase 8 — the editor of a full editor

| # | Task | State |
|---|------|-------|
| 8.1 | The minimap. | done |
| 8.2 | The breadcrumbs. | partly: the bar is there, the symbols are not |
| 8.3 | The diff editor is wired to a diff service. | **open** |
| 8.4 | The widget of find and replace inside the editor. | done: the panel of `@codemirror/search`, opened by the actions `Find` and `Replace` of the editor |
| 8.5 | The cursors and the selections. | **open** |
| 8.6 | The tabs of the terminal and several terminals. | **open** |

---

## Phase 9 — the services of the platform

| # | Task | State |
|---|------|-------|
| 9.1 | The secret storage for the tokens of the extensions. | **open**: the folder is there, the work is not |
| 9.2 | The notifications. | **open**: the folder is there, nothing of the page listens |
| 9.3 | The progress of the long tasks. | **open** |
| 9.4 | The quick input: the quick pick and the box in which something is written. | done |
| 9.5 | The crash reporter and the telemetry. | **open**: the folder is there, the work is not |
| 9.6 | The update of the editor. | **open**: the folder is there, the work is not |

---

## Phase 10 — the polish and the package

| # | Task | State |
|---|------|-------|
| 10.1 | The page of welcome. | done: the empty pane of the editor holds the logo, the button of the folder and the keys |
| 10.2 | The zen mode. | **open** |
| 10.3 | The `product.json` holds the version, the commit and the addresses. | done |
| 10.4 | The portable archive: `package_release.ps1`. | done |
| 10.5 | The installer: `build_installer.ps1`, Inno Setup 6. The release `0.0.4` was built with it. | done |
| 10.6 | The test from the end to the end: the editor starts, a folder is open, a file is edited, the terminal opens, an extension is installed and runs. | done: `ExtensionInstallE2ETest`, `scripts/test_exthost_activation.js`, `scripts/test_exthost_quick_pick.js` |

---

## After the tenth release

The order that is worth more than the rest, and why:

1. **The shapes of the protocol** (H8 to H17). They are what an extension touches first, and the number of the contract is the measure of the whole project.
2. **The code of an extension in the page** (2.4). It is the last hole of the security.
3. **The answer of the calls that are carried to the page** (3.4). The host is told that the call succeeded when the page did not do it.
4. **The paths of the workspace** (P4 of the plan of the backend). A path of the workspace may still walk out of it.
5. **The page has no suite of its own.** The parts that are seen and not measured.

And the ones that are not urgent but are owed: the duplicate of the debug adapters, `src/core/webview/WebViewPanelService.cpp`, the release `0.0.4` with the backend of this round.
