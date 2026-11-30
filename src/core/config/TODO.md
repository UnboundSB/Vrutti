# Vrutti IDE — src/core/config/ TODO

**Scope:** `vrutti_ide/src/core/config/` only. Parent `vrutti/` never touched.

## Purpose
The settings of the user: the file they are written in, and the way they are
saved without making the caller wait.

## Files
| File | What it does | State |
|------|--------------|-------|
| `SettingsManager.h/.cpp` | Reads, changes and writes `settings.json` | Real |
| `ThemeSettings.h/.cpp` | The names of the theme settings and their reading | Real |

## What works
- The settings are written on a thread of its own. `updateSetting` puts the
  change on a queue and returns; the writer does the work.
- The file is written in one go and then put in place, so a reader never sees
  half a file.
- The folder of the settings is found from the environment
  (`VRUTTI_SETTINGS_DIR`), from `APPDATA` on windows and from `HOME` on the
  other systems. Nothing is hardcoded.

## Tasks (Priority Order)

- [ ] **CFG1.** Give the settings a schema. A setting has a name, a type and
      a default; a value of the wrong type is refused. Today any JSON value
      is accepted and written, and a typo in the name of a setting is
      accepted too. The defaults of the editor live in the page today, in
      `src/ui/frontend/src/core/core-contributions.ts`, and the page and the
      core therefore disagree about what the default of a setting is.
- [ ] **CFG2.** Say when a setting changed. `updateSetting` puts the change
      on the queue and says nothing. The page has to be told, or the setting
      the user changed in the page is not the setting the core keeps.
- [ ] **CFG3.** Expose the settings over the IPC, as `settings/get` and
      `settings/set`. Today they are reached only through the bridge of the
      compositor (`vruttiGetSettings`, `vruttiUpdateSetting`), which the
      extension host cannot use.
- [ ] **CFG4.** Move the old settings file forward. A file that cannot be
      read is replaced by an empty one, and everything the user had is lost
      without a word. A file that was written by an older version has to be
      read and carried forward.
- [ ] **CFG5.** Give the settings their per-workspace scope. A setting that
      belongs to a folder -- the size of the font, the ruler -- has to be
      read from the folder that is open and not from the file of the user.
- [ ] **CFG6.** Make the write atomic for every file of the core, not only
      for the settings. The file service writes in place.

## Related
- `src/core/configuration/TODO.md` — the same work, seen from the schema side
- `src/core/plugins/ThemeService.cpp` — the theme setting that is read here
- `src/ui/frontend/src/components/vrutti-settings.ts` — the page of the settings
