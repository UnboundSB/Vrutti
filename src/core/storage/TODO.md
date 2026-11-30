# Vrutti IDE — src/core/storage/ TODO

**Scope:** `vrutti_ide/src/core/storage/` only. Parent `vrutti/` never touched.

## Purpose
The keys and the values that the extensions keep: the state of an extension
that has to survive the closing of the editor, and the state that belongs to
one folder only.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The upstream shape is `MainThreadStorage`, with three methods, and it has no
handler at all.

The page keeps its own state in `localStorage` -- the theme, for one -- and
the core keeps the settings in `settings.json`. Neither of the two is the
storage of the extensions: the extensions need a place of their own, and they
need it to be per extension and per workspace.

## Tasks (Priority Order)

- [ ] **ST1.** Write the memento: `get(key)`, `update(key, value)` and
      `remove(key)`, with the values of the JSON.
- [ ] **ST2.** Give the storage its two scopes. The upstream workbench has
      the storage of the user and the storage of the folder; the extension
      sees both.
- [ ] **ST3.** Write the storage to the disk. The file belongs in the folder
      of the user, in the same place as the settings.
- [ ] **ST4.** Expose the service over the IPC and answer
      `MainThreadStorage`.
- [ ] **ST5.** Answer the calls of the extensions: `context.globalState` and
      `context.workspaceState`.
- [ ] **ST6.** Give every extension its own names. Two extensions that use
      the same name of a key must not see each other's values.
- [ ] **ST7.** Write the storage in the background and put it in place whole,
      the way the settings are written.

## Related
- `src/core/config/TODO.md` — the settings of the user
- `src/core/secrets/TODO.md` — the keys that do not belong here
- `src/core/ipc/TODO.md` — `MainThreadStorage`
