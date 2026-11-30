# Vrutti IDE — src/ui/frontend/src/components/workbench/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/components/workbench/` only.
Parent `vrutti/` never touched.

## Purpose
The plan was to have a shell that puts the parts of the workbench together,
a registry of the parts, and the keeping of the arrangement.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Where the shell is today
The shell is `src/ui/frontend/src/main.ts`: about fifty kilobytes that hold
the root of the page, the commands, the keys, the menus and the
contributions of the core.

The registry of the parts is `src/ui/frontend/src/core/Registry.ts`, and it
is real and used by the editor, the menu and the source control.

The keeping of the arrangement is not there at all: the page does not
remember the parts that were open, and the window does not remember its
size.

## Tasks (Priority Order)

- [ ] **WB1.** Take the root of the page out of `main.ts` and put it in
      `workbench/workbench-shell.ts`, so that the shell is a part of the
      page and not the whole of it.
- [ ] **WB2.** Say what a part is, and write the registry of the parts in
      `workbench/part-registry.ts`. The registry of the contributions is
      there; the registry of the parts is not.
- [ ] **WB3.** Keep the arrangement of the parts between two runs, in
      `workbench/layout-service.ts`.
- [ ] **WB4.** Let the parts be given and taken away while the page is
      open. An extension that gives a view has to be able to have it shown.

## Related
- `src/ui/frontend/src/components/layout/TODO.md` — the parts
- `src/ui/frontend/src/core/TODO.md` — the registry of the contributions
- `src/ui/frontend/src/TODO.md` — the root of the page
