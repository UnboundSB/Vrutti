---
layout: doc
title: Backend hardening
description: The order in which the core, the IPC layer and the extension host contract are made airtight.
---

# Backend hardening plan

The backend is the native core, the IPC layer and the extension host
contract. This is the order in which it is made airtight, and why.

The rule that drives everything: **an extension that works in the reference
editor must work in Vrutti**. That means the extension host must never be
surprised by the renderer.

---

## P0 -- The extension host contract

### P0.1 Never answer a missing feature with an error

The extension host turns an error reply into a rejected promise. Most of
those calls are not awaited, so the rejection becomes an unhandled rejection,
which the host reports as an extension error. An extension that uses a
feature Vrutti does not have would look broken instead of limited.

So a call without an implementation is answered with the benign default of
its declared return type:

| Return type | Answer |
| ----------- | ------ |
| `void`, `Promise<void>` | `null` |
| `Promise<string>` | `""` |
| `Promise<number>` | `0` |
| `Promise<boolean>` | `false` |
| `Promise<Some[]>` | `[]` |
| `Promise<Some \| undefined>` | `null` |

The table is generated from the upstream protocol definition by
`scripts/generate_exthost_fallbacks.py`, so it cannot drift from the
signatures it was derived from.

An error reply is still correct when a handler exists and the operation
genuinely failed, and when the peer broke the protocol.

### P0.2 Know the gap

`scripts/audit_exthost_handlers.py` compares the upstream protocol with the
handlers Vrutti registers and prints what is missing, grouped by shape. The
current state:

```
upstream shapes:   87
upstream methods:  516
answered:          100
missing:           416
```

Of the 100 that are answered: 24 do the work in the core, 34 carry the call
to the page, and 42 answer with a fixed value.

A missing call is a missing feature, not a failure -- but it is a gap, and
the gap is the backlog.

The audit counts the handlers that answer later as well, so the number it
prints is the number that is really answered.

A handler that only answers with the default of the return type is a
**placeholder**: the call is answered, but the feature is not there. The
number above is the number of *answered* calls, not the number of
*implemented* features. The placeholders are the real backlog.

### P0.3 Implement the shapes an ordinary extension touches

Priority order, by how likely an extension is to use them:

| # | Shape | Why | State |
| - | ----- | --- | ----- |
| 1 | `MainThreadDocuments` | Opening, editing and saving the documents an extension works on. Without it no extension can do anything with a file. | done |
| 2 | `MainThreadFileSystem` | Reading and writing files. | done |
| 3 | `MainThreadWebviewViews`, `MainThreadWebviews` | The views of an extension: the words of the page, the title, the badge, the messages. | done |
| 4 | `MainThreadTextEditors` | The visible state of an editor: selections, visible ranges. | |
| 5 | `MainThreadLanguages` | Diagnostics, tokenization, the language of a document. | |
| 6 | `MainThreadLanguageFeatures` | The completion, hover and signature providers an extension registers. Forty-seven methods, the largest shape that is not there. | |
| 7 | `MainThreadTerminal` | Terminal creation and shell integration. The nineteen methods of `MainThreadTerminalService` carry the call to the page; the shell itself is made by the compositor and not through the host. | |
| 8 | `MainThreadTask` | Task providers and execution. | |
| 9 | `MainThreadQuickOpen` | The picker of the extensions: the quick pick and the box in which something is written. The four methods of `showQuickPick` and `showInputBox` are done; the two methods of the picker that the extension owns -- `createQuickPick()` -- are not. | partly |
| 10 | `MainThreadNotification`, `MainThreadMessageService` | Progress and messages. The one method of `MainThreadMessageService` writes `window/showMessage` to the page, and no code of the page listens for it. | |
| 11 | `MainThreadDebugService` | Debug adapters. Twenty-one methods. | |
| 12 | `MainThreadSearch` | File and text search providers. The search of the editor is real (`plugins/search/`), but the extension host cannot use it. | |
| 13 | `MainThreadWebviewPanels` | The panels of an extension, as opposed to the views. | |
| 14 | `MainThreadConsole` | The output channel of an extension. | |

Sixty-five shapes have no handler at all; they carry the other 404 methods and
are answered by the generated fallback table. Their names are in
`src/core/ipc/TODO.md`.

The shapes that belong to features Vrutti does not have -- chat, agents,
embeddings, browsers, authentication, notebooks -- stay on the fallback
answer. That is a deliberate, documented decision, not an oversight.

### The document contract

`MainThreadDocuments` is the first shape that has a *mirror* on the other
side of the pipe. The text of a document lives in the core, in
`src/core/editor/DocumentStore.cpp`. The extension host keeps its own mirror
of every document, and that mirror is what an extension reads. The mirror is
fed by the delta of `ExtHostDocumentsAndEditors.$acceptDocumentsAndEditorsDelta`.

Two rules make it work:

* **The delta goes first.** The host resolves `workspace.openTextDocument()`
  only when the document is in its mirror, so the call is answered *after*
  the delta was taken. That is why the document calls are answered later
  rather than on the spot.
* **The store and the mirror stay in sync.** A document that the store drops
  is reported to the host as a removed document, so the mirror never keeps a
  document that no longer exists.

---

## The installation of an extension

An extension is code of a stranger. The installation is therefore the place
where the editor is most careful.

The work is done by `src/core/extensions/ExtensionService.cpp`. The service
is the only place that knows what is installed, so the list the user
interface shows and the list the extension host gets come from the same
source and can never drift apart.

### The rules

* **The archive is read by a reader that trusts nothing.** The reader of the
  core (`src/core/utils/ZipArchive.cpp`) never trusts a size that is written
  in the archive. The content is bounded while it is produced, and the
  checksum of every file is checked when it is written.
* **A file may not leave the folder of the extension.** A name with a parent
  part (`..`), an absolute path, a drive letter or a backslash is refused,
  and the path of every file is checked again after it has been resolved.
* **A file may not expand without end.** The number of files, the size of a
  file, the size of the whole archive and the ratio between the archive and
  its content all have a limit.
* **The manifest is checked before anything is written.** The name, the
  publisher and the version have to be usable as a part of a folder name, the
  version of the host that the extension asks for has to exist, and the entry
  point of the extension has to be in the archive.
* **A refused installation leaves nothing behind.** The extension is unpacked
  into a folder of its own first. When anything goes wrong, that folder is
  removed and the old version of the extension stays as it was.
* **Nothing goes through a shell.** The address of an archive is an argument
  of a program, never a part of a command. The old installer built a command
  with the address and the name of the extension inside it, which made a
  quote in either of them a way to run a command.

### The host has to know

The extension host keeps a registry of the extensions it knows. When the list
is only sent at the start-up, an extension that is installed afterwards is
not there until the editor is started again.

Every change is therefore sent to the host through
`ExtHostExtensionService.$deltaExtensions`, the call of the upstream protocol
that carries the extensions that were added and the ones that were removed.
The shape is the upstream `IExtensionDescriptionDelta`: `versionId`,
`toRemove`, `toAdd`, `addActivationEvents`, `myToRemove` and `myToAdd`.

Knowing about an extension is not the same as running it. The host does not
wake an extension up by itself: the caller says which event woke it up. The
core therefore follows the delta with
`ExtHostExtensionService.$activate` and the upstream
`ExtensionActivationReason`. The rule for the reason is the one of the
upstream workbench: an event that already happened, the star (`*`), or the
end of the start-up (`onStartupFinished`).

The order matters. The delta has to be taken by the host before the
extension is woken up, otherwise the host does not know the extension yet and
the wake-up is answered with "unknown extension". The core therefore sends
the wake-up from the answer of the delta, never before it.

---

## P1 -- Nothing may hang

* Every request that the core sends to the extension host gets a timeout.
  A promise that never settles is a memory leak and a wedged extension.
  **Done.**
* The reply to a request that was cancelled is dropped, not delivered.
  **Not done.**
* The terminal shuts down without a deadlock. **Done:** the child of the
  terminal used to take the handles of the parent with it, so the shell
  wrote into the console of the editor and not into the pipe, and the wait
  for the shell to go away never ended. The child is started with its own
  handles and without inheriting anything; the test of the terminal stops
  the shell and finishes in under two seconds.
* The settings writer does not block the caller. **Done.**

---

## P2 -- Nothing may crash

* The JSON parser is fuzzed with random and truncated input.
* The IPC frame decoder rejects a frame that claims a length it does not
  have, and a frame that is larger than the limit.
* A malformed frame never takes the core down: the frame is dropped, the
  error code is logged, the connection continues.
* Every handler is wrapped so that an exception becomes an error reply
  instead of a crash.

---

## P3 -- Nothing may leak

* The pending request table of the IPC client is bounded and is emptied when
  a request is cancelled, times out or the peer dies.
* Plugins are unloaded when they are not used any more, so their libraries
  do not stay locked in the process.
* The buffers of the editor are released when a document is closed.

---

## P4 -- Nothing may be reached that should not be

* The named pipe is restricted to the user that owns the session. The pipe is
  made with a security that only the user of the session and the system may
  open; the socket of the other systems belongs to the user alone.
* The webview bridge validates every message before it reaches the core: a
  message that is too big is not read, the name of a method has to be a name,
  the method has to be one that the core knows, and the parameters have to
  have the shape that the core expects. The rules live in one place,
  `core/ipc/BridgeProtocol.cpp`, and the router obeys them.
* The paths that come from an extension are resolved inside the workspace
  before they are used. The paths of the installation, of a theme and of an
  extension are resolved inside their own root. The paths that come from the
  *page* are resolved inside the roots that the editor owns: the folder that
  is open, the folder of the extensions, and every file that the user has
  opened in a dialog of the system. The rules live in
  `core/fs/PathPolicy.cpp`, and the page may not name a root by itself.

---

## The hardening of the parts that hold data

The transport is only one part of the core. The parts that hold the data of
the user -- the files, the documents, the settings, the themes, the plugins
and the extensions -- were walked one by one, in three directions:

* **The safety of the data.** Can a name that comes from outside reach a file
  that it should not reach? Can a file of the user be taken away, changed or
  read without being asked for?
* **The wholeness of the data.** Can two things be half done at the same
  time? Can a file be read while it is written? Can a length be counted
  wrongly and take the memory of the editor with it?
* **The closeness of the parts.** Does one part reach into another one
  directly? Does a worker of the window outlive the window? Does a plugin
  that takes the name of another one leave the old one running?

Every hole that was found was closed, and every fix has a test.

| What was wrong | What it is now | Where |
| -------------- | -------------- | ----- |
| The decoder of the binary payloads stopped at the first character it did not know and handed back half of the payload as if it were all of it. The arithmetic was done on a signed number, which is undefined behaviour once the value does not fit. | The decoder refuses a text that is not valid and says so; the arithmetic is done on unsigned numbers. | `core/utils/Base64.h` |
| A name of a file of the installation could walk out of the installation with `..` or name a place of its own. | The name has to stay inside; the path of the installation itself is returned otherwise. | `core/utils/Paths.cpp` |
| The entry point of an extension could name a file outside of the extension, and the extension host would load it. | The entry point has to be a file of the extension, before the link is followed. | `core/extensions/ExtensionService.cpp` |
| The version range of an extension was read as the *lowest* version it accepts: `<0.5.0` and `>=1.0.0 <1.50.0` were both read as "1.0.0". | The range is read as it is written: `^`, `~`, `>`, `>=`, `<`, `<=`, `=`, `*`, a space between two parts, `||` between two alternatives. A range that cannot be read is let through. | `core/extensions/ExtensionService.cpp` |
| A file could be read into the memory of the core without a limit. | A file that is bigger than 64 MiB is not read, and the bytes of it are not kept. | `core/fs/FileService.cpp` |
| A rename over a folder removed the whole folder with everything in it. | A folder is never replaced by a file; the target stays as it was. | `core/fs/FileService.cpp` |
| A folder tree was walked without a limit, and a folder was listed without a limit. | The walk has a depth of 64 and 100 000 entries; a folder holds 100 000 entries. | `core/fs/FileService.cpp` |
| A range of a document that was not there took the length of the text with it, and a text of a length that the caller chose was made ready before it was filled. | A range outside of the document changes nothing; a text is cut at the end of the document. | `core/editor/PieceTable.cpp` |
| A document that was opened again took the text from the disk and threw the changes of the user away. | The changes that were not written are kept, and the document stays marked as changed. | `core/editor/DocumentStore.cpp` |
| A plugin that took the name of another one was thrown away without being shut down: the old plugin kept running and its memory was never given back. | The old plugin is shut down and given back first. | `core/plugins/PluginLoader.cpp` |
| A theme could name a file outside of its own package -- in the theme itself, in the file it includes, and in the path of an icon. | Every file of a theme has to be inside of the package that offers it. | `core/plugins/ThemeService.cpp` |
| The settings were written in place, so a reader could see half of a file, and the queue of the changes had no limit. | The file is written in one go and then put in place; the queue holds 64 changes; a file that is broken is never written. | `core/config/SettingsManager.cpp` |
| A path from the page was put into a command for the shell, so a quote in the path was the end of the path and the start of a command. A link could name a program of its own choosing. | The program is started without a shell; only `http`, `https` and `mailto` are opened; the output of a program is bounded and the program is stopped after two minutes. | `ui/compositor/Window.cpp` |
| A worker of the window was left running when the window went away, and it wrote into a window that was not there any more. | The workers are held by the window and are waited for before it goes away. | `ui/compositor/Window.cpp` |
| The search program was started through a shell, so the name of a folder could run a command of its own. | The program is started without a shell; every name is an argument of the program. | `plugins/search/SearchPlugin.cpp` |
| The pattern of a search was written into a file with a name that everybody knows, in the folder of the temporary files of everybody. | The file has a name of its own, is made with the flag that says that it may not exist, and belongs to the user alone. | `plugins/search/SearchPlugin.cpp` |
| A search kept every match and every file without a limit, and a replace read a file of any size into the memory. | The matches, the files and the text of the program have a limit; a file that is too big is left alone. | `plugins/search/SearchPlugin.cpp` |
| A pattern that the engine of the regular expressions refuses took the editor with it, and a file that was changed was written in place. | The failure is caught, the file is left as it was, and the new text is written into a file of its own that takes the place of the old one. | `plugins/search/SearchPlugin.cpp` |
| The memory of a document was handed out with an alignment of zero, which divides by zero, and the block that was being filled could point at a block of somewhere else. | The alignment of zero is refused, the size is checked before the sum of it is made, and the block is found by its number. | `core/memory/ArenaAllocator.cpp` |
| The page could send any method to the core, with any shape of parameters, and the core handed every unknown method over to the interface. | The page may only send a method that the core knows, and the parameters have to have the shape that the core expects. The rules live in one place and the router obeys them. | `core/ipc/BridgeProtocol.cpp` |
| The arguments of the calls of the page were read with the reader of a message of the bridge, which asks for two things. A call that gives one thing was read as nothing at all: the explorer, the creation of a file, the renaming, the removal of a file and the source control stopped working without a word. | The two readers are apart. The bindings read their arguments with the tested helpers, and a harness reads the source of the window and says so when a binding uses the wrong reader. | `core/ipc/BridgeProtocol.cpp`, `ui/compositor/Window.cpp` |
| The source control asked git through a shell: `cmd.exe /c "cd /d \"C:\work\" && git status 2>&1"`. A shell does not know what a backslash in front of a quote means, so the folder came out as `\"C:\work\"` and every question of the source control failed with "the filename, directory name, or volume label syntax is incorrect". | The question is split into the program and its arguments, git is run without a shell, and the folder of the workspace is given to the program by the system itself. Only git may be run that way. | `core/utils/ProcessRunner.cpp`, `ui/compositor/Window.cpp` |
| A program that was stopped left its children behind. The children kept the pipe of the text open, and the editor waited for a reader that was never going to come: a program that hung held the editor for a minute. | The program is put in a job of its own (a group of its own on the other systems), so that stopping it stops everything it started, and the reader is asked to stop when it is done. | `core/utils/ProcessRunner.cpp` |
| The shell of the terminal on windows took the handles of the editor with it, so it wrote its prompt and its colours into the console of the editor and not into the pipe of the terminal. The wait for the shell to go away then never ended, and the test of the terminal took 86 seconds. | The child is started with its own handles and without inheriting anything, and the handles of the pipe are not inheritable. The shell writes its prompt, its colours and its answers into the pipe, and the test finishes in under two seconds. | `core/terminal/TerminalProcess.cpp` |

The proof is in `src/tests/integration/CoreHardeningTest.cpp`.

---

## How it is verified

Twenty-three suites. 634 checks on windows, 636 in the container: a link of
a folder may be made on linux and not on windows, and two checks of it run
where it can be made. The whole run takes about twenty-six seconds.

| Check | Command |
| ----- | ------- |
| The extension contract has no unhandled failure | `python scripts/audit_exthost_handlers.py` |
| The fallback table matches the upstream signatures | `python scripts/generate_exthost_fallbacks.py --check` |
| The proxy ids match the upstream tree | `python scripts/generate_proxy_ids.py --check` |
| The error code registry is in sync | `python scripts/generate_error_codes.py --check` |
| Every folder is documented | `python scripts/generate_structure_docs.py --check` |
| The extension host activates | `node scripts/test_exthost_activation.js` |
| An extension can ask the user a question | `node scripts/test_exthost_quick_pick.js` |
| The pickers of the extensions work | `build/vrutti_quick_input_test.exe` |
| The JSON layer is correct | `build/vrutti_json_fuzz_test.exe` |
| The theme service is correct | `build/vrutti_theme_test.exe` |
| The choice of the theme is remembered | `build/vrutti_theme_settings_test.exe` |
| The terminal takes the colours of the theme | `build/vrutti_terminal_palette_test.exe` |
| The terminal is a real shell | `build/vrutti_terminal_process_test.exe` |
| The file system surface is correct | `build/vrutti_exthost_fs_test.exe` |
| The document surface is correct | `build/vrutti_documents_test.exe` |
| The folder that is open is kept | `build/vrutti_workspace_state_test.exe` |
| The installation of an extension is safe | `build/vrutti_installer_test.exe` |
| An installed extension reaches the host | `build/vrutti_install_protocol_test.exe` |
| An installed extension really runs | `build/vrutti_install_e2e_test.exe` |
| The words of an extension are found | `build/vrutti_extension_nls_test.exe` |
| The views of an extension work | `build/vrutti_webview_service_test.exe` |
| The JSON layer holds against hostile input | `build/vrutti_json_fuzz_test.exe` |
| The pipe holds against hostile input | `build/vrutti_ipc_fuzz_test.exe` |
| The parts that hold data hold against hostile input | `build/vrutti_core_hardening_test.exe` |
| The bridge of the page holds against hostile input | `build/vrutti_bridge_test.exe` |
| The calls of the page and their arguments hold | `build/vrutti_window_bridge_test.exe` |
| The search of the files of the user is safe | `build/vrutti_search_test.exe` |
| The runner of the programs and the splitter of a command line hold | `build/vrutti_process_runner_test.exe` |
| Everything at once | `ctest --test-dir build --output-on-failure` |
