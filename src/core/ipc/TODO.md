# Vrutti IDE — src/core/ipc/ TODO

**Scope:** `vrutti_ide/src/core/ipc/` only. Parent `vrutti/` never touched.

## Purpose
The transport and the protocol that connect the C++ core to the Node.js
Extension Host. Newline-delimited JSON over a named pipe (Windows) or a Unix
domain socket. The wire format is called *VruttiJSONBridge* and is **not**
JSON-RPC 2.0.

## HARD REQUIREMENT: Extension Compatibility
The IPC protocol is the contract between the core and the Extension Host. An
extension that works in the reference editor must work in Vrutti. A call the
core cannot answer must therefore never become an error reply -- see
`docs/BACKEND_HARDENING.md`.

## Files
| File | What it does | State |
|------|--------------|-------|
| `IPCClient.cpp/.h` | The pipe transport, the decoding of the frames, the table of the calls that wait | Working |
| `VSCodeProtocol.cpp/.h` | The router for the `MainThread*` / `ExtHost*` shapes | 105 handlers |
| `QuickInputService.cpp/.h` | The pickers of the extensions: the quick pick and the box in which something is written | Working |
| `BridgeProtocol.cpp/.h` | The rules of the bridge between the page and the core | Working |
| `ExtensionHostSpawner.cpp/.h` | Starts the Node.js extension host | Working |
| `VsCodeProxyIds.generated.h` | The numeric proxy id of every shape | Generated |
| `VsCodeProxyFallbacks.generated.h` | The benign answer of every call | Generated |

## The contract
* Every inbound request is answered. An unanswered request wedges the calling
  extension inside `await` forever.
* A call **without** an implementation is answered with the benign default of
  its declared return type (`null`, `""`, `0`, `false`, `[]`), never with an
  error. The extension host turns an error into a rejected promise, and the
  calls that are not awaited turn that into an unhandled rejection, which the
  host reports as an extension error.
* An error reply means "the call you made is broken", not "I do not have that
  feature".

## The frame that is written while the host is on its way
The peer connects and the frame is written before the thread that listens has
accepted the connection: the frame would be lost, and the call would fail
with "the extension host is not connected" while the host was right there.
The socket of the systems of the family of linux made this window wider than
the pipe of windows, and the suite of the installation of an extension failed
now and then with it.

The frame therefore waits a little for the peer -- half a second -- before it
is given up on, and the connection is published under the lock of the pipe so
that the frame and the connection cannot disagree. The wait is short: a peer
that is not there at all must not hold the caller up, and the suite of the
hostile input checks that a call without a host is given up on at once.

## How the audit counts
The audit counts a method as handled when a handler is registered for it. A
handler that only answers with the default of the return type is a
**placeholder**: the call is answered, but the feature is not there. The
number the audit prints is therefore the number of *answered* calls, not the
number of *implemented* features. The placeholders are the real backlog, and
they are the ones that are worked through shape by shape.

## Where the contract stands today

```
python scripts/audit_exthost_handlers.py
```

```
[audit] upstream shapes: 87
[audit] upstream methods: 516
[audit] handled by Vrutti: 105
[audit] missing: 411
```

Of the 105 that are answered, **29 do the work**, **34 carry the call to the
page** and **42 answer with a fixed value**.

| | Shapes | Methods | What they do |
|---|--------|---------|--------------|
| The work is done in the core | 4 | 24 | `MainThreadDocuments` (3), `MainThreadFileSystem` (12), `MainThreadWebviewViews` (6), `MainThreadWebviews` (3) |
| The work is carried to the page | 6 | 34 | `MainThreadCommands` (5), `MainThreadConfiguration` (2), `MainThreadQuickOpen` (4), `MainThreadTerminalService` (19), `MainThreadStatusBar` (2), `MainThreadWorkspace.$save` and `$saveAll` (2) |
| The answer is fixed | 8 | 42 | `MainThreadClipboard` (2), `MainThreadErrors` (1), `MainThreadExtensionService` (8), `MainThreadLanguageModelTools` (1), `MainThreadLogger` (6), `MainThreadMessageService` (1), `MainThreadTelemetry` (2), `MainThreadWindow` (3), `MainThreadWorkspace` (18) |

The sixty-five shapes that have **no handler at all** carry the other 404
methods. They are answered by the generated fallback table with the benign
default of their return type, so an extension does not break -- it simply
does not work.

The sixty-five shapes, with the number of methods of each:

`MainThreadAgentEditorComments` (4), `MainThreadAiEmbeddingVector` (2),
`MainThreadAiRelatedInformation` (3), `MainThreadAiSettingsSearch` (3),
`MainThreadAuthentication` (15), `MainThreadBrowserTunnelProxy` (1),
`MainThreadBrowsers` (5), `MainThreadBulkEdits` (1),
`MainThreadChatAgents2` (20), `MainThreadChatContext` (6),
`MainThreadChatDebug` (5), `MainThreadChatInputNotification` (2),
`MainThreadChatOutputRenderer` (2), `MainThreadChatQuota` (1),
`MainThreadChatSessions` (14), `MainThreadChatStatus` (2),
`MainThreadCodeMapper` (3), `MainThreadComments` (9),
`MainThreadConsole` (1), `MainThreadCustomEditors` (5),
`MainThreadDebugService` (21),
`MainThreadDecorations` (3), `MainThreadDiagnostics` (2),
`MainThreadDialogs` (2), `MainThreadDocumentContentProviders` (3),
`MainThreadDocumentDiff` (1), `MainThreadDownloadService` (1),
`MainThreadEditorInsets` (5), `MainThreadEditorTabs` (3),
`MainThreadEmbeddings` (3), `MainThreadFileSystemEventService` (2),
`MainThreadGitExtension` (1),
`MainThreadLabelService` (2), `MainThreadLanguageFeatures` (47),
`MainThreadLanguageModels` (12), `MainThreadLanguages` (5),
`MainThreadLocalization` (2), `MainThreadManagedSockets` (5),
`MainThreadMcp` (10),
`MainThreadNotebook` (5), `MainThreadNotebookDocuments` (3),
`MainThreadNotebookEditors` (3), `MainThreadNotebookKernels` (18),
`MainThreadNotebookRenderers` (1),
`MainThreadPower` (7), `MainThreadProfileContentHandlers` (2),
`MainThreadProgress` (3), `MainThreadQuickDiff` (4),
`MainThreadSCM` (17), `MainThreadSearch` (8),
`MainThreadSecretState` (4), `MainThreadShare` (2),
`MainThreadSpeech` (5), `MainThreadStorage` (3), `MainThreadTask` (10),
`MainThreadTerminalShellIntegration` (1), `MainThreadTesting` (21),
`MainThreadTextEditors` (13),
`MainThreadTimeline` (3), `MainThreadTreeViews` (9),
`MainThreadTunnelService` (11), `MainThreadUriOpeners` (2),
`MainThreadUrls` (3), `MainThreadWebviewPanels` (7).

Four more shapes of the upstream registry carry no method at all:
`MainThreadDataChannels`, `MainThreadInteractive`, `MainThreadMeteredConnection`
and `MainThreadTheming`. There is nothing to answer, so they are not on the
list.

## The pickers of the extensions
The extension host asks the core to show something to the user and waits for
the answer:

| The call of the extension | The call of the protocol |
|---------------------------|--------------------------|
| `vscode.window.showQuickPick(items)` | `MainThreadQuickOpen.$show`, then `$setItems` |
| `vscode.window.showInputBox(options)` | `MainThreadQuickOpen.$input` |

The core cannot show them itself -- the page of the editor is what the user
sees -- so the core asks the page and waits for the answer of the page. The
service is in `src/core/ipc/QuickInputService.cpp`.

The two sides speak in two numbers. The *instance* is the number the host gave
to the picker; the host uses it in the calls that follow, so the core keeps
it. The *session* is the number the core gave to the page; the page uses it
when it answers. The two counters of the host are apart -- the picker of
`showQuickPick` and the picker of `createQuickPick` have counters of their
own -- so the core keeps the two kinds apart as well.

The answer of a picker that was closed is `undefined` and not `null`: the
host tells the two apart, and an extension that asked the user a question
expects `undefined` when the user chose nothing. The frame of the reply
therefore carries no result at all (`IPCClient::sendReplyUndefined`).

A picker that nobody answers is given up on after five minutes: a page that
never answers -- a message that was lost, a page that was closed -- would
leave the extension waiting for ever.

| Test | What it proves |
|------|----------------|
| `QuickInputTest` | The core asks the page, waits for the user and gives the answer to the host. The test plays both parts over the real pipe. |
| `scripts/test_exthost_quick_pick.js` | A real extension in the real host asks the user a question, and the answer reaches the extension. |

## The extensions
The extensions are installed by the service of the core, in
`src/core/extensions/ExtensionService.cpp`. The service is the only place
that knows what is installed, so the list the user interface shows and the
list the extension host gets can never drift apart.

The host keeps a registry of the extensions it knows. When the list is only
sent at the start-up, an extension that is installed afterwards is not there
until the editor is started again. The service therefore tells the host about
every change through `ExtHostExtensionService.$deltaExtensions`, the call of
the upstream protocol that carries the extensions that were added and the ones
that were removed.

The host does not wake an extension up by itself when it hears about it: the
caller says which event woke it up. The core therefore follows the delta with
`ExtHostExtensionService.$activate`, with the reason of the upstream
`ExtensionActivationReason`. The rule for the reason is the one of the
upstream workbench: an event that already happened, the star (`*`), or the end
of the start-up (`onStartupFinished`).

| Command | What it does |
|---------|--------------|
| `extensions/install` | Installs a `.vsix` from a file or from an address. |
| `extensions/uninstall` | Removes an extension. |
| `extensions/enable`, `extensions/disable` | Turns an extension on or off. |
| `extensions/request_installed` | Publishes the list of the extensions. |

The archive of an extension is read by the reader of the core, in
`src/core/utils/ZipArchive.cpp`. The reader refuses a file that wants to
leave the folder of the extension, a file that expands too much, and a file
whose checksum does not match.

| Test | What it proves |
|------|----------------|
| `ExtensionInstallerTest` | The archive is read safely and the manifest is checked. |
| `ExtensionInstallProtocolTest` | The host is told about the extension that was installed. |
| `ExtensionInstallE2ETest` | A real extension, installed by the core, runs in the real extension host. |

## Tasks (Priority Order — the backend hardening plan)
- [x] **P0.1.** Answer a call without an implementation with the default of
      its return type. The table is generated from the upstream signatures by
      `scripts/generate_exthost_fallbacks.py`, so it cannot drift.
- [x] **P0.2.** Know the gap. `scripts/audit_exthost_handlers.py` compares the
      upstream protocol with the registered handlers and prints the backlog.
      Current state: 87 shapes, 516 methods, 105 answered, 411 missing. Of the
      105, 29 do the work, 34 carry the call to the page and 42 answer with a
      fixed value.
- [ ] **P0.3.** Implement the shapes an ordinary extension touches, in this
      order:
  - [x] `MainThreadDocuments` — opening, editing and saving the documents an
        extension works on. The text of a document lives in the core, in
        `src/core/editor/DocumentStore.cpp`. The extension host keeps its own
        mirror of a document, and the mirror is fed by the delta of
        `ExtHostDocumentsAndEditors.$acceptDocumentsAndEditorsDelta`. The
        delta is sent *before* the call is answered, because the host
        resolves `workspace.openTextDocument()` only when the document is in
        its mirror. Proven by `MainThreadDocumentsTest`.
  - [x] `MainThreadFileSystem` — reading and writing files. The file service
        lives in `src/core/fs/FileService.cpp`; the twelve file operations are
        answered by the router, and the provider calls are forwarded to the
        extension host when an extension registered a provider for the scheme.
  - [x] `MainThreadWebviewViews` and `MainThreadWebviews` — the views of the
        extensions. The service lives in `src/core/webviews/WebviewService.cpp`
        and is proven by `WebviewServiceTest`.
  - [ ] `MainThreadTextEditors` — the visible state of an editor: the
        selections, the visible ranges, the editor that is in front.
  - [ ] `MainThreadLanguages` — diagnostics and the language of a document.
  - [ ] `MainThreadLanguageFeatures` — completion, hover, signature providers.
        Forty-seven methods, the largest shape that is not there.
  - [ ] `MainThreadTerminal` — terminal creation and shell integration. The
        nineteen methods of `MainThreadTerminalService` carry the call to the
        page, and the page makes the shell with the bridge of the compositor
        and not through the extension host.
  - [ ] `MainThreadTask` — task providers and execution.
  - [x] `MainThreadQuickOpen` — the picker of the extensions: the quick pick
        and the box in which something is written. The core asks the page and
        waits for the answer of the user; the service is in
        `src/core/ipc/QuickInputService.cpp` and the page is in
        `src/ui/frontend/src/components/vrutti-quick-input.ts`. Proven by
        `QuickInputTest` and by `scripts/test_exthost_quick_pick.js`, which
        runs a real extension in the real host. The two methods of the picker
        that the extension owns -- `$createOrUpdate` and `$dispose`, the way
        `vscode.window.createQuickPick()` works -- are not there yet.
  - [ ] `MainThreadNotification`, `MainThreadMessageService` — progress and
        messages. The one method of `MainThreadMessageService` writes
        `window/showMessage` to the page, and the page listens for it now.
  - [ ] `MainThreadDebugService` — debug adapters. Twenty-one methods.
  - [ ] `MainThreadSearch` — file and text search providers. The search of
        the editor is real (`src/plugins/search/`), but the extension host
        cannot use it.
  - [ ] `MainThreadWebviewPanels` — the panels of the extensions, as opposed
        to the views. See `src/core/webview/TODO.md`.
  - [x] `MainThreadOutputService` — the channels of the output of the
        extensions. The words of a channel are read out of the file of the
        channel and carried to the view of the output; the suite
        `OutputChannelTest` drives it over the pipe.
  - [ ] `MainThreadConsole` — the lines that an extension writes with the
        console.
- [x] **P1.1.** Give every outbound request a timeout, so a promise that never
      settles cannot leak. The watchdog lives in `IPCClient`.
- [ ] **P1.2.** Drop the reply of a request that was cancelled. The reply of
      a call that was given up on is still written, and the host waits for an
      answer that has no use.
- [x] **P1.3.** Shut the terminal down without a deadlock. The child of the
      terminal used to take the handles of the parent with it, so the shell
      wrote its prompt to the console of the editor and not to the pipe of
      the terminal, and the wait for the shell to go away never ended. The
      child is started with its own handles and without inheriting anything
      (`src/core/terminal/TerminalProcess.cpp`), and the test of the
      terminal now stops the shell and finishes in under two seconds
      (`TerminalProcessTest.cpp`).
- [x] **P1.4.** Write the settings without blocking the caller. The writer
      runs on a thread of its own, the queue of the changes has a limit, and
      the file is written in one go and then put in place, so a reader never
      sees half of a file.
- [x] **P2.1.** Fuzz the JSON parser with random and truncated input.
      (`JsonFuzzTest.cpp`.)
- [x] **P2.2.** Reject a frame that claims a length it does not have, and a
      frame that is larger than the limit. (`IpcFuzzTest.cpp`.)
- [x] **P2.3.** Drop a malformed frame, log the error code, keep the
      connection.
- [x] **P2.4.** Wrap every handler, so an exception becomes an error reply
      instead of a crash. *(The wrapper exists; the frame limits do not.)*
- [x] **P3.1.** Bound the pending-request table and empty it when a request is
      cancelled, times out, or the peer dies. The table holds 4096 calls; a
      call that is full, that cannot be written, or that is out of time is
      given up on at once.
- [ ] **P3.2.** Unload plugins that are not used any more.
- [ ] **P3.3.** Release the buffers of a document when it is closed.
- [x] **P4.1.** Restrict the named pipe to the user that owns the session. The
      pipe is made with a security that only the user of the session and the
      system may open; the socket of the other systems belongs to the user
      alone.
- [x] **P4.2.** Validate every message of the webview bridge. A message that
      is too big is not read, the name of a method has to be a name, the
      method has to be one that the core knows, and the parameters have to
      have the shape that the core expects. The rules live in one place,
      `src/core/ipc/BridgeProtocol.cpp`, and the router obeys them.
      (`BridgeProtocolTest.cpp`.)
- [x] **P4.4.** Read the arguments of the calls of the page with the reader
      of the arguments. The reader of a message of the bridge asks for two
      things -- the name of the method and its payload -- and a call that
      gives one thing was read as nothing at all: the explorer, the creation
      of a file, the renaming, the removal of a file and the source control
      all stopped working without a word. The two readers are apart now,
      the bindings use the tested helpers, and the harness of
      `WindowBridgeTest.cpp` reads the source of the window and says so
      when a binding uses the wrong one.
- [x] **P4.5.** Ask git without a shell. The source control built a command
      for a shell (`cd /d "C:\work" && git status 2>&1`), and a shell does
      not know what a backslash in front of a quote means: the folder came
      out as `\"C:\work\"` and every question of the source control failed
      with "the filename, directory name, or volume label syntax is
      incorrect". The question is split into the program and its arguments,
      git is run without a shell, and the folder of the workspace is given
      to the program by the system itself. Only git may be run that way.
      (`ProcessRunnerTest.cpp`.)
- [ ] **P4.3.** Resolve the paths that come from an extension inside the
      workspace before they are used. The paths of the installation, of a
      theme and of an extension are resolved inside their own root; the paths
      of the workspace are not yet.
- [ ] **P4.6.** Carry the answer of a call back to the extension host. The
      thirty-four calls that are carried to the page do not all come back: the
      page does the work and the host is told that the call succeeded. The
      commands of the extensions are the clearest case -- `$executeCommand`
      writes `commands/execute` to the page and answers "success" whatever the
      page does with it. The pickers are the exception: their answer comes
      back, because the user has to be asked first.

## The hardening of the parts that hold data

The transport is only one part of the core. The parts that hold the data of
the user -- the files, the documents, the settings, the themes and the
extensions -- were walked one by one, and every hole that was found was
closed with a test.

| What was wrong | What it is now |
| -------------- | -------------- |
| The decoder of the binary payloads stopped at the first character it did not know and handed back half of the payload as if it were all of it. | The decoder refuses a text that is not valid and says so. (`Base64.h`.) |
| A name of a file of the installation could walk out of the installation with `..`. | The name has to stay inside. (`Paths.cpp`.) |
| The entry point of an extension could name a file outside of the extension. | The entry point has to be a file of the extension. (`ExtensionService.cpp`.) |
| The version range of an extension was read as the *lowest* version it accepts. | The range is read as it is written: `^`, `~`, `>`, `>=`, `<`, `<=`, `=`, `*`, a space between two parts, `||` between two alternatives. |
| A file could be read into the memory of the core without a limit. | A file that is bigger than 64 MiB is not read. (`FileService.cpp`.) |
| A rename over a folder removed the whole folder with everything in it. | A folder is never replaced by a file. |
| A folder tree was walked without a limit. | The walk has a depth and a number of entries. |
| A range of a document that was not there took the length of the text with it. | A range outside of the document changes nothing. (`PieceTable.cpp`.) |
| A document that was opened again took the text from the disk and threw the changes of the user away. | The changes that were not written are kept. (`DocumentStore.cpp`.) |
| A plugin that took the name of another one was thrown away without being shut down. | The old plugin is shut down and given back first. (`PluginLoader.cpp`.) |
| A theme could name a file outside of its own package. | The file has to be inside of the package. (`ThemeService.cpp`.) |
| A path from the page was put into a command for the shell. | The program is started without a shell. (`Window.cpp`.) |
| A worker of the window was left running when the window went away. | The workers are waited for before the window goes away. (`Window.cpp`.) |
| The page could send any method to the core, with any shape of parameters. | The page may only send a method that the core knows, and the parameters have to have the shape that the core expects. (`BridgeProtocol.cpp`.) |

The proof is in `src/tests/integration/CoreHardeningTest.cpp`.

## Related
- `docs/BACKEND_HARDENING.md` — the full plan and the verification table.
- `src/ext/protocols/TODO.md` — the shared protocol catalog.
- `src/ext/api/TODO.md` — the Node-side API shims.
- `docs/EXTENSION_COMPATIBILITY.md` — the compatibility mandate.
- `scripts/audit_exthost_handlers.py` — the missing-method report.
- `scripts/generate_exthost_fallbacks.py` — the generator of the default table.
