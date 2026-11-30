# Vrutti IDE — src/core/webview/ TODO

**Scope:** `vrutti_ide/src/core/webview/` only. Parent `vrutti/` never touched.

## Purpose
The webview panels of the extensions: a page of its own, shown by the
extension inside the editor.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The service that was meant to live here was written next door instead, in
`src/core/webviews/`, and it is real and tested. What it does is the work of
the views of the extensions -- a view of the sidebar, a tab of the panel --
and not the work of the panels.

The two names are one letter apart and they mean two different things:

- a **view** is a slot that the extension fills. The extension registers that
  it gives a view, and the core asks it for the words of the page when the
  view is shown. That is `src/core/webviews/`.
- a **panel** is a tab that the extension opens itself, with a title and a
  position. The upstream shape is `MainThreadWebviewPanels`, with seven
  methods, and it has no handler at all.

## Tasks (Priority Order)

- [ ] **WB1.** Answer `MainThreadWebviewPanels`: `$createOrShow`,
      `$createWebviewPanel`, `$dispose`, `$reveal`, `$setTitle`,
      `$setIcon`, `$setWebviewPanelOptions`.
- [ ] **WB2.** Give the panel a place on the screen. A panel of an extension
      is a tab of the panel of the editor, with a title and an icon, and it
      can be brought to the front.
- [ ] **WB3.** Give the panel its words, the way the view has its words. The
      service of `webviews/` knows how to carry the words of a page and the
      messages that go both ways; the panel has to use the same path.
- [ ] **WB4.** Give the panel its options: what the page is allowed to do.
      The options of a view are read today; the options of a panel are not.
- [ ] **WB5.** Tell the extension when its panel is closed. The extension
      has to know that its panel is gone, so that it can let go of what it
      holds.
- [ ] **WB6.** Answer the call of the extension that opens a panel:
      `vscode.window.createWebviewPanel`. The legacy API can ask for one and
      gets nothing.

## Related
- `src/core/webviews/TODO.md` — the views, which are real
- `src/core/ipc/TODO.md` — `MainThreadWebviewPanels` and `MainThreadWebviewViews`
- `src/ext/api/webview-api.js` — the call of the extension
