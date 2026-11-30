# Vrutti IDE — src/core/concurrency/ TODO

**Scope:** `vrutti_ide/src/core/concurrency/` only. Parent `vrutti/` never touched.

## Purpose
The helpers that keep the waiting off the thread of the window: a pool of
workers, a delay, a throttle, and a token that says "stop".

## Files
| File | What it does | State |
|------|--------------|-------|
| `ThreadPool.h/.cpp` | A queue of tasks and the workers that run them | Real |
| `Async.h` | `Delayer` and `Throttler` | Real |
| `CancellationToken.h` | The token and its source | **Does not compile** |

## Tasks (Priority Order)

- [ ] **CON1.** Fix `CancellationToken.h`. It cannot be compiled at all:
      - it calls `m_emitter.event()`, and `events::Emitter` has no such
        method -- the emitter *is* the event, it is called with
        `operator()`;
      - it holds `events::Event<void> m_event`, and `Event<void>` is
        abstract: its `operator()` is pure, so it cannot be made;
      - it fires `m_emitter` while the listeners subscribe to `m_event`, so
        the two would never meet even if the file did compile.

      The header is included by `fs/Stream.h`, which is therefore included by
      nothing. Nothing in the core has ever been compiled against it.

      The shape to give it is the one of the upstream workbench: the token
      holds the emitter, the emitter is the event, and cancelling fires it.
- [ ] **CON2.** Use the token. A file watcher, a search and the installation
      of an extension are all long jobs that the user can walk away from.
      Today none of them can be given up.
- [ ] **CON3.** Use the thread pool. It is written, it joins its workers when
      it is destroyed, and nothing in the core ever creates one. The work that
      would use it is the search, the install of an extension and the walk of
      a folder.
- [ ] **CON4.** Give the pool its priorities. A task that the user is waiting
      for -- the opening of a file -- must not wait behind the indexing of a
      folder. The queue is a single `std::queue` with no order.
- [ ] **CON5.** Write `parallel_for` and `parallel_map` for the search and the
      walk of a folder.
- [ ] **CON6.** Say which thread is which. Nothing in the core can tell the
      thread of the window from the thread of a worker, and the parts that
      talk to the page have to know.

## Related
- `src/core/events/TODO.md` — the emitter that the token has to be built on
- `src/core/fs/TODO.md` — the watcher that has to be given up
- `src/core/terminal/TODO.md` — the threads of the shell
