---
layout: doc
title: Verification
description: What works, what does not, and how it was shown.
---

# Verification — what works, what does not, and how it was shown

This file is the report of the last full sweep of the editor. It says what
was checked, how it was checked, what came out of it, and what is still
open. Every claim in it can be repeated with the commands that are given
here.

---

## 1. How the sweep was done

| Rule | Why |
|---|---|
| **No keyboard and no mouse were sent into the application.** | The editor is the user's window. Everything below is shown by the log of the editor and by the suites of the tests. |
| **Two systems were used.** | Windows 11 with the native build, and Debian bookworm inside the container image. |
| **The same suites run on both.** | The suites that needed windows alone were made to run on the systems of the family of linux, so that none of them is skipped there. |

| System | How it was made | How it was run |
|---|---|---|
| **Windows** | CMake + MinGW-w64 (ucrt64), Release | `build\vrutti.exe` and the packaged `Vrutti_Release\vrutti.exe` |
| **Linux** | the `builder` stage of `Dockerfile` | the `runtime` stage and the `tests` stage of the same file |

### The numbers

Both columns were measured: the windows column by running the suites on the
machine, the linux column by running the same suites inside the image.

| | Windows | Linux (container) |
|---|---|---|
| Suites of the tests | 23 | 23 |
| Suites that passed | 23 | 23 |
| Checks inside the suites | 634 | 636 |
| Checks that failed | 0 | 0 |

The two checks that differ are the ones of the link that points out of a
folder. A link of a folder may only be made where the system allows it: on
linux it is made, and the two checks of it run; on windows the system
refuses it, the suite says so with `[SKIP]`, and the two checks do not run.
The suites are the same on both systems; the number of the checks follows
what the system of the moment allows.

The whole run takes about ten seconds on linux and about twenty seconds on
windows. Both columns hold the same suites: the suite of the pickers of the
extensions is in the image as well.

---

## 2. The suites of the tests, one by one

| Suite | What it proves | Checks |
|---|---|---|
| `IntegrationTest` | every plugin of the core boots, works and shuts down cleanly | 4 |
| `ThemeServiceTest` | the built-in themes, the themes of the extensions, the chains of `include`, the mapping to the colours of the page, the icon themes | 15 |
| `ProtocolFallbackTest` | a feature the core does not have is answered with a default of the right type, never with an error | 21 |
| `ExthostFileSystemTest` | an extension can use the file system: read, write, create, delete, walk | 40 |
| `MainThreadDocumentsTest` | an extension can open, change and save a document | 41 |
| `ExtensionInstallerTest` | an extension is installed safely: the archive, the paths that stay inside, the cleanup | 106 |
| `ExtensionInstallProtocolTest` | an extension that is installed reaches the extension host | 27 |
| `ExtensionInstallE2ETest` | a real extension is installed, unpacked, woken up and writes its own file through the core | 7 |
| `JsonFuzzTest` | the parser of JSON survives hostile input | 24 |
| `IpcFuzzTest` | the bridge survives hostile input: broken frames, frames that never end, frames that are too long, a peer that goes away | 22 |
| `CoreHardeningTest` | the hardening of the core: the paths, the plugins, the settings | 56 |
| `BridgeProtocolTest` | the frames of the bridge: the request, the reply, the cancel, the deadline | 35 |
| `WindowBridgeTest` | the bindings of the window answer what the page asks | 25 |
| `SearchPluginTest` | the search finds files and words, and runs no shell of its own | 11 |
| `ProcessRunnerTest` | a program is run without a shell, in the folder it was given, and is stopped when it takes too long | 21 |
| `TerminalProcessTest` | the terminal is a real shell: it writes its prompt, it answers a command, it writes the colours of the shell, it takes the size that was asked for, it starts in the right folder | 7 |
| `WorkspaceStateTest` | the state of the workspace: the folder, its name, closing it | 11 |
| `ThemeSettingsTest` | the choice of the theme and of the icons survives a restart | 10 |
| `ExtensionNlsTest` | the words of the extensions are in the language of the user | 22 |
| `WebviewServiceTest` | an extension may show a view of its own | 28 |
| `TerminalPaletteTest` | the terminal takes the colours of the theme that is chosen: the background, the foreground, the cursor, the selection and the sixteen colours of the terminal | 20 |
| `QuickInputTest` | an extension can ask the user a question: the quick pick and the box in which something is written, the answer of the user, the picker that was closed, the picker that nobody answered | 38 |
| `PathPolicyTest` | the paths that the page may reach: the folder that is open, the folder of the extensions, the file that the user has opened, and the paths that are refused | 43 on windows, 45 where a link of a folder may be made |

---

## 3. The sweep of the features

| Feature | What it does | How it was shown | Result |
|---|---|---|---|
| **The editor starts** | the core, the window and the page come up | the log of the release on windows and of the image in the container | works |
| **The page of the editor** | the workbench of Lit, the editor of CodeMirror | the page is loaded, the bridge of the page installs its proxies, the log has no error of the page | works |
| **The extension host** | the real host of node, started by the core, no shell anywhere | the log: *Extension Host connected*, *reported ready*, *Sent extension host init data* | works |
| **The handshake of the host** | the four steps: the data of the start, the configuration, the workspace, the waking up | the log: *Configuration initialised*, *Workspace initialised*, *Startup activation requested* | works |
| **An extension is installed** | the archive is unpacked into the folder of the extensions, the host is told about it | `ExtensionInstallE2ETest`: the extension wrote its own file when it was woken up | works |
| **The words of an extension** | the language of the user is used for the words of the interface | `ExtensionNlsTest` | works |
| **The themes** | the built-in ones, the ones of the extensions, the chains of `include`, the mapping to the colours of the page | `ThemeServiceTest` | works |
| **The icons of a theme** | the icons of the kinds of files and of the folders | `ThemeServiceTest` | works |
| **The choice of the theme survives a restart** | the choice is written in the settings of the user, not in a cache | `ThemeSettingsTest` | works |
| **The terminal** | a real shell, the words of the user, the folder that is open | `TerminalProcessTest` on both systems | works |
| **The keys of the terminal carry any letter** | the keystrokes are written into bytes of UTF-8 before they are carried as base64, so a letter outside Latin-1 reaches the shell | the source of `vrutti-terminal.ts`, and the check of `scripts/test_page_safety.js` | works |
| **The terminal takes the colours of the theme** | the palette of the theme is worked out in the core and given to the page; the terminal is drawn in it | `TerminalPaletteTest`, and the terminal of the editor on windows | works |
| **The shell of the terminal writes its colours on windows** | the shell is a real console of windows and its escape codes come through the pipe of the terminal | `TerminalProcessTest` (the check of the colours) | works |
| **The panel** | the buttons of the panel, the panel that takes the room | the page is built and the panel has its own buttons; the button of the panel sends `maximize-panel` and the page changes the class of the panel | works (by the code and the build, not by a click in this round) |
| **The search** | the files and the words of the folder, with `ripgrep` | `SearchPluginTest` | works |
| **The files** | read, write, create, delete, rename, the paths that stay inside the folder | `ExthostFileSystemTest`, `CoreHardeningTest` | works |
| **The paths the page may reach** | a path that comes from the page is resolved inside a root that the editor owns: the folder that is open, the folder of the extensions, the file that the user has opened. A path outside every root is refused, and the refusal says nothing. | `PathPolicyTest` | works |
| **The page does not inherit the origin of the editor** | the view of an extension runs in a frame with no origin of the page and with a policy of its own: no network, no frames, no objects | `WebviewServiceTest`, and the source of `vrutti-webview.ts` | works |
| **The documents** | open, change, save | `MainThreadDocumentsTest` | works |
| **The bridge** | the frames, the deadlines, the cancel, the peer that goes away | `BridgeProtocolTest`, `IpcFuzzTest` | works |
| **A feature that is not there** | the answer is the default of the type of the caller, never an error | `ProtocolFallbackTest` | works |
| **The views of the extensions** | an extension shows a view of its own | `WebviewServiceTest` | works |
| **The state of the workspace** | the folder that is open, its name, closing it | `WorkspaceStateTest` | works |
| **The source control** | the page may ask git, and only git | the binding of the window refuses any other program; the bar of the state now reads the answer of git the right way | works |
| **The editor in a container** | the whole editor in one image, with a screen | the image builds, the editor starts in it, the host of the extensions shakes hands | works |
---

## 4. The edge cases that were looked at

| Case | What happens | Result |
|---|---|---|
| **No folder is open** | the page says that no folder is opened; the search says that there is no folder to search in; the shell of the terminal starts in the root of the disk | works |
| **A folder is open** | the shell of the terminal starts in that folder, even when the page has not heard of it yet | works |
| **The extension host is not there** | the core says that the host is not there, the editor keeps running, no extension is loaded | works, nothing is faked |
| **The bundle of the host is not in the build** | the build of the image says it, and the editor says it too | works |
| **A peer that goes away in the middle of a frame** | the connection is dropped on purpose, the frame is not handed to a handler | works |
| **A frame that never ends** | the connection is dropped, the core does not wait for ever | works |
| **A frame that is too long** | the connection is dropped, the limit is told | works |
| **A program that is not there** | the reason is told to the caller, nothing is made up | works |
| **A program that takes too long** | it is stopped, the reason is told | works |
| **A folder whose name holds the letters of a shell** | the name is never put into a command of a shell; the search still works | works |
| **An extension that asks for a newer host** | it is installed with a warning, and it is not started | works |
| **An extension that is removed** | its theme and its icons are taken away with it, and the built-in ones are used again | works |
| **A theme file that cannot be parsed** | the built-in theme is used, the editor says which one | works |
| **A theme whose chain of `include` is broken** | the chain is resolved, the colours are mapped | works |
| **A theme that names no colour for the terminal** | the palette is worked out from the colours of the editor; every colour of the terminal can be read against the background | works |
| **The console of the terminal is full** | the console breaks the line where it is full, so the answer of the shell arrives in two pieces. The test of the colours waits for the escape of the red, which only the answer can hold, and finds the word after it. | works |
| **A tree of folders with a name of a shell** | the path that is built stays inside the folder | works |
| **The editor is started from another folder** | the page, the themes and the plugins are found by the place of the program | works |
| **Two editors at the same time** | the name of the pipe of the host has the number of the process in it, so they never share it | works |
| **The container has no screen of the host** | the entry point of the container makes a virtual screen and waits for the socket of it; the editor starts by itself and its log is on the terminal of the container | works |
| **The signal of readiness of the screen is lost** | `xvfb-run` waits for Xvfb to say that it is ready with a signal, and the signal is sometimes lost: the screen comes up, the editor is never started, and the container says nothing. The entry point starts Xvfb itself and waits for the socket of it, so there is no signal to lose. | fixed |
| **The screen of the host is named `X0` and not `0`** | the socket of a screen is named with an `X` in front of the number of it. The entry point looked for `/tmp/.X11-unix/0`, which is never there, so the path of the screen of the host could never be taken. | fixed |

---

## 5. What is still open

These are the honest limits. None of them is a failure of the build; they
are the places where the editor is less than it wants to be.

| | |
|---|---|
| **The page has no suite of its own** | the panel that takes the room, the buttons of the terminal, the graph of git and the rest of the page are checked by the build and by reading the code, not by a suite of the tests. The safety of the page has 103 checks of its own (`scripts/test_page_safety.js`), but they run in node and not with the suites of the core. |
| **The answers of thirty calls of the protocol do not come back** | the core carries the commands, the configuration and the state of the terminal to the page, and tells the host that the call succeeded whatever the page does with it. The pickers are the exception: their answer comes back, because the user has to be asked first. |
| **The methods of the protocol that the core does not answer** | 100 of 516 are answered by the core. The other 416 are answered with the default of their type, which is the rule of the editor: a feature that is not there is never an error. The backlog is printed by `python scripts/audit_exthost_handlers.py`. |
| **The code of an extension no longer reaches the page** | the code of an extension is refused: it never goes into the document of the page. The style of an extension is cleaned before it is drawn (`src/ui/frontend/src/core/safe-css.ts`), and the view of an extension runs in a frame of its own with no origin of the page (`src/ui/frontend/src/components/vrutti-webview.ts`). The pictures that come from outside are cleaned as well (`src/ui/frontend/src/core/safe-svg.ts`). |
| **The window of the container** | the editor is a program with a window. Without a screen of the host the image makes a virtual one with Xvfb: the editor starts and keeps running, and nobody sees it. On windows a server of X11 (VcXsrv) has to be running to see the window. |
| **The bundle of the extension host** | it is not in the repository: it is built from the upstream tree with `npm run build:exthost`. Without it the editor runs, and no extension is loaded. The image carries the bundle, so the container does have one. |
| **The installer** | `package_release.ps1` makes the portable zip. The installer of the releases is made by `build_installer.ps1`, which needs Inno Setup; it was not made in this round. |

---

## 6. How to run it

### The trial build on windows

The folder `Vrutti_Release/` holds the whole editor:

```
Vrutti_Release/
├── vrutti.exe                  the editor
├── *.dll                       the plugins of the core
├── rg.exe                      the program of the search
└── src/
    ├── ext/                    the host of the extensions, the themes, the node
    └── ui/frontend/dist/       the page of the editor
```

```powershell
# the editor, with a folder open
.\Vrutti_Release\vrutti.exe D:\some\project

# the editor, with nothing open
.\Vrutti_Release\vrutti.exe
```

The log of the editor is on the terminal it was started from.

### The editor in a container

```bash
docker build -t vrutti-ide .

# the editor on a virtual screen; the log is on the terminal
docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace

# the editor on the screen of the host (linux)
docker run --rm -e DISPLAY="$DISPLAY" \
    -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
    -v "$PWD:/workspace" vrutti-ide /workspace

# the tests
docker run --rm vrutti-ide-tests
```

`docs/DOCKER.md` has the whole story, including the limits of the
container.

### The tests on the machine

```powershell
ctest --test-dir build --output-on-failure     # the suites
cd src/ui/frontend; npm run build              # the page of the editor

# the four checks of the generators
python scripts/generate_structure_docs.py --check
python scripts/generate_error_codes.py --check
python scripts/generate_proxy_ids.py --check
python scripts/generate_exthost_fallbacks.py --check

# what the core answers of the protocol
python scripts/audit_exthost_handlers.py

# an extension in the real host
node scripts/test_exthost_activation.js
```

### The same on linux

The image holds the editor of linux and the suites of the core:

```bash
# the suites
docker build --target tests -t vrutti-ide-tests .
docker run --rm vrutti-ide-tests

# the editor itself
docker build -t vrutti-ide .
docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace
```
