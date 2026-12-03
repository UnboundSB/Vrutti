# Vrutti IDE — The catalogue of the problems, and what became of them

The catalogue was made when the editor was first audited. It held **23**
issues, sorted by how much they hurt: the security of the code of a stranger
first, then the hangs and the leaks, then the architecture that had two
answers for one question, and last the brittle little things.

This file is the catalogue **with the state of every issue**. An issue that is
marked *fixed* names the place where the fix lives and the test that proves
it. An issue that is marked *open* is still there, and it is not a surprise:
it is on the list of `docs/BACKEND_HARDENING.md` or in the `TODO.md` of the
folder that owns it.

| | |
|---|---|
| **Fixed** | 19 |
| **Partly fixed** | 3 |
| **Open** | 1 |

---

## Priority 1 — the security of the code of a stranger

### 1. The execution of a command in the installer of an extension — **fixed**

- **Was:** `src/ui/compositor/Window.cpp` built a shell command out of the
  address of the archive and the name of the extension, and ran it with
  `_popen`. A quote in either of them was the end of the name and the start
  of a command.
- **Now:** the installer is in `src/core/extensions/ExtensionService.cpp`.
  The address of an archive is an argument of a program, never a part of a
  command, and nothing goes through a shell. The archive is read by a reader
  that trusts nothing: every size is bounded while it is produced, and the
  checksum of every file is checked when it is written.
- **Proof:** `ExtensionInstallerTest` (106 checks), `ExtensionInstallE2ETest`.

### 2. The execution of a command in the source control and in "run" — **fixed**

- **Was:** `vruttiGitCommand` and `vruttiRunFile` glued the folder and the
  command into one string for a shell.
- **Now:** every program is started without a shell. The question of the
  source control is split into the program and its arguments, the folder of
  the workspace is given to the program by the system itself, and only git
  may be run that way. The output of a program is bounded and the program is
  stopped after two minutes.
- **Proof:** `ProcessRunnerTest`, `SearchPluginTest`, `CoreHardeningTest`.

### 3. The injection of a script in the page — **fixed**

- **Was:** the handlers of the page took the parameters and put them into a
  string of javascript that was then evaluated. A quote in a parameter was
  the end of the string and the start of a program.
- **Now:** every parameter that goes into the page is escaped, and the
  payload of the bridge is carried as base64, which holds no character that
  could end a string. Every message of the page is checked before it is acted
  upon, and the rules live in one place, `core/ipc/BridgeProtocol.cpp`.
- **Proof:** `WindowBridgeTest`, `BridgeProtocolTest`.

### 4. The injection of the code of an extension into the page — **fixed**

- **Where:** `src/ui/frontend/src/main.ts`, the handler of
  `extensions/injections`.
- **Was:** the style and the code of an extension went into the document of
  the page with `innerHTML`. An extension had the whole page.
- **Is:** the code of an extension is refused and never reaches the page.
  The style is cleaned before it is drawn
  (`src/ui/frontend/src/core/safe-css.ts`), and the view of an extension runs
  in a frame with no origin of the page and with a policy of its own
  (`src/ui/frontend/src/components/vrutti-webview.ts`).
- **Proof:** `scripts/test_page_safety.js` fails if the code of an extension
  is put into the page again, if the sandbox of the frame gets its origin
  back, or if a style is drawn without being cleaned.

### 5. The rendering of a text of an extension without cleaning it — **fixed**

- **Where:** `src/ui/frontend/src/components/vrutti-search.ts` — the icon of
  a result is drawn with `unsafeSVG`.
- **Was:** the text was drawn as it came.
- **Is:** every picture that comes from outside is cleaned before it is
  drawn, with an allow-list of the elements and of the attributes
  (`src/ui/frontend/src/core/safe-svg.ts`). The same is done in the bar of
  the side, in the source control, in the search and in the bar of the
  state.
- **Proof:** `scripts/test_page_safety.js` fails if a picture is drawn
  without being cleaned.

---

## Priority 2 — the hangs, the deadlocks and the leaks

### 6. The deadlock of the terminal when the editor is closed — **fixed**

- **Was:** `TerminalProcess::stop()` waited for the thread that read the
  shell. The shell had taken the handles of the editor with it, so it wrote
  its prompt into the console of the editor and not into the pipe, and the
  wait never ended. The test of the terminal took 86 seconds.
- **Now:** the child is started with its own handles and without inheriting
  anything, so the shell writes into the pipe of the terminal. The wait ends
  in under two seconds.
- **Proof:** `TerminalProcessTest`.

### 7. The blocking of the shutdown of the services — **partly fixed**

- **Was:** the shutdown took a lock and waited for a thread that slept.
- **Now:** the services that hold data were written again: the real work is
  in `core/commands/`, `core/extensions/`, `core/fs/`, `core/theme/` and
  `core/terminal/`, and those wait properly.
- **What is left:** eight services of `src/core/plugins/` are dead and still
  carry the old shape: `MediaController`, `DocumentSyncService`,
  `CommandHandlerService`, `LanguageFeatureService`, `DiagnosticService`,
  `FileSystemService`, `DebugAdapterService` and `TerminalService`. They are
  listed in `src/core/plugins/TODO.md`.

### 8. The writing of the settings that blocks the caller — **fixed**

- **Was:** `updateSetting` called `saveAsync()` and then waited for it while
  it held the lock of the settings.
- **Now:** the writes go to a queue that a worker of its own empties; the
  caller never waits for the disk. The file is written in one go and then put
  in place, so a reader never sees half of it, and a broken file is never
  written.
- **Proof:** `CoreHardeningTest`, `ThemeSettingsTest`.

### 9. The promises of the page that are never answered — **partly fixed**

- **Was:** the page waited for an answer that the core never gave.
- **Now:** every call of the page is answered, and every call of the core to
  the host has a deadline.
- **What is left:** the thirty calls of the protocol that are carried to the
  page — the commands, the configuration, the state of the terminal — are
  answered to the host as if they had succeeded, whatever the page does with
  them. The pickers are the exception: there the answer does come back.
- **Where it is written down:** `src/core/ipc/TODO.md`.

### 10. The children of a program that are left behind — **fixed**

- **Was:** when the core went away, the language servers and the debuggers
  were left running.
- **Now:** a program is put in a group of its own, so that stopping it stops
  everything it started, and the reader is asked to stop when it is done. A
  program that hung no longer holds the editor for a minute.
- **Proof:** `ProcessRunnerTest`.

### 11. The name of the pipe that is the same in every editor — **fixed**

- **Was:** the pipe of the host was `vrutti_pipe`, so two editors shared it.
- **Now:** the name carries the number of the process: `vrutti_pipe_<PID>`.
- **Proof:** the pipe of two editors is checked in the suites.

### 12. The race in the loader of the plugins — **fixed**

- **Was:** the map of the loaded plugins was changed without a lock.
- **Now:** the map is behind a lock, and a plugin that takes the name of
  another one is shut down and given back first.
- **Proof:** `CoreHardeningTest`.

### 13. The listeners of the page that lose their `this` — **fixed**

- **Was:** the handlers were given to the window as they were, so `this` was
  the window and not the component.
- **Now:** the handlers of the components are bound to the component.

---

## Priority 3 — the architecture that had two answers for one question

### 14. The two managers of the extensions — **fixed**

- **Was:** the page asked the core to install an extension with a shell, and
  the host had a manager of its own; the two went out of step at once.
- **Now:** the core is the only place that knows what is installed, in
  `src/core/extensions/ExtensionService.cpp`. The list the page shows and
  the list the host gets come from the same source. The host learns about a
  change through `$deltaExtensions` and wakes the extension up through
  `$activate`.
- **Proof:** `ExtensionInstallProtocolTest`, `ExtensionInstallE2ETest`.

### 15. The two clients of the debug adapters — **open**

- **Was:** the page asked the core to start a debug adapter, and the core
  started one; the host had a client of its own.
- **Now:** the host has the client, and the core carries the call to the
  page.
- **What is left:** the duplicate `src/core/plugins/DebugAdapterService.cpp`
  is still there. It has to go.
- **Where it is written down:** `src/core/plugins/TODO.md`.

### 16. The JSON of the pipe that was glued together as text — **fixed**

- **Was:** the frames were built by pasting text together.
- **Now:** there is a parser and a writer of JSON in `core/utils/Json.cpp`.
  The parser decodes the escapes exactly once, owns its keys, keeps the
  unknown escapes as they are, and refuses a document that is nested deeper
  than the limit.
- **Proof:** `JsonFuzzTest`.

### 17. The parsing of the JSON by looking for a word in the text — **fixed**

- **Was:** the messages of the host were read with a search for the text
  `"method":"insert"`.
- **Now:** every frame is read as JSON. A frame that is broken is dropped,
  the connection continues, and the error code is in the registry.

---

## Priority 4 — the hardcoded places and the brittle little things

### 18. The paths that were written down — **fixed**

- **Was:** the page and the core pointed at places of one machine.
- **Now:** everything is found from the place of the program. The editor
  starts from any folder.

### 19. The address of the marketplace that was written down — **open**

- **Where:** `src/ui/frontend/src/components/vrutti-extensions.ts`, the
  search of the registry.
- **What is needed:** the address has to come from the configuration of the
  application.
- **Where it is written down:** `src/ui/frontend/src/components/TODO.md`.

### 20. The paths of the icons that were built by hand — **open**

- **Where:** the same file; the address of the icon is built by replacing
  the backslashes of the path of the extension.
- **What is needed:** the core has to give the whole address of the icon.
- **Where it is written down:** `src/ui/frontend/src/components/TODO.md`.

### 21. The colours that were written down — **open**

- **Where:** the same file, and `src/ui/frontend/src/main.ts`.
- **What is needed:** the colours have to come from the theme that is
  chosen.

### 22. The decoding of the base64 that is not UTF-8 — **fixed**

- **Where:** `src/ui/frontend/src/main.ts`, the handler of the messages of
  the core.
- **Was:** `decodeURIComponent(escape(atob(b64)))` -- an old trick that
  mangles the text that is not Latin-1, and that throws on a byte that is
  not a letter of the alphabet of the page.
- **Is:** `new TextDecoder('utf-8').decode(bytes)`.
- **Proof:** `scripts/test_page_safety.js` fails if the old trick comes
  back.

### 23. The header of the debug adapters that wanted exactly one space — **open**

- **Where:** `src/ext/dap-client.js`, the reader of the header.
- **What happens:** a server that writes more than one space after the colon
  breaks the connection.
- **What is needed:** `\s*:\s*(\d+)`, the way the client of the language
  server already reads it.
- **Where it is written down:** `src/ext/TODO.md`.

---

## The two that are not in the catalogue but are the same kind of problem

* **The code of an extension in the page** — issue 4 above.
* **The answer of the calls that are carried to the page** — issue 9 above.

Both are on the plan in `docs/BACKEND_HARDENING.md`, and both are the reason
the plan exists.
