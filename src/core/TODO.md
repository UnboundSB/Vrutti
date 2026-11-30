# Vrutti IDE — src/core/ TODO

**Scope:** `vrutti_ide/src/core/` only. Parent `vrutti/` never touched.

## Purpose
The native core of the editor: the single source of truth for the state of the
user. It is made of small services, each in a folder of its own, that the page
and the extension host ask through the IPC.

The core is not a set of plugins any more. The plugins of `src/core/plugins/`
are the old shell of the thing: most of them are dead code that the page never
calls. The live services are the ones that own a folder of their own.

## What is really here

| Folder | What it does now | State |
|--------|------------------|-------|
| `concurrency/` | Thread pool, delayer, throttler, cancellation token | The pool is real; the token does not compile |
| `config/` | The settings of the user, written in the background | Real |
| `editor/` | Piece table and the store of the documents | Real |
| `events/` | Event and emitter templates | Written, never included by anything that compiles |
| `extensions/` | Installing, listing and removing the extensions | Real, tested |
| `fs/` | Paths, URIs, globs, and the file service of `workspace.fs` | Real, tested |
| `ipc/` | The transport and the router of the extension host | Real, tested |
| `memory/` | Arena allocator and the disposable pattern | Real, barely used |
| `plugins/` | The old plugin shell | Mostly dead code |
| `terminal/` | The process of the shell, on ConPTY and on a pty | Real, tested |
| `theme/` | The palette of the terminal, made out of the theme | Real, tested |
| `utils/` | JSON, Base64, paths, the error codes, the zip reader | Real, tested |
| `webviews/` | The views that the extensions give | Real, tested |
| `workspace/` | The folder that is open | Real, tested |
| `commands/` | — | Empty folder |
| `configuration/` | — | Empty folder |
| `di/` | — | Empty folder |
| `notifications/` | — | Empty folder |
| `secrets/` | — | Empty folder |
| `storage/` | — | Empty folder |
| `telemetry/` | — | Empty folder |
| `updates/` | — | Empty folder |
| `webview/` | — | Empty folder, the service is in `webviews/` |

An empty folder is a promise that was never kept. Each one is listed in the
TODO of its own folder, with the work that is really missing.

## The dead plugins
`src/core/plugins/` holds sixteen plugins. The page calls eight of the bridge
methods that reach them, and the page calls none of those eight. Every one of
these plugins is therefore dead: the code is loaded, initialized and answers,
and nothing ever asks it anything.

| Plugin | The bridge method | Who calls it |
|--------|-------------------|--------------|
| `MediaController` | `vruttiSetBackgroundMedia` | nobody |
| `DocumentSyncService` | `vruttiDocumentOpened` and three more | nobody |
| `CommandHandlerService` | `vruttiGetActiveCommands`, `vruttiExecuteCommand` | nobody |
| `LanguageFeatureService` | `vruttiRequestCompletions`, `vruttiRequestHover` | nobody |
| `DiagnosticService` | `vruttiGetDiagnostics` | nobody |
| `FileSystemService` | `vrutti_fs_read_dir`, `vrutti_fs_read_file` | nobody |
| `DebugAdapterService` | `vrutti_debug_start` and two more | nobody |
| `TerminalService` | `vrutti_terminal_create` and two more | nobody |

The work that these plugins were meant to do is done elsewhere: the files by
`src/core/fs/FileService.cpp`, the terminal by `src/core/terminal/`, the
documents by `src/core/editor/DocumentStore.cpp`.

The plugins that are alive are the ones the real path uses:
`ThemeService` (the themes), `ExtensionScanner` and `VSXRegistryService` (the
marketplace), `PluginLoader` (the loading itself), and the search plugin of
`src/plugins/search/`.

## Tasks (Priority Order)

- [ ] **C1.** Take the eight dead plugins and the eight bridge methods that
      reach them out of the editor. A dead plugin is a place where a bug can
      hide and never be found, and the two file systems -- the real one and
      the mocked one -- will drift apart.
- [ ] **C2.** Fill the empty folders, or delete them. A folder with a TODO and
      no code is the same as no folder at all, and it hides the work that is
      really open. The list is in the table above; each folder has the work
      written down in its own TODO.
- [ ] **C3.** Make the `events/` folder live. `Event.h` and `Observable.h` are
      written and never included by anything that compiles. The event bus is
      what the services need to talk to each other without knowing each other.
- [ ] **C4.** Fix the `CancellationToken.h`, which does not compile. See
      `src/core/concurrency/TODO.md`.
- [ ] **C5.** Finish the shapes of the extension host that an ordinary
      extension touches. Seventy of the eighty-seven shapes have no handler at
      all. The list and the order are in `src/core/ipc/TODO.md`.
- [ ] **C6.** Give the core one place that resolves the paths that come from
      outside. The paths of the installation, of a theme and of an extension
      are resolved inside their own root; the paths of the workspace are not
      yet.

## Related
- `src/core/ipc/TODO.md` — the contract with the extension host
- `src/core/plugins/TODO.md` — the plugin shell and what to do with it
- `src/core/workspace/TODO.md` — the folder that is open
- `docs/BACKEND_HARDENING.md` — the plan of the hardening
- `docs/EXTENSION_COMPATIBILITY.md` — the compatibility mandate
