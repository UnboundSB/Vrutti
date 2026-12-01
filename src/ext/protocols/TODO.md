# Vrutti IDE — src/ext/protocols/ TODO

**Scope:** `vrutti_ide/src/ext/protocols/` only. Parent `vrutti/` never touched.

## Purpose
The plan was to hold here the catalogue of the methods of the IPC: one file
that names every method, says which way it goes, and says what its
parameters and its answer look like.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Where the protocol actually lives
The protocol is in C++, in `src/core/ipc/`:

- `VSCodeProtocol.cpp` holds the router and the names of the 100 methods it
  answers.
- `BridgeProtocol.cpp` holds the rules of the messages that travel between
  the page and the core.
- `VsCodeProxyIds.generated.h` holds the number of every shape. It is
  generated from the TypeScript of the reference editor by
  `scripts/generate_proxy_ids.py`, so it cannot drift apart from it.
- `VsCodeProxyFallbacks.generated.h` holds the benign answer of every call
  that is not implemented. It is generated from the same signatures by
  `scripts/generate_exthost_fallbacks.py`.

## Tasks (Priority Order)

- [ ] **PRT1.** Decide whether a catalogue is wanted at all. The catalogue
      was meant to be the one place that knows every method. Today that
      place is the C++ router, and the signatures come from the upstream
      TypeScript. A second catalogue would be a second truth.
- [ ] **PRT2.** If it is wanted, write `methods.json` with the name of every
      method, the way it goes, the shape of its parameters, the shape of its
      answer and the version of the protocol.
- [ ] **PRT3.** If it is wanted, write the schema of the parameters and of
      the answers from the same file, so that the schema cannot be different
      from the catalogue.
- [ ] **PRT4.** If it is wanted, write the TypeScript types from the same
      file. `src/ext/ipc.js` has no types at all.
- [ ] **PRT5.** Say which version of the protocol is spoken. Nothing says
      it: the core and the host assume that they understand each other.
- [ ] **PRT6.** Say which way each method goes. Today the direction is
      written in the place where it is used -- the router sends to the host,
      the page listens for the events -- and it cannot be read off one list.

## Related
- `src/core/ipc/TODO.md` — the router and the backlog of the shapes
- `scripts/generate_proxy_ids.py` — makes the numbers of the shapes
- `scripts/generate_exthost_fallbacks.py` — makes the table of the answers
- `scripts/audit_exthost_handlers.py` — counts what is answered
