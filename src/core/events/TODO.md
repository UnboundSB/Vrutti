# Vrutti IDE — src/core/events/ TODO

**Scope:** `vrutti_ide/src/core/events/` only. Parent `vrutti/` never touched.

## Purpose
The way the parts of the core talk to each other without knowing each other:
one thing happens, and the things that care about it are told.

## Files
| File | What it does | State |
|------|--------------|-------|
| `Event.h` | `Event<T>`, `Emitter<T>` and the subscription that unsubscribes | Written, never used |
| `Observable.h` | `Observable`, `IObserver`, `Autorun` | Written, never used |

## The state of the folder
Both files are written and neither is included by anything that compiles. The
only two places that include `Event.h` are `concurrency/CancellationToken.h`
(which cannot compile, see its TODO) and `fs/Stream.h` (which is included by
nothing).

The emitter is real and it is good: it hands out a subscription that takes
the listener away again, it copies the list before it fires so that a
listener may change the list while it is called, and it swallows the
exception of a listener so that one bad listener cannot stop the others.

## Tasks (Priority Order)

- [ ] **EV1.** Give the emitter the shape the rest of the core expects. The
      upstream workbench has `Event<T>` with an `event` property and a
      `fire` method; here the emitter *is* the event and is called with
      `operator()`. Both shapes can live, but the token has to be written
      against one of them.
- [ ] **EV2.** Build the bus of the core. There is no `EventBus`: the
      emitter is a template and each service that wants one writes its own.
- [ ] **EV3.** Name the events of the core: the folder that changed, the
      document that changed, the setting that changed, the extension that was
      installed, the data of the terminal, the diagnostic that changed.
- [ ] **EV4.** Carry the events to the page. The router writes its own
      messages to the page (`emitToUi` in `VSCodeProtocol.cpp`) and the
      events of the core are not part of that. The two have to meet, or the
      core needs a second way of telling the page things.
- [ ] **EV5.** Let a listener go without the emitter keeping it alive. The
      emitter keeps the listeners in a `std::function`, which holds whatever
      the listener holds.
- [ ] **EV6.** Use the folder. The services that need it are the ones in the
      empty folders of `src/core/`.

## Related
- `src/core/concurrency/TODO.md` — the token that is built on the emitter
- `src/core/ipc/TODO.md` — the way the page is told things today
