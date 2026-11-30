# Vrutti IDE — src/plugins/search/ TODO

**Scope:** `vrutti_ide/src/plugins/search/` only. Parent `vrutti/` never touched.

## Purpose
The search of the editor: the words in the files, the names of the files,
and the change of all of them at once.

## Files
| File | What it does | State |
|------|--------------|-------|
| `SearchPlugin.h` | The interface of the plugin, the options and the answers | Real |
| `SearchPlugin.cpp` | The search itself, with ripgrep | Real |

## What works
- `executeCommand("search")` reads the options -- the words, the folder,
  whether the case matters, whether the word is whole, whether it is a
  regular expression -- and answers with `{"files":[],"folders":[],"words":[]}`.
- The words are searched with `rg --json`, and the pattern is written to a
  file of its own that is made for it, so that a pattern that has a quote in
  it is not a shell word.
- `rg` is started without a shell. The folder of the search is given to the
  program by the system itself.
- The answers are cut: 32 MB of output, 20 000 matches, 120 seconds. The
  replacement is written to a file of its own and then put in place, so a
  reader never sees half of a file.
- `SearchPluginTest.cpp` drives the plugin the way the window drives it.

## Tasks (Priority Order)

- [x] **SRC1.** Read the options of the search.
- [x] **SRC2.** Run `rg` without a shell.
- [x] **SRC3.** Answer in the shape the page expects.
- [ ] **SRC4.** Let the search be called off. The plugin has no token of
      cancellation, so a search that found what it was looking for in a
      large tree still runs to the end.
- [ ] **SRC5.** Give the results in pages. The cut at 20 000 matches is
      silent: the user is told that there are no more results.
- [ ] **SRC6.** Answer the call that lists the files of a folder. The
      plugin can do it, and the page does not ask for it yet.
- [ ] **SRC7.** Say what happens when `rg` is not there. The plugin has to
      tell the user that the search cannot be done, and not show an empty
      list as though the folder had nothing in it.

## Related
- `src/plugins/TODO.md` — the plugins of the core
- `src/ui/frontend/src/components/vrutti-search.ts` — the page of the search
- `src/tests/integration/SearchPluginTest.cpp` — the proof
- `ripgrep/TODO.md` — the program the search uses
