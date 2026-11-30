# Vrutti IDE — scripts/lib/ TODO

**Scope:** `vrutti_ide/scripts/lib/` only. Parent `vrutti/` never touched.

## Purpose
The helpers that the two tests of the extension host share: the harness, the
init data and the tracing preload.

## Files
| File | What it does | State |
|------|--------------|-------|
| `exthost_harness.js` | Starts the extension host and catches the frames it sends | Real |
| `init_data.js` | Builds the payload that the host is started with | Real |
| `trace_preload.js` | Is loaded before the host and traces what it does | Real |

## What works
- `scripts/test_exthost_activation.js` starts the real host, wakes up a
  real extension, and says whether the extension ran and whether it made an
  error. It runs against the real core, over a real pipe.
- `scripts/test_exthost_handshake.js` does the handshake of the host against
  the real core.

## Tasks (Priority Order)

- [ ] **SL1.** Share the init data with the core. The payload that starts
      the host is built here in JavaScript, and the core has its own idea
      of what the host needs to be told; the two have to agree.
- [ ] **SL2.** Let the harness say what it saw. It catches the frames and
      prints them; a test has to be able to say that a frame was there.
- [ ] **SL3.** Replay a recorded stream of frames. The harness starts a
      host; a test that feeds the bridge a known stream of bytes would
      catch the framing bug without needing a host. See
      `src/ext/exthost/TODO.md`.
- [ ] **SL4.** Say how long a test may take and stop it when it is too
      long. A test that waits for ever is a test that never finishes.

## Related
- `scripts/TODO.md` — the tests that use these helpers
- `src/ext/exthost/TODO.md` — the entry point under test
- `src/core/ipc/TODO.md` — the other side of the bridge
