# Vrutti IDE — src/ui/frontend/src/services/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/services/` only. Parent `vrutti/`
never touched.

## Purpose
The plan was to hold here the services of the page: the one that talks to
the core, the one that keeps the state of the page, and the one that keeps
the state of the user.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Where the work of the plan is today
- The one that talks to the core is `src/ui/frontend/src/core/bridge.ts`
  and the `dom-bridge.ts` next to the root.
- The one that keeps the state of the user is spread over the page: the
  theme in `ThemeBridge.ts`, the name of the user in `main.ts`, the icon
  theme in `ThemeBridge.ts` -- all three in the storage of the browser.
- The one that keeps the state of the page is `core/Registry.ts`, which is
  a registry of contributions and not a store of state.

## Tasks (Priority Order)

- [ ] **SVC1.** Decide whether this folder is wanted. The page has no
      layer of services today, and the parts that talk to the core do it
      through `(window as any).vrutti…`, which is neither typed nor
      checked.
- [ ] **SVC2.** If it is wanted, write the one that talks to the core, with
      the shape of each of the forty-eight bindings, so that a name that is
      wrong is caught when the page is built and not when the user clicks.
- [ ] **SVC3.** If it is wanted, write the one that keeps the state of the
      user, and let it keep the settings in the core rather than in the
      storage of the browser.
- [ ] **SVC4.** If it is wanted, write the one that keeps the state of the
      page, so that the parts do not each keep their own.

## Related
- `src/ui/frontend/src/core/TODO.md` — the registry and the dialogs
- `src/ui/frontend/src/TODO.md` — the root of the page
