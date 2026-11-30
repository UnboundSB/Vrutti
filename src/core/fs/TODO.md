# Vrutti IDE — src/core/fs/ TODO

**Scope:** `vrutti_ide/src/core/fs/` only. Parent `vrutti/` never touched.

## Purpose
The files of the user: the paths, the addresses, the names that match, and
the file operations that the extension host reaches through `workspace.fs`.

## Files
| File | What it does | State |
|------|--------------|-------|
| `FileService.h/.cpp` | The eight native file operations | Real, tested |
| `URI.h/.cpp` | The address of a file, and the way to and from a native path | Real |
| `Path.h/.cpp` | The parts of a path | Real |
| `Glob.h/.cpp` | A name that matches a pattern | Real |
| `Workspace.h/.cpp` | The tree of the files of a folder, one level at a time | Real |
| `Stream.h` | The shape of a readable stream | Written, never used |

## The file service
`FileService` is what the extension host reaches through the
`MainThreadFileSystem` shape. It answers with the error names of the upstream
file system provider -- `FileNotFound`, `FileExists`, `FileNotADirectory`,
`FileIsADirectory`, `NoPermissions`, `Unavailable` -- so an extension that
catches a specific failure still catches it in Vrutti.

A `FileType` is `Unknown` (0), `File` (1), `Directory` (2) or
`SymbolicLink` (64). A `FilePermission` is `Readonly` (1), `Locked` (2) or
`Executable` (4). The times are milliseconds since the Unix epoch.

## Tasks (Priority Order)

- [x] **FS0.** The native file operations of the `workspace.fs` surface:
      stat, read directory, read file, write file, create directory, delete,
      rename, copy. Each answer carries the upstream error name.
- [x] **FS4.** Resolve all paths dynamically from the executable directory --
      zero hardcoding.
- [ ] **FS1.** Keep the file service inside the workspace it was given. A
      path that points outside it must be refused, not followed. Today the
      service takes no root at all and reads any path it is given.
- [ ] **FS2.** Watch the files. A file that is changed outside of the editor
      has to be noticed. The upstream shape is
      `MainThreadFileSystemEventService`, and it has no handler at all.
- [ ] **FS3.** Walk a folder with the rules of the ignore file. The search
      and the walk of a folder have to leave out what `.gitignore` leaves
      out.
- [ ] **FS4.** Write the files in one go and then put them in place. The
      settings are written that way; a file of the user is written in place,
      and a reader can see half of it.
- [ ] **FS5.** Keep the files that are read often. There is no cache in the
      service at all; the only cache of the core is the table of chunks of
      the piece table.
- [ ] **FS6.** Give the stream its body. `Stream.h` describes a readable
      stream and nothing implements it.

## Related
- `src/core/ipc/VSCodeProtocol.cpp` — the router that answers the calls
- `src/core/utils/Paths.cpp` — where the paths of the program come from
- `src/tests/integration/ExthostFileSystemTest.cpp` — the end to end test
