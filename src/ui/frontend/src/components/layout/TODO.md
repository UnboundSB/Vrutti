# Vrutti IDE — src/ui/frontend/src/components/layout/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/components/layout/` only. Parent
`vrutti/` never touched.

## Purpose
The plan was to take the workbench of the reference editor apart into its
parts, so that each part could be put somewhere else and could be given its
own file.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Where the parts are today
Every part that this plan names is already there, in one file or in
another:

| The plan | Where it is today |
|----------|-------------------|
| `layout/activitybar.ts` | `vrutti-sidebar.ts` |
| `layout/sidebar.ts` | `vrutti-explorer-view.ts` |
| `layout/panel.ts` | `vrutti-panel.ts` |
| `layout/editor-group.ts` | `vrutti-editor-layout.ts` |
| `layout/statusbar.ts` | `vrutti-statusbar.ts` |
| `layout/titlebar.ts` | The window draws the frame |

The work of the plan is therefore a move, not a making.

## Tasks (Priority Order)

- [ ] **LAY1.** Move the bar of the views into `layout/activitybar.ts`.
- [ ] **LAY2.** Move the sidebar into `layout/sidebar.ts`.
- [ ] **LAY3.** Move the panel of the bottom into `layout/panel.ts`.
- [ ] **LAY4.** Move the group of the editor into `layout/editor-group.ts`.
- [ ] **LAY5.** Move the bar of the state into `layout/statusbar.ts`.
- [ ] **LAY6.** Give the title bar a file of its own, if the window is to
      draw it.
- [ ] **LAY7.** Say what a part is. A part has to know where it goes, what
      it shows, and when it is shown. None of that is written down.

## Related
- `src/ui/frontend/src/components/workbench/TODO.md` — the shell that puts the parts together
- `src/ui/frontend/src/components/TODO.md` — the parts as they are today
