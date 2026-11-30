# Vrutti IDE — ripgrep/ TODO

**Scope:** `vrutti_ide/ripgrep/` only. Parent `vrutti/` never touched.

## Purpose
The program of the search, as it was fetched: the archive of ripgrep and the
folder that was unpacked from it.

## Files
| File or folder | What it does | State |
|----------------|--------------|-------|
| `ripgrep-14.1.0-x86_64-pc-windows-msvc/` | The unpacked archive | Third party |
| `../ripgrep.zip` | The archive itself | Third party |

## What works
- The program of the search that the editor actually uses is the copy in
  `bin/rg.exe`; the search plugin looks for it there.

## Tasks (Priority Order)

- [ ] **RG1.** Write down the version: ripgrep 14.1.0, for x86-64 on
      windows.
- [ ] **RG2.** Say that the copy in `bin/` is this one. Nothing checks it.
- [ ] **RG3.** Put the licence next to the program. ripgrep is under a
      BSD-style licence and the text of it is in the archive; it has to be
      in the tree where the program is.
- [ ] **RG4.** Say how the program is made newer. Today the archive is
      fetched by hand and the version is written in the name of the folder.
- [ ] **RG5.** Carry the program of the other systems. There is a program
      for windows and nothing else.
- [ ] **RG6.** Do not keep the archive and the unpacked copy both. The
      archive is 2 MB and the unpacked copy is the same program twice.

## Related
- `bin/TODO.md` — the copy that is really used
- `src/plugins/search/TODO.md` — the search that runs it
