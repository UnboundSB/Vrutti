# Vrutti IDE — src/ui/frontend/src/components/scm/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/components/scm/` only. Parent
`vrutti/` never touched.

## Purpose
The source control: the state of the files, the branches, the history, and
the graph of git.

## Files
| File | What it does | State |
|------|--------------|-------|
| `vrutti-scm.ts` | The view of the source control | Real |
| `vrutti-git-graph.ts` | The graph of the commits | Real |
| `scmModel.ts` | The shape of the state of git in the page | Real |

## What works
- The page asks git through the binding `vruttiGitCommand`, and the core
  runs git without a shell. The source control used to build a command for
  a shell, and a shell does not know what a backslash in front of a quote
  means: the folder came out as `\"C:\work\"` and every question of the
  source control failed with "the filename, directory name, or volume label
  syntax is incorrect". The question is split into the program and its
  arguments, and the folder of the workspace is given to the program by the
  system itself.
- The pictures that come from git are checked before they are drawn: a
  picture that holds a script or an event handler is not drawn at all.
- The graph of git is a real graph: the commits, the branches and the tags.

## Tasks (Priority Order)

- [ ] **SCM1.** Let the source control commit. The view has a button to
      commit, and it asks the page to open a box for the message; the
      commit itself is not made.
- [ ] **SCM2.** Let the source control push, pull and fetch.
- [ ] **SCM3.** Let the source control make a branch, and let it change
      from one branch to another.
- [ ] **SCM4.** Show the changes of a file, and let them be taken back.
- [ ] **SCM5.** Show the conflicts.
- [ ] **SCM6.** Show the state of the files -- the colours of the state --
      in the tree of the files.
- [ ] **SCM7.** Make the graph bigger than one commit. The graph is drawn
      from the answer of git, and the answer of git is cut at a number that
      is not written down.

## Related
- `src/ui/frontend/src/components/explorer/TODO.md` — the tree of the files
- `src/ui/compositor/TODO.md` — the binding of git
- `src/tests/integration/ProcessRunnerTest.cpp` — the proof that git is run without a shell
