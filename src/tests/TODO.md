# Vrutti IDE — src/tests/ TODO

**Scope:** `vrutti_ide/src/tests/` only. Parent `vrutti/` never touched.

## Purpose
The tests of the core. Every one of them is a program that is run by CTest.

## Files
| Folder | What it does | State |
|--------|--------------|-------|
| `integration/` | The tests of the core, one program per subject | Real |

## What works
- Twenty-six source files make twenty-three programs that CTest runs. The
  count of the checks is 634 on windows and 636 on linux, where a link of a
  folder may be made and two more checks of it run.
- The tests do not stand still and look: they start a real shell, they
  install a real extension, they write hostile archives and read them back,
  they feed a broken frame to the pipe, and they open a real named pipe and
  talk over it.
- The whole run takes about twenty-four seconds on windows and about ten
  seconds in the container. The terminal test alone used to take 86 seconds
  because of a bug in the way the shell was started; the bug is fixed and
  the test takes 1.5 seconds.
- The work that must not be trusted runs on a thread of its own, and the
  thread outlives the runner that started it. The state of the runner is
  shared with the thread, so the thread never touches a thing that is gone.
  The runner used to keep that state in itself, and the thread woke up
  after the runner was destroyed and locked a mutex that was no longer
  there: the suite of the JSON died with a signal that looked like the
  fault of the code under test.

## Tasks (Priority Order)

- [ ] **TST1.** Give the page a test runner of its own. The tests of the
      core are C++; the page has none. `vitest` would give the page the same
      kind of proof that the core has.
- [ ] **TST2.** Test the undo of the piece table. The insert, the remove
      and the length are tested; the undo is not there at all, because the
      piece table has no undo.
- [ ] **TST3.** Test the reading of the settings on its own. The writing is
      tested, the concurrent writing is tested, and the reading of a file
      that was written is tested as part of something else.
- [ ] **TST4.** Test the `IPCClient` on its own. The round trip over the
      real pipe is tested by three suites; the client itself is only ever
      tested with a host on the other end.
- [ ] **TST5.** Test the unloading of a plugin, and the loading of two
      plugins at the same time. The loader is tested: six plugins are loaded
      and shut down, and a failed load is tested.
- [ ] **TST6.** Start the editor itself in a test and open a file, write in
      it, save it and close it. Nothing today starts `vrutti_app.exe`.
- [ ] **TST7.** Close the editor in a test and check that no process is left
      behind.
- [ ] **TST8.** Install an extension from Open VSX in a test. The install
      from a local `.vsix` is tested end to end; the way over the network is
      not.
- [ ] **TST9.** Run the tests from another working directory. The paths are
      resolved against the application today, and it is checked by reading
      the code, not by running it from somewhere else.

## The suites and what each one proves

| Suite | Checks | What it proves |
|-------|--------|----------------|
| `IntegrationTest` | 4 | The whole core comes up |
| `ThemeServiceTest` | 15 | The themes are found, read and resolved |
| `ProtocolFallbackTest` | 21 | A call that is not answered gets the safe answer |
| `ExthostFileSystemTest` | 40 | `vscode.workspace.fs` over the pipe |
| `MainThreadDocumentsTest` | 41 | The documents open, change and are saved |
| `ExtensionInstallerTest` | 106 | The archive of an extension is read safely |
| `ExtensionInstallProtocolTest` | 27 | The host is told about the install |
| `ExtensionInstallE2ETest` | 7 | A real extension runs in the real host |
| `JsonFuzzTest` | 24 | The parser of the core survives anything |
| `IpcFuzzTest` | 22 | The framing of the pipe survives anything |
| `CoreHardeningTest` | 56 | The paths of the data of the user are held |
| `BridgeProtocolTest` | 35 | The page may only send what it may send |
| `WindowBridgeTest` | 25 | The bindings of the window read their arguments |
| `SearchPluginTest` | 11 | The search answers what the page expects |
| `ProcessRunnerTest` | 21 | The programs are started without a shell |
| `TerminalProcessTest` | 7 | A real shell takes a typed command |
| `WorkspaceStateTest` | 11 | The folder that is open is kept |
| `ThemeSettingsTest` | 10 | The chosen theme is remembered |
| `ExtensionNlsTest` | 22 | The words of an extension are found |
| `WebviewServiceTest` | 28 | The views of an extension work |
| `TerminalPaletteTest` | 20 | The terminal takes the colours of the theme |
| `QuickInputTest` | 38 | An extension can ask the user a question |

## Related
- `src/tests/integration/TODO.md` — the tests one by one
- `docs/VERIFICATION.md` — the sweep of the whole editor
