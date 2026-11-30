# Vrutti IDE — bin/ TODO

**Scope:** `vrutti_ide/bin/` only. Parent `vrutti/` never touched.

## Purpose
The programs that the editor runs: the one that searches.

## Files
| File | What it does | State |
|------|--------------|-------|
| `rg.exe` | The program of the search: ripgrep 14.1.0 | Real |

## What works
- The search of the core finds this program. `SearchPlugin.cpp` looks for
  `rg.exe` next to the program of the editor, and runs it without a shell.
- The program is carried in the release: `package_release.ps1` and
  `build_installer.ps1` both copy it.

## Tasks (Priority Order)

- [ ] **BIN1.** Write down the version of the program and its licence.
      ripgrep is under a BSD-style licence, and the notice is not in the
      tree next to the program. `THIRD_PARTY_NOTICES.md` at the root has a
      section for it; the file itself does not.
- [x] **BIN2.** The search plugin uses this program.
- [x] **BIN3.** The program is carried in the release.
- [ ] **BIN4.** Check the program at the start-up. If it is not there, the
      search is not possible and the user has to be told, instead of seeing
      an empty list as though the folder had nothing in it. See
      `src/plugins/search/TODO.md`, task SRC7.
- [ ] **BIN5.** Carry the program of the other systems. There is a
      `rg.exe` and nothing else, so the search only works on windows.

## Related
- `ripgrep/TODO.md` — where the program was fetched from
- `src/plugins/search/TODO.md` — the search that uses it
- `installer/TODO.md` — the release
