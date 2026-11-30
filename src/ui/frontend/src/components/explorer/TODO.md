# Vrutti IDE — src/ui/frontend/src/components/explorer/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/components/explorer/` only. Parent
`vrutti/` never touched.

## Purpose
The tree of the files: the folder that is open, and the files in it.

## Files
| File | What it does | State |
|------|--------------|-------|
| `vrutti-explorer.ts` | The tree itself | Real |
| `explorerModel.ts` | The shape of the tree in the page | Real |
| `iconMapper.ts` | The name of a file becomes a picture | Real |

## What works
- The tree is filled by the core: the page asks `vruttiReadDirectory` and
  gets the folder and the files of the folder back.
- The pictures of the files are given by the name of the file and by the
  name of the folder.
- The tree can be opened and closed.

## Tasks (Priority Order)

- [ ] **EXP1.** Keep the tree in step with the files. A file that is made,
      renamed or removed while the tree is open is not shown until the tree
      is closed and opened again.
- [ ] **EXP2.** Show the files that are not in the git ignore. The tree
      shows everything under the folder; a big project has thousands of
      files under `node_modules`.
- [ ] **EXP3.** Let the tree be sorted, and let the sorting be remembered.
- [ ] **EXP4.** Show the state of the files of git -- the colours of the
      source control in the tree.
- [ ] **EXP5.** Carry out the work of the tree without a mouse: the files
      can be chosen with the keys.

## Related
- `src/ui/frontend/src/components/vrutti-explorer-view.ts` — the panel that holds the tree
- `src/ui/frontend/src/components/vrutti-tree-view.ts` — the tree of the views
- `src/ui/compositor/TODO.md` — the bindings of the files
