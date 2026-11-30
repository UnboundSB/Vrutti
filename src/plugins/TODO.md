# Vrutti IDE — src/plugins/ TODO

**Scope:** `vrutti_ide/src/plugins/` only. Parent `vrutti/` never touched.

## Purpose
The plugins of the core: the parts that are loaded as a library and are
given a command to do their work.

## Files
| Folder | What it does | State |
|--------|--------------|-------|
| `search/` | The search of the editor, with ripgrep | Real, tested |

## What works
- The search is a plugin, `vrutti_search.dll`, and it is loaded by the
  window. The window binds `vruttiSearchAsync` to it, and the answer comes
  back as `search/results` over the IPC.
- The page draws the results and lets the user open a file. The matches are
  marked in the line.
- The search runs `rg` without a shell, so a path with a space, a quote or
  a backslash in it cannot become a command of somebody else.
- The search is hardened: the pattern is written to a file of its own that
  is made for it and is removed afterwards, the output is cut at 32 MB, the
  matches are cut at 20 000, the search is given 120 seconds and the
  replacement is written to a file of its own and then put in place.

## Tasks (Priority Order)

- [ ] **PLG1.** Wire the replace of the page to the replace of the plugin.
      The plugin can replace in files; the page never sends `isReplace` or
      `replaceString`, so the block in `vrutti-search.ts` is a stub and the
      button does nothing.
- [ ] **PLG2.** Let a search be called off. A search runs to the end or to
      the 120 seconds, and the user cannot stop it. The core has a token of
      cancellation for this; see `src/core/concurrency/TODO.md`.
- [ ] **PLG3.** Give the results in pages. The matches are cut at 20 000 and
      the rest are lost without a word.
- [ ] **PLG4.** Decide what other plugins there are to be. The search is the
      only one. The core has eight services that are plugins in name only --
      they are loaded and never called; see `src/core/plugins/TODO.md`.
- [ ] **PLG5.** Write down what a plugin has to have. The interface is in
      `src/core/plugins/PluginLoader.h`, and the loader, the name of the
      plugin, the unloading and the errors are not written down anywhere.

## Related
- `src/plugins/search/TODO.md` — the search itself
- `src/core/plugins/TODO.md` — the loader and the services
- `src/tests/integration/SearchPluginTest.cpp` — the proof
