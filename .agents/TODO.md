# Vrutti IDE — .agents/ TODO

**Scope:** `vrutti_ide/.agents/` only. Parent `vrutti/` never touched.

## Purpose
The rules of the work, for whoever works on this tree -- a person or an
agent.

## Files
| File | What it does | State |
|------|--------------|-------|
| `AGENTS.md` | The rules | Real |

## What works
- The rules of the work with git are written down: one file at a time, one
  commit, and a push right after.

## Tasks (Priority Order)

- [ ] **AGT1.** Say that the parent `vrutti/` is never touched. The parent
      holds the source of the reference editor; it is read, and nothing is
      written in it.
- [ ] **AGT2.** Say that the work goes from the back to the front: the
      plugin of the core, then the method of the IPC, then the part of the
      page. A part of the page that talks to a method that does not exist
      yet is a promise.
- [ ] **AGT3.** Say that every new part gets a `TODO.md` of its own, and
      that the `structure.md` files are made by the generator and never
      written by hand.
- [ ] **AGT4.** Say the rules of safety: no program through a shell, no
      code of an extension in the document of the page, and every error
      code in `src/core/utils/ErrorCodes.h`.
- [ ] **AGT5.** Say what is not to be named. The name of the reference
      editor is not to be written in the messages of the commits; the
      "reference editor", the "upstream protocol" and the "extension host"
      are said instead.
- [ ] **AGT6.** Say which branch and which remote. The branch is `main` and
      it follows `origin/main`.
- [ ] **AGT7.** Say that the tree has to be left clean, and that the
      submodule of the build of linux is never to be staged.

## Related
- `TODO.md` at the root — the whole tree
- `docs/HANDOFF.md` — the state and the traps
