# Vrutti IDE — src/ui/frontend/src/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/` only. Parent `vrutti/` never touched.

## Purpose
The source of the page.

## Files
| File | What it does | State |
|------|--------------|-------|
| `main.ts` | The root of the page: the commands, the keys, the menus | Real |
| `ThemeBridge.ts` | Puts the colours of the theme on the page | Real |
| `globalHover.ts` | The style of the thing under the mouse | Real |
| `shared-styles.ts` | The styles that every part shares | Real |
| `components/` | The parts of the page | Real |
| `core/` | The registry, the contributions, the dialogs | Real |
| `services/` | — | Empty |

## What works
- The root of the page holds the commands, the keys and the menus, and it
  registers the contributions of the core.
- The bridge of the theme puts the colours of the theme on the document
  element as `--vrutti-*` variables, and then says so with the event
  `theme-loaded`, so that the parts that need the colours -- the terminal,
  the editor -- can take them again.
- The dialogs of the page are in one place, in `core/dialogs.ts`, so that
  every message of the user looks the same.

## Tasks (Priority Order)

- [x] **FE1.** Decode the base64 with `TextDecoder`. `main.ts` used to use
      `decodeURIComponent(escape(atob(b64)))`, and `escape` is not a
      standard function. It decodes the bytes of the core with
      `new TextDecoder('utf-8')` now, and the old way back is refused by
      `scripts/test_page_safety.js`.
- [ ] **FE2.** Answer the messages of the core. The core writes
      `window/showMessage` to the page, and `vrutti-notifications.ts`
      listens for it now; the answer of the user to the buttons of a
      message has no way back yet.
- [ ] **FE3.** Give the page a way of being told about the changes of the
      extensions, the commands and the views without the page having to
      listen for each one by itself.
- [ ] **FE4.** Put the services in `services/` or delete the folder. It
      holds nothing but this TODO and the structure of it.

## Related
- `src/ui/frontend/src/components/TODO.md` — the parts of the page
- `src/ui/frontend/src/core/TODO.md` — the registry, the dialogs and the
  cleaning of the pictures and of the styles that come from outside
- `src/ui/frontend/TODO.md` — the build of the page
- `scripts/test_page_safety.js` — the checks of the safety of the page
