# Vrutti IDE — src/core/telemetry/ TODO

**Scope:** `vrutti_ide/src/core/telemetry/` only. Parent `vrutti/` never touched.

## Purpose
The measuring of how the editor is used, when the user has agreed to it.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The upstream shape is `MainThreadTelemetry`, and it has two handlers:
`$publicLog` and `$setExperimentProperty`. They answer, and they do nothing:
the numbers go nowhere.

There is no consent, no sending and no report, and that is the right state
for a folder that has no service: nothing is collected, so nothing can leak.

## Tasks (Priority Order)

- [ ] **TEL1.** Decide whether Vrutti measures anything at all. A folder with
      a TODO and no code is a promise; if the answer is no, the folder should
      go and the two handlers should say that they do nothing.
- [ ] **TEL2.** If the answer is yes, write the service: an event has a name
      and its properties, and the properties are checked before they are
      counted.
- [ ] **TEL3.** Ask the user first. The consent has to be asked on the first
      run, and the answer has to be remembered.
- [ ] **TEL4.** Take the person out of the numbers. A path, a name of a file,
      a name of a user and an address are all things that must not be sent.
      The list of what may not be sent has to be written down.
- [ ] **TEL5.** Write the crash report. The report of a crash is the one thing
      that is worth having, and it has to have the same rules: no path, no
      name.
- [ ] **TEL6.** Answer the two handlers with the service, so that an
      extension that logs an event is not answered with a lie.

## Related
- `src/core/ipc/TODO.md` — `MainThreadTelemetry`
- `src/core/secrets/TODO.md` — the keys that must never be counted
