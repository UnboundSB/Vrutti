# Vrutti IDE — docs/ TODO

**Scope:** `vrutti_ide/docs/` only. Parent `vrutti/` never touched.

## Purpose
The documents of the editor: what it is made of, what it does, and what is
still open.

## Files
| File | What it does | State |
|------|--------------|-------|
| `index.html` | The site of the editor, served by the pages of GitHub | Real |
| `assets/` | The style and the small script of the site | Real |
| `_layouts/` | The frame of the pages of the documents | Real |
| `VERIFICATION.md` | The sweep of every part of the editor, and the proof of each | Real |
| `HANDOFF.md` | What the next one has to do, and the traps to avoid | Real |
| `BACKEND_HARDENING.md` | The plan that makes the core airtight, and the table of the proofs | Real |
| `EXTENSION_COMPATIBILITY.md` | The contract of the extensions and the plan to keep it | Real |
| `component-model.md` | How the parts of the page and the plugins of the core fit together | Real |
| `DOCKER.md` | The container | Real |
| `images/` | The artwork of the readme | Real |

## What works
- `VERIFICATION.md` says, part by part, what is there and what is not, with
  the test that proves each claim.
- `HANDOFF.md` is enough to carry on without reading the code: the mission,
  the rules, the state, the queue, the commands and the traps.
- `BACKEND_HARDENING.md` has the plan of the hardening of the core and the
  table that says what each hole was and what it is now.

## Tasks (Priority Order)

- [ ] **DOC1.** Put the documents of the root into one place. The root
      holds `architecture.md`, `SYSTEM_ARCHITECTURE.md`, `problem.md`,
      `task.md`, `tasks.md`, `summary.md` and `repor.md`. Seven files, each
      of which describes the editor, each of which says something different.
- [ ] **DOC2.** Write `api-contract.md`: the catalogue of the methods of the
      IPC, with the direction of each one and the shape of its parameters.
      The router in C++ holds the names of the 100 methods it answers and
      the list of the shapes it does not is in `src/core/ipc/TODO.md`.
- [ ] **DOC3.** Write `release-process.md`: what has to be done to cut a
      release, and where the version lives. The version is in four places
      today and they do not agree.
- [ ] **DOC4.** Keep the documents in step with the code. The numbers in
      `VERIFICATION.md` -- the suites, the checks, the handlers -- are
      written by hand and go stale.
- [ ] **DOC5.** Write down what the numbers mean, so that the next person
      can measure them again. `VERIFICATION.md` says 634 checks on windows
      and 636 on linux over 23 suites; it does not say how they were counted.
- [ ] **DOC6.** Say which of the documents is the truth about the
      architecture. `architecture.md` at the root and `component-model.md`
      here both describe the shape of the editor.

## Related
- `docs/images/TODO.md` — the artwork
- `docs/assets/TODO.md` — the style and the script of the site
- `scripts/TODO.md` — the generators that keep the documents in step
- `src/core/ipc/TODO.md` — the protocol and the backlog of the shapes
