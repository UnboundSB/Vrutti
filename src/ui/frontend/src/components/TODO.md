# Vrutti IDE — src/ui/frontend/src/components/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/src/components/` only. Parent `vrutti/` never touched.

## Purpose
The parts of the page: every button, every panel, every list.

## Files

### The parts that are there
| File | What it does | State |
|------|--------------|-------|
| `vrutti-editor.ts` | The editor: CodeMirror 6 | Real |
| `vrutti-editor-layout.ts` | The groups of the editor and the way they are split | Real |
| `vrutti-diff-editor.ts` | The editor of the differences | Real |
| `vrutti-terminal.ts` | The terminal itself: xterm.js | Real |
| `vrutti-terminal-view.ts` | The panel that holds the terminal | Real |
| `vrutti-explorer-view.ts` | The panel of the explorer | Real |
| `vrutti-sidebar.ts` | The bar of the views | Real |
| `vrutti-tree-view.ts` | The tree of the files | Real |
| `vrutti-search.ts` | The search | Real |
| `vrutti-scm.ts` | The source control | Real |
| `vrutti-git-graph.ts` | The graph of git | Real |
| `vrutti-problems-view.ts` | The problems | Real |
| `vrutti-output-view.ts` | The output | Real |
| `vrutti-debug-console.ts` | The console of the debug | Real |
| `vrutti-debug-sidebar.ts` | The sidebar of the debug | Real |
| `vrutti-extensions.ts` | The extensions | Real |
| `vrutti-extension-details.ts` | The page of one extension | Real |
| `vrutti-settings.ts` | The settings | Real |
| `vrutti-quick-pick.ts` | The box of the quick pick of the page itself | Real |
| `vrutti-quick-input.ts` | The pickers of the extensions: the quick pick and the box in which something is written | Real |
| `vrutti-context-menu.ts` | The menu of the right button | Real |
| `vrutti-menubar.ts` | The menu at the top | Real |
| `vrutti-statusbar.ts` | The bar at the bottom | Real |
| `vrutti-panel.ts` | The panel at the bottom | Real |
| `vrutti-task-manager.ts` | The tasks | Real |
| `vrutti-webview.ts` | The page of a view of an extension | Real |
| `codicons.ts` | The pictures of the codes | Real |
| `xterm-styles.ts` | The colours of the terminal | Real |
| `xterm-css.ts` | — | Empty, delete it |
| `explorer/` | The tree of the files | Real |
| `scm/` | The source control and its graph | Real |
| `layout/` | — | Empty |
| `workbench/` | — | Empty |

## What works
- The editor is a real editor: the languages, the folding, the completion,
  the lint, the history, the minimap, the breakpoints, and the colours of
  the theme of the editor.
- The editor is split: `vrutti-editor-layout.ts` has the tree of the groups
  of the editor, it can be split into two, and the line between them can be
  dragged. The old plan said that this was not there.
- The terminal takes the colours of the theme of the editor and takes them
  again when the theme changes.
- The search marks the matches in the line and lets the user open the file.
- The source control refuses a picture that holds a script or an event
  handler, and draws it with `unsafeSVG` after `sanitizeSvg` has cleaned
  it.
- The pickers of the extensions are there: `vrutti-quick-input.ts` listens for
  the messages of the core, shows the picker of the extension, and gives the
  choice of the user back to the core. It is a part of its own, not a part of
  the quick pick of the page.

## Tasks (Priority Order)

- [x] **CMP1.** Encode the input of the terminal as UTF-8.
      `vrutti-terminal.ts` called `btoa(data)` on the text the user typed,
      and `btoa` throws on any character above U+00FF: a letter outside
      Latin-1 could not be typed in the terminal at all. The text is written
      into bytes of UTF-8 first, and the bytes are what is carried as base64.
- [x] **CMP2.** Take the pictures of the search out of the page with
      `unsafeHTML`. The search put the picture of a file into the page
      without a word of checking, twice. It cleans them now with
      `sanitizeSvg`, the same rule that the source control already had.
- [ ] **CMP3.** Put the extensions of the user in a frame of their own. The
      style of an extension goes into the document of the page. It is
      cleaned before it is drawn now, and the code of an extension is
      refused outright, and the view of an extension runs in a frame with no
      origin of the page; the style of an extension still goes into the
      document of the page.
- [ ] **CMP4.** Answer the messages of the core. `window/showMessage` has
      a listener now, in `vrutti-notifications.ts`, and the errors of the
      extensions with it; the buttons of a message have no way back yet,
      and the commands, the configuration and the state of the terminal
      are the same shape of problem.
- [ ] **CMP5.** Give the replace of the search to the core. The search of
      the core can replace in files; the page never asks it to.
- [ ] **CMP6.** Let the search be called off. A search runs to the end.
- [ ] **CMP7.** Keep the settings out of `localStorage`. The page keeps a
      second copy of the theme and of the name of the user.
- [ ] **CMP8.** Delete `xterm-css.ts`. It is empty.
- [ ] **CMP9.** Say what is still missing of the editor: the breadcrumbs, the
      outline of the symbols, the rename of the symbol, the reference of the
      symbol, and the code actions.
- [ ] **CMP10.** Bring the views of the extensions into the sidebar. The
      core carries the views of the extensions, and the sidebar of the page
      does not show them. See `src/core/webviews/TODO.md`.
- [ ] **CMP11.** Make the "save as" a dialog. The command answers "Save As
      is not built yet".

## The parts that were planned and are not there
The plan of `layout/` and `workbench/` was to take the workbench of the
reference editor apart into parts -- the bar of the views, the sidebar, the
panel, the group of the editor, the bar of the state, the title bar -- and
to have a shell that puts them together, with a registry of the parts and
the keeping of the arrangement.

The page today is one root, `main.ts`, of about fifty kilobytes, and the
parts are imported one by one. The plan is not wrong; it is simply later
than the work. The parts that the plan names are all there in one file or
in another:

| The plan | Where it is today |
|----------|-------------------|
| `layout/activitybar.ts` | `vrutti-sidebar.ts` |
| `layout/sidebar.ts` | `vrutti-explorer-view.ts` |
| `layout/panel.ts` | `vrutti-panel.ts` |
| `layout/editor-group.ts` | `vrutti-editor-layout.ts` |
| `layout/statusbar.ts` | `vrutti-statusbar.ts` |
| `layout/titlebar.ts` | — (the window draws the frame) |
| `workbench/workbench-shell.ts` | `main.ts` |
| `workbench/part-registry.ts` | `core/Registry.ts` |
| `workbench/layout-service.ts` | — |

## Related
- `src/ui/frontend/src/core/TODO.md` — the registry the parts use
- `src/ui/frontend/src/components/explorer/TODO.md` — the tree of the files
- `src/ui/frontend/src/components/scm/TODO.md` — the source control
- `src/ui/frontend/src/components/layout/TODO.md` — the plan of the parts
- `src/ui/frontend/src/components/workbench/TODO.md` — the plan of the shell
