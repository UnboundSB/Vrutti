# Vrutti IDE — src/tests/integration/ TODO

**Scope:** `vrutti_ide/src/tests/integration/` only. Parent `vrutti/` never touched.

## Purpose
The tests of the core. Each one is a program with its own main, and CTest
runs them one by one.

## Files

### The harness
| File | What it does |
|------|--------------|
| `ExtHostPipeClient.h` | The client that talks to a core over a real named pipe |
| `HostileRunner.h` | Runs untrusted work on a thread with a watchdog |
| `TestPlatform.h` | The little that differs between the systems |
| `TestZip.h` | Writes hostile archives for the tests to read |

### The tests
| File | What it proves |
|------|----------------|
| `BridgeProtocolTest.cpp` | The page may only send a method that the core knows, with the shape it expects |
| `CoreHardeningTest.cpp` | The paths, the archives, the versions, the documents and the settings of the user are held |
| `ExtensionInstallE2ETest.cpp` | A `.vsix` is installed by the core and the extension runs in the real host |
| `ExtensionInstallerTest.cpp` | The archive of an extension is read safely |
| `ExtensionInstallProtocolTest.cpp` | The host is told about the extension that was installed |
| `ExtensionNlsTest.cpp` | The words of an extension are found in its own package |
| `ExthostFileSystemTest.cpp` | `vscode.workspace.fs` works over the pipe |
| `ExtHostIntegrationTest.cpp` | The plugins of the core come up and go down |
| `IpcFuzzTest.cpp` | The framing of the pipe survives broken frames |
| `JsonFuzzTest.cpp` | The parser of the core survives anything |
| `MainThreadDocumentsTest.cpp` | A document opens, changes and is saved |
| `PathPolicyTest.cpp` | The paths that come from the page stay inside the roots that the editor owns |
| `ProcessRunnerTest.cpp` | The programs are started without a shell |
| `QuickInputTest.cpp` | An extension can ask the user a question, and the answer of the user comes back |
| `ProtocolFallbackTest.cpp` | The safe answer of a call that is not implemented |
| `SearchPluginTest.cpp` | The search answers what the page expects |
| `TerminalPaletteTest.cpp` | The terminal takes the colours of the theme |
| `TerminalProcessTest.cpp` | A real shell takes a typed command and answers |
| `ThemeServiceTest.cpp` | The themes are found, read and resolved |
| `ThemeSettingsTest.cpp` | The chosen theme is remembered |
| `WebviewServiceTest.cpp` | The views of an extension work |
| `WindowBridgeTest.cpp` | The bindings of the window read their arguments |
| `WorkspaceStateTest.cpp` | The folder that is open is kept |

## Tasks (Priority Order)

- [x] **INT0.** The safe answers are proved by `ProtocolFallbackTest.cpp`,
      which drives the real router and checks the answer of every shape that
      has no handler.
- [x] **INT0b.** The file system of the extension host is proved by
      `ExthostFileSystemTest.cpp`: stat, read, list, write, make a folder,
      delete, rename, copy, and the names of the errors.
- [x] **INT4.** The terminal is proved by `TerminalProcessTest.cpp`: a real
      shell is started, a command is typed into it, and the answer is
      waited for.
- [x] **INT4b.** The race of the colours of the shell is closed. The test
      waited for the word "vrutti-red", and the echo of the command holds
      that word too, so the test could look at the echo and not at the
      answer: it failed once in about eight runs. The test now waits for
      the escape of the red, which only the answer can hold, and it finds
      the word after the escape, because the console of windows breaks the
      line where it is full. Forty runs in a row pass.
- [x] **INT8.** The parser of the core is proved by `JsonFuzzTest.cpp`:
      random text, text that is cut off, nesting that goes too deep, and the
      writer of the core.
- [x] **INT9.** The framing of the pipe is proved by `IpcFuzzTest.cpp`:
      text that is not JSON, a frame that never ends, a frame that is too
      big.
- [x] **INT10.** The calls that are never answered are given up on at the
      deadline, and the table of the open calls is bounded.
- [x] **INT11.** The paths that come from the page are proved by
      `PathPolicyTest.cpp`: the folder that is open, the folder of the
      extensions, the file that the user has opened, the link that points
      outside of a root, the name that walks up with `..`, and the file that
      is too big. The test also reads the source of the window and fails if
      a binding of a path does not go through the policy.
- [ ] **INT1.** Start the editor itself in a test and drive it. No test
      starts `vrutti_app.exe`; the window is only read as text.
- [ ] **INT2.** Check the folder that is open on the page, and not only in
      the core.
- [ ] **INT3.** Drive the document through the page, and not only through
      the protocol.
- [ ] **INT5.** Check that the extension shows in the sidebar of the page.
- [ ] **INT6.** Close the editor in a test and check that no process is left
      behind.
- [ ] **INT7.** Run the tests from another working directory.
- [x] **INT13.** The pickers of the extensions are proved by
      `QuickInputTest.cpp`: the core asks the page, waits for the user, and
      gives the answer to the host. The test plays both parts -- the host and
      the page -- over the real pipe.
- [ ] **INT11.** Put the hostile themes into `CoreHardeningTest.cpp`. The
      themes have their own test, `ThemeServiceTest.cpp`, but the file that
      holds the hostile input of the core does not hold the hostile themes.
- [ ] **INT12.** Test the page. There is no test of the page at all; the
      frontend has no runner of its own. See `src/tests/TODO.md`.

## Related
- `src/tests/TODO.md` — the tests of the whole editor
- `docs/VERIFICATION.md` — the sweep of the whole editor
- `src/core/ipc/TODO.md` — the shapes that the core does not answer yet
