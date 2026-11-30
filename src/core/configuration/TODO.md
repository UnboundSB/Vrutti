# Vrutti IDE — src/core/configuration/ TODO

**Scope:** `vrutti_ide/src/core/configuration/` only. Parent `vrutti/` never touched.

## Purpose
The schema of the settings: what a setting is called, what type it has, what
its default is, and who has to be told when it changes.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The persistence of the settings is in `src/core/config/SettingsManager.cpp`,
and it works: the file is written in the background and put in place whole.
What is missing is the part that comes before it -- the shape of a setting --
and the part that comes after it -- the telling of the change.

The defaults of the editor live in the page today, in
`src/ui/frontend/src/core/core-contributions.ts`. The page therefore knows
the shape of a setting and the core does not, and the two drift apart as soon
as a setting is added.

## Tasks (Priority Order)

- [ ] **CFG1.** Write `ConfigurationSchema`: the name of a setting, its type,
      its default and its description. The types the editor needs are the
      string, the number, the boolean and the list of choices.
- [ ] **CFG2.** Write `ConfigurationService`: read a setting with its default,
      write a setting with its type checked.
- [ ] **CFG3.** Give the service the change event. A setting that changes has
      to reach the page and the extensions that listen for it.
- [ ] **CFG4.** Tie the service to `SettingsManager`, so that the schema is
      the one that is written and read.
- [ ] **CFG5.** Expose the service over the IPC, as `configuration/get` and
      `configuration/set`.
- [ ] **CFG6.** Give the settings their per-workspace and per-language
      scopes.

The ids of these tasks are the same as the ones of
`src/core/config/TODO.md`. They are two halves of one piece of work, and
they are numbered the same on purpose.

## Related
- `src/core/config/TODO.md` — the file the settings are written in
- `src/ui/frontend/src/core/core-contributions.ts` — the defaults of the page
- `src/core/ipc/TODO.md` — `MainThreadConfiguration`
