# Vrutti IDE — src/core/webviews/ TODO

**Scope:** `vrutti_ide/src/core/webviews/` only. Parent `vrutti/` never touched.

## Purpose
The views of the extensions: the slots of the editor that an extension fills
with a page of its own.

## Files
| File | What it does | State |
|------|--------------|-------|
| `WebviewService.h/.cpp` | The views: who gives them, their words, their title, their badge, their messages | Real, tested |

## What works
The shape of the talk is the one of the upstream workbench:

```
the extension  ->  $registerWebviewViewProvider  ->  the core
the page       ->  webviewView/resolve            ->  the core
the core       ->  $resolveWebviewView            ->  the extension
the extension  ->  $setHtml                       ->  the core
the core       ->  webview/setHtml                ->  the page
```

- The service is the one place that knows how a webview is put together, so
  that a view of the sidebar and a tab of the panel work the same way.
- An extension that gives a view may not be awake yet. The service asks the
  host to wake it up, and it asks only once: an extension that does not give
  the view is not asked again and again.
- A view that no extension gives is not an error. The page is told that
  there is nothing behind the view, and the rest of the editor carries on.
- An extension that could not give its words is not an error either. The page
  is shown a page that says so.
- The title, the description and the badge of a view are carried to the page.
- The messages of the extension and the messages of the page go both ways.

## The proof
`src/tests/integration/WebviewServiceTest.cpp` walks the whole talk: the
registration, the waking up, the words, the title, the badge, the messages
and the closing.

## Tasks (Priority Order)

- [ ] **WBV1.** Answer `MainThreadWebviewViews`. The six methods
      -- `$registerWebviewViewProvider`, `$unregisterWebviewViewProvider`,
      `$setWebviewViewTitle`, `$setWebviewViewDescription`,
      `$setWebviewViewBadge`, `$show` -- have handlers and they work. What is
      missing is the other half: the page has to be able to say that it wants
      a view, so that the service knows which view to ask for.
- [ ] **WBV2.** Carry the options of a view to the page. `setOptions` exists
      in the service; the page has to act on them.
- [ ] **WBV3.** Let the page answer the messages of the extension. The
      service carries them; the page has to handle them.
- [ ] **WBV4.** Give the views a place of their own in the page. The views
      are registered by the extensions and asked for by the service; the
      sidebar of the editor does not yet show them.
- [ ] **WBV5.** Close the view when the extension is uninstalled. The view
      provider is unregistered; the view that is open stays open.

## Related
- `src/core/webview/TODO.md` — the panels, which are not there yet
- `src/core/ipc/TODO.md` — `MainThreadWebviewViews` and `MainThreadWebviews`
- `src/ui/frontend/src/components/TODO.md` — the page of the views
