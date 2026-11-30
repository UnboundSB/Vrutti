# Vrutti IDE — src/core/workspace/ TODO

**Scope:** `vrutti_ide/src/core/workspace/` only. Parent `vrutti/` never touched.

## Purpose
The folder that is open in the editor. The core keeps it, and every part of
the editor asks the core about it.

## Files
| File | What it does | State |
|------|--------------|-------|
| `WorkspaceState.h/.cpp` | The one folder that is open | Real, tested |

## What works
- The core is the truth of the folder. The page may not have heard of it yet
  when the first terminal is made, and a shell that starts in the wrong place
  is a shell that the user has to move by hand every time. The terminal, the
  search, the source control and the tasks all ask this piece of the core.
- A folder that is not there is refused. The folder that was open stays open,
  because a folder that is not there cannot be worked in.
- An empty name means that no folder is open.
- The name of the folder is given without its path, for the title of the
  window.
- The state is held under a mutex, so two threads cannot see half of a
  change.

## The proof
`src/tests/integration/WorkspaceStateTest.cpp` says that the folder is kept,
that a folder that is not there is refused, that the folder that was open
stays open, and that the name of the folder is given without its path.

## Tasks (Priority Order)

- [ ] **WS1.** Hold more than one folder. The upstream workbench has a list
      of folders, and the extension host has `MainThreadWorkspace
      .$updateWorkspaceFolders`, with its handler. The handler answers and
      the list of the core still holds one folder.
- [ ] **WS2.** Keep the list of the folders of the extension host and the
      list of the core together. The handler of `$updateWorkspaceFolders`
      has to change what the core keeps, not only answer.
- [ ] **WS3.** Tell the page when the folder changes. The page asks
      `vruttiGetInitialWorkspace` at the start and then keeps its own copy.
- [ ] **WS4.** Give the folder of the core to the search, the source control
      and the tasks. The terminal asks for it; the others have their own
      path.
- [ ] **WS5.** Remember the folders that were open. The editor opens the last
      folder again the next time, and the folder of the core is empty until
      the user picks one.

## Related
- `src/core/fs/Workspace.h` — the tree of the files of a folder
- `src/core/ipc/TODO.md` — `MainThreadWorkspace.$updateWorkspaceFolders`
- `src/ui/compositor/Window.cpp` — the bridge that sets the folder
