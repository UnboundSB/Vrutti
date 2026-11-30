# Vrutti IDE — src/ext/api/ TODO

**Scope:** `vrutti_ide/src/ext/api/` only. Parent `vrutti/` never touched.

## Purpose
The plan was to write here a shim of the `vscode` API: the `window`, the
`workspace`, the `commands`, the `languages` and the rest, each one talking
to the core over the IPC.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the plan is obsolete
The extension host that Vrutti starts is the **real** extension host of the
reference editor. It gives the extensions the **real** `vscode` object, and
the extensions are written against it.

A shim would therefore be a second implementation of an API that already
works, and it would be a promise to keep up with an API that changes with
every release of the reference editor. The shim would be wrong where the
real API is right, and the extension would work against the real host and
fail against the shim.

The whole of this plan -- the nineteen tasks API1 to API19 -- is therefore
**closed as obsolete**, not as unfinished.

## Tasks (Priority Order)

- [ ] **API1.** Delete this folder and its TODO. The work it planned is
      being done by the real extension host.
- [ ] **API2.** Move the one thing that is still wanted -- the list of what
      does not work yet -- into `docs/EXTENSION_COMPATIBILITY.md`, where the
      gap between the two editors is written down. The gap is not a list of
      shims to write; it is a list of the shapes of the protocol that the
      core does not answer yet. That list is in `src/core/ipc/TODO.md`.
- [ ] **API3.** Write the tests of compatibility that
      `docs/EXTENSION_COMPATIBILITY.md` promises (EC1 to EC10). The
      extensions of `src/ext/test_exts/` are the material for them.

## Related
- `docs/EXTENSION_COMPATIBILITY.md` — the mandate and the gap
- `src/ext/TODO.md` — the host and the bridge
- `src/core/ipc/TODO.md` — the shapes that the core does not answer yet
- `src/ext/test_exts/TODO.md` — the extensions the tests use
