# Vrutti IDE — src/core/notifications/ TODO

**Scope:** `vrutti_ide/src/core/notifications/` only. Parent `vrutti/` never touched.

## Purpose
The messages that the editor gives the user: the little notes that appear and
go away, and the ones that stay until they are answered.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The messages reach the page today, but they arrive one at a time and with no
order and no life of their own:

- the router answers `MainThreadMessageService.$showMessage` and writes
  `window/showMessage` to the page;
- the page listens for `window/showMessage` now, in
  `vrutti-notifications.ts`, and shows the words of it as a toast;
- the legacy extension API sends `window/showInformationMessage`, and no
  handler of the core answers it.

So the path exists on both sides and does not meet in the middle.

## Tasks (Priority Order)

- [ ] **NOT1.** Write the service and the model: a message, how serious it
      is (information, warning, error), the words of it and the actions that
      may be taken on it.
- [ ] **NOT2.** Give the service its queue. Messages that arrive while the
      user is reading one have to wait their turn.
- [ ] **NOT3.** Expose the service over the IPC, as `notification/show` and
      `notification/hide`, and answer `MainThreadMessageService.$showMessage`
      with it.
- [ ] **NOT4.** Answer the calls of the extensions: `showInformationMessage`,
      `showWarningMessage`, `showErrorMessage`. The legacy API already sends
      them; nothing answers.
- [x] **NOT5.** Build the toast of the page. `vrutti-notifications.ts` is in
      `src/ui/frontend/src/components/`; the actions of a message are not
      drawn yet.
- [ ] **NOT6.** Keep the messages that matter. A failure that the user has to
      acknowledge cannot go away by itself.

## Related
- `src/core/ipc/TODO.md` — `MainThreadMessageService` and `MainThreadProgress`
- `src/ui/frontend/src/components/TODO.md` — the component of the page
- `src/ext/legacy/TODO.md` — the calls of the extensions
