# Vrutti IDE — src/ui/frontend/src/core/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/core/` only. Parent `vrutti/`
never touched.

## Purpose
The heart of the page: the registry of what is there, the contributions of
the core, and the messages of the user.

## Files
| File | What it does | State |
|------|--------------|-------|
| `Registry.ts` | What the extensions and the core have given to the page | Real |
| `core-contributions.ts` | The commands, the menus and the keys of the core | Real |
| `dialogs.ts` | The messages of the user | Real |
| `bridge.ts` | The small bridge to the window | Real |

## What works
- The registry holds the commands, the menus and the views that the
  extensions and the core have given. The menu, the editor and the source
  control read from it.
- The contributions of the core are in one file: the commands of the menu
  and of the keys are in one place, and the page does not have to know
  about them one by one.
- The messages of the user are in one place, so that every message of the
  editor looks the same.

## Tasks (Priority Order)

- [ ] **COR1.** Let the registry be given a thing while the page is open.
      The core tells the page about an extension that is installed after
      the start-up, and the page has to be able to take the new commands
      and the new views.
- [ ] **COR2.** Say what the registry holds and what it is for. The file is
      the one that every part of the page uses, and it has no description
      of itself.
- [ ] **COR3.** Let the page answer the messages of the core. The core
      writes `window/showMessage` to the page and nothing listens for it.
- [ ] **COR4.** Make the messages of the user come from the core. The
      messages of the page are made in the page; the core has its own.

## Related
- `src/ui/frontend/src/components/TODO.md` — the parts that read the registry
- `src/core/ipc/TODO.md` — the messages that come from the core
- `src/ui/frontend/src/TODO.md` — the root of the page
