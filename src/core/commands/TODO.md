# Vrutti IDE — src/core/commands/ TODO

**Scope:** `vrutti_ide/src/core/commands/` only. Parent `vrutti/` never touched.

## Purpose
The registry of the named actions of the editor. A command is a name and a
handler: `workbench.action.save`, `workbench.action.undo`. The page, the keys
of the keyboard and the extensions all name the same action, and the registry
is what turns a name into a handler.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The registry that was meant to live here was written as a plugin instead:
`src/core/plugins/CommandHandlerService.cpp`. It registers a name, unregisters
a name and lists the names. Its `execute_command` only writes a line to the
log and answers "success", so a command that is executed does nothing.

The plugin is dead code: the bridge methods that reach it,
`vruttiGetActiveCommands` and `vruttiExecuteCommand`, are never called by the
page. The page keeps its own registry in
`src/ui/frontend/src/core/Registry.ts`, and the keys of the keyboard are
resolved there too.

## Tasks (Priority Order)

- [ ] **CMD1.** Write `CommandRegistry` with `registerCommand(id, handler)` and
      `executeCommand(id, args)`. The handler is a function of the arguments,
      not a name of a method of a plugin.
- [ ] **CMD2.** Put the registry in this folder, not in a plugin. A plugin is
      loaded from a DLL and unloaded with it; the registry has to live as long
      as the editor.
- [ ] **CMD3.** Make `executeCommand` reach the extension host. The upstream
      protocol has `MainThreadCommands.$executeCommand`, and the router
      already answers it with the default of its return type. The real answer
      has to go to `ExtHostCommands.$executeCommand` and come back.
- [ ] **CMD4.** Give the commands their `when` clause. A command is shown or
      is hidden by a condition on the state of the editor. The page has the
      shape of it in `MenuItemContribution`; the core needs the same.
- [ ] **CMD5.** Move the registry of the page into the core. The page has
      `Registry.ts`, with the commands and the keys of the keyboard. Two
      registries are two sets of answers, and they drift apart.
- [ ] **CMD6.** Write down the default set of the commands: the file (save,
      save as, open, close), the edit (undo, redo, cut, copy, paste), the
      window (new, close) and the help. The page registers six of them today
      (`vrutti.action.save`, `saveAs`, `openFile`, `closeEditor`, `newWindow`,
      `closeWindow`, `help.about`); undo, redo, cut, copy and paste are
      missing.

## Related
- `src/core/plugins/CommandHandlerService.cpp` — the plugin to be replaced
- `src/core/ipc/TODO.md` — `MainThreadCommands`
- `src/ui/frontend/src/core/Registry.ts` — the registry of the page
- `src/ui/frontend/src/core/TODO.md` — the same work, seen from the page
