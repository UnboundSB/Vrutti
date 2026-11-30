# Vrutti IDE — src/core/memory/ TODO

**Scope:** `vrutti_ide/src/core/memory/` only. Parent `vrutti/` never touched.

## Purpose
The memory of the core: the places where the memory is given out on purpose,
and the way a thing that holds a handle is let go.

## Files
| File | What it does | State |
|------|--------------|-------|
| `ArenaAllocator.h/.cpp` | A bump allocator: it gives out blocks and gives them all back at once | Real, barely used |
| `Disposable.h` | `IDisposable` and the store that holds a list of them | Real, unused |

## Tasks (Priority Order)

- [ ] **MEM1.** Use the allocator. It is written, and the only user of it is
      `utils/StringPool.cpp`, which is itself used by nobody. The JSON of the
      IPC and the messages of the bridge are the work that would use it.
- [ ] **MEM2.** Give the allocator its small objects. Every node of the JSON
      is a separate `new`, and a message of the IPC holds hundreds of them.
- [ ] **MEM3.** Say how much memory the core holds. There is no counter
      anywhere, and the editor is meant to run on a small machine.
- [ ] **MEM4.** Use the disposable store. Every plugin that holds a handle
      gives it back in its own `shutdown()` by hand, and a plugin that is
      unloaded twice, or that throws on the way out, keeps its handle. The
      store is the way to be sure.
- [ ] **MEM5.** Give the arena of the IPC its scope. The parsing of a message
      could use one arena that is emptied when the message is answered.

## Related
- `src/core/utils/TODO.md` — where the JSON and the messages are made
- `src/core/plugins/TODO.md` — the plugins that have to let go of their handles
