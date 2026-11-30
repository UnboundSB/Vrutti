# Vrutti IDE — src/core/plugins/ TODO

**Scope:** `vrutti_ide/src/core/plugins/` only. Parent `vrutti/` never touched.

## Purpose
The plugin shell of the core: a DLL with `createPlugin` and `destroyPlugin`
in it, and a loader that loads it, initializes it and gives it back.

## Files
| File | What it does | State |
|------|--------------|-------|
| `PluginLoader.h/.cpp` | Loads a DLL, initializes it, gives it back | Real |
| `IPlugin.h` | The shape of a plugin | Real |
| `ThemeService.h/.cpp` | Reads the themes and hands them to the page | Real, tested |
| `ExtensionScanner.h/.cpp` | Reads the manifests of the extensions | Real |
| `VSXRegistryService.h/.cpp` | Searches the marketplace and keeps a cache | Real |
| `VSCodeExtHostService.h/.cpp` | Builds the data the extension host starts with | Real |
| `ExtensionManager.h/.cpp` | The list of the extensions | Real |
| `SearchPlugin` | The search of the files and of the words | Real, tested (`src/plugins/search/`) |
| `MediaController.h/.cpp` | The background media | Dead, a no-op |
| `DocumentSyncService.h/.cpp` | The documents of the page | Dead, the page never calls it |
| `CommandHandlerService.h/.cpp` | The commands | Dead, and a stub besides |
| `LanguageFeatureService.h/.cpp` | The completions and the hover | Dead, and a stub besides |
| `DiagnosticService.h/.cpp` | The problems | Dead, and a stub besides |
| `FileSystemService.h/.cpp` | The files | Dead, and a stub besides |
| `TerminalService.h/.cpp` | The shell | Dead, and a mock besides |
| `DebugAdapterService.h/.cpp` | The debug adapters | Dead, and a mock besides |
| `ExtensionLifecycleManager.h/.cpp` | Waking an extension up | Dead, and a stub besides |

## What works
- The loader holds a mutex, so two threads cannot load the same plugin at the
  same time.
- A plugin that takes the name of another one is shut down and given back
  before the new one takes its place. The old code threw the old plugin away
  without shutting it down, so it kept running and its memory was never
  given back.
- A plugin that cannot be loaded, that has no entry points, that gives
  nothing back or that refuses to start is refused, and the reason is
  reported with the error code of `utils/ErrorCodes.h`.
- The loader gives every plugin back when it is destroyed.

## The dead plugins
Eight of the sixteen plugins are reached by bridge methods that the page
never calls. They are loaded, initialized, and they answer, and nobody ever
asks them anything.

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

The work they were meant to do is done elsewhere: the files by
`src/core/fs/FileService.cpp`, the terminal by `src/core/terminal/`, the
documents by `src/core/editor/DocumentStore.cpp`.

Two of them are mocks that would be wrong even if they were called:
`TerminalService` writes a hardcoded prompt and sleeps half a second before
it does, and `DebugAdapterService` does the same.

## Tasks (Priority Order)

- [ ] **P1.** Take the eight dead plugins and the eight bridge methods that
      reach them out of the editor. The method names are in the table above.
      This is the first thing to do: until it is done, every reader of this
      folder has to work out for himself which plugin is real.
- [ ] **P2.** Move the live plugins out of the DLL shell. The themes, the
      scanner of the extensions, the marketplace and the search do not have to
      be in a DLL that is loaded and given back. A service that is part of
      the core belongs in a folder of its own, the way the file service and
      the webview service are.
- [ ] **P3.** Stop loading the same DLL over and over. The bridge of the
      compositor calls `loadPlugin` with the path of the plugin on every
      call, and the loader loads it again, shuts the old one down and takes
      its place. `getPlugin` has to be asked first.
- [ ] **P4.** Give the shell of the plugin the fields it needs. A plugin has
      a name, an `initialize`, a `shutdown` and a string of commands. It has
      no way to say which service it needs, and no way to be given one.
- [ ] **P5.** Let a plugin that is not used any more be given back while the
      editor runs. Today a plugin is given back when the editor goes away.
- [ ] **P6.** Let the `shutdown()` of every plugin join its threads and close
      its handles before the DLL is given back. The loader calls `shutdown`
      and gives the DLL back straight after, so a plugin that still has a
      thread running has its code taken away under it.
- [ ] **P7.** Remove `DebugAdapterService`. The debug adapters are driven
      from the extension host, in `src/ext/`, and the plugin is a second,
      dead, half of the same thing.

## Related
- `src/core/TODO.md` — the services that replaced the plugins
- `src/core/commands/TODO.md` — the registry that replaces the command plugin
- `src/core/terminal/TODO.md` — the process that replaces the terminal plugin
- `src/core/ipc/TODO.md` — the router that the plugins sit behind
