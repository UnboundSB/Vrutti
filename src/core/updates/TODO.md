# Vrutti IDE — src/core/updates/ TODO

**Scope:** `vrutti_ide/src/core/updates/` only. Parent `vrutti/` never touched.

## Purpose
The finding of a newer version of the editor, and the putting of it in place.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The packaging of a release is done by the scripts of `scripts/` and by
`installer/`. Nothing in the editor ever asks whether a newer version exists,
and nothing in the editor can install one.

## Before this is written
An updater that cannot be trusted is worse than no updater. The order is
therefore the same as the order of the work:

1. the release has to be signed, or the checksum has to be published and
   checked;
2. the file has to be downloaded whole and checked before it is opened;
3. the update has to be able to give up, and to say why.

## Tasks (Priority Order)

- [ ] **UPD1.** Publish the checksum of every release next to it, so that
      the editor can tell a whole file from a broken one.
- [ ] **UPD2.** Write the service that asks whether a newer version exists.
      The versions are published with the releases.
- [ ] **UPD3.** Download the file, without going through a shell, and with
      the same rules as the rest of the core: the program is started without
      a shell, and the download has a size and a time of its own.
- [ ] **UPD4.** Check the file against the checksum before it is opened.
- [ ] **UPD5.** Install it with the installer of `installer/`, and let the
      editor stay open while it happens.
- [ ] **UPD6.** Give the user the choice. The update is offered, not made.
      The setting `update.enable` turns the check off.
- [ ] **UPD7.** Put the command in the palette of the commands: `help.checkForUpdates`.

## Related
- `installer/TODO.md` — the packaging
- `scripts/TODO.md` — the release scripts
- `src/core/utils/HttpDownload.cpp` — the download that is already written
