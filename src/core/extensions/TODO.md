# Vrutti IDE — src/core/extensions/ TODO

**Scope:** `vrutti_ide/src/core/extensions/` only. Parent `vrutti/` never touched.

## Purpose
The extensions of the user: the ones that are installed, the ones that are
turned off, and the ones that ship with the editor. This service is the one
place that knows what is installed, so that the list the page shows and the
list the extension host gets can never drift apart.

## Files
| File | What it does | State |
|------|--------------|-------|
| `ExtensionService.h/.cpp` | Install, remove, turn on and off, and list the extensions | Real, tested |
| `ExtensionNls.h/.cpp` | The translated words of the manifests of the extensions | Real, tested |

## What works
- A `.vsix` is checked before anything is written: it has to hold a manifest,
  the manifest has to name the extension, and the version it asks for has to
  be one the host can run.
- The archive is read by `src/core/utils/ZipArchive.cpp`, which refuses a
  file that wants to leave the folder of the extension, a file that expands
  too much, and a file whose checksum does not match.
- The extension is unpacked into a folder of its own, and the folders of the
  older versions of the same extension are removed.
- The list is made of the disk and not only of the metadata file: a folder
  that was put there by hand holds an extension that is installed.
- An extension that asks for a version of the host that this editor does not
  have is installed anyway, with a warning. The host is the real one, and the
  extension may well work.
- The entry point of an extension has to be a file of the extension.
- The version range is read the way it is written: `^`, `~`, `>`, `>=`, `<`,
  `<=`, `=`, `*`, a space between two parts, `||` between two alternatives.

## Tasks (Priority Order)

- [ ] **EXT1.** Tell the host about an extension that is installed while the
      editor is running. The host is told the list at the start-up; an
      extension that is installed afterwards is not there until the editor is
      started again. The service has to carry the change to the host with
      `ExtHostExtensionService.$deltaExtensions`.
- [ ] **EXT2.** Say why an extension is woken up. The host does not wake an
      extension by itself when it hears about it: the caller says which event
      woke it up. The core has to follow the change with
      `ExtHostExtensionService.$activate` and the reason of the upstream
      `ExtensionActivationReason` -- an event that already happened, the star
      (`*`), or the end of the start-up (`onStartupFinished`).
- [ ] **EXT3.** Install from an address and not only from a file. The page
      can ask for an extension by its address; the service reads a `.vsix`
      from a file.
- [ ] **EXT4.** Tell the page when an extension is installed or removed.
      Today the page asks, and the answer comes when the page asks again.
- [ ] **EXT5.** Give the extensions of the user their own copy of the words
      of the manifest. The translated words are read by `ExtensionNls`, and
      the list that reaches the page does not carry them.

## Related
- `src/core/utils/ZipArchive.cpp` — the reader of the archive
- `src/core/ipc/TODO.md` — the calls of the host about the extensions
- `src/ext/TODO.md` — the extension host itself
- `src/tests/integration/ExtensionInstallE2ETest.cpp` — the proof
