# Vrutti IDE — src/ext/exthost/ TODO

**Scope:** `vrutti_ide/src/ext/exthost/` only. Parent `vrutti/` never touched.

## Purpose
The entry point of the extension host: the small program that connects the
real extension host of the reference editor to the bridge of Vrutti.

## Files
| File | What it does | State |
|------|--------------|-------|
| `extensionHostProcess.ts` | The entry point: the bridge, then the host | Real |
| `extensionHostProcess.mjs` | The bundle of it, shipped with the editor | Built |
| `extensionHostProcess.mjs.map` | The map of the bundle | Built |
| `windows_process_tree-NF7DIBEE.node` | The addon that takes a tree of processes with it | Third party |

## What works
- The entry point is bundled with esbuild, so the release does not need
  `tsx` and does not need a compiler on the machine of the user.
- The error codes of the host are the error codes of the core. The mirror is
  in `src/ext/errorCodes.js` and is written by
  `scripts/generate_error_codes.py`, so the two cannot drift apart.
- The host is started by `src/ext/bootstrapper.js`, which prefers the bundle
  over the TypeScript source.

## The reason this file exists
The bridge of the reference editor has a bug: when the frames that carry
the calls are read, two of them can be read as one, and then no extension
wakes up. The entry point of Vrutti reads the frames itself, one by one, so
the collision cannot happen.

## Tasks (Priority Order)

- [x] **EH1.** Bundle the entry point with esbuild.
- [x] **EH2.** Keep the error codes in step with `src/core/utils/ErrorCodes.h`.
- [ ] **EH3.** Give the handshake a time limit. `run()` waits for the init
      data of the bridge with nothing to bound the wait, so a host that
      never answers holds the start-up of the editor for ever. The wait has
      to end, and it has to say what went wrong.
- [ ] **EH4.** Replay a recorded stream of frames through the bridge in a
      test. `scripts/test_exthost_handshake.js` is a handshake against a live
      host; a test that feeds the bridge a known stream of bytes would
      catch the framing bug without needing a host.
- [ ] **EH5.** Write down what the entry point does, in the folder. The
      reason it exists -- the framing bug -- is in this TODO only.
- [ ] **EH6.** Check that the bundle is the same as the source. The `.mjs`
      and the `.map` are built by hand and shipped; nothing says that the
      bundle was made from the source that is in the folder.

## Related
- `src/ext/TODO.md` — the host and the bridge around it
- `src/ext/errorCodes.js` — the generated mirror of the error codes
- `src/ext/bootstrapper.js` — finds and starts this entry point
- `src/core/ipc/VSCodeProtocol.cpp` — the other side of the bridge
