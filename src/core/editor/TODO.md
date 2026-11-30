# Vrutti IDE — src/core/editor/ TODO

**Scope:** `vrutti_ide/src/core/editor/` only. Parent `vrutti/` never touched.

## Purpose
The text of the documents. The core keeps it, and the page and the extension
host ask for it.

## Files
| File | What it does | State |
|------|--------------|-------|
| `PieceTable.h/.cpp` | The text as pieces of a table, with a cache of the chunks | Real |
| `DocumentStore.h/.cpp` | The documents that are open: their text, their version, their dirty mark | Real |

## What works
- The piece table holds the text without copying it: the original text and
  the changes that were made to it. A document that is opened, changed and
  saved again does not grow a copy of itself.
- The store keeps the version of a document and whether it was changed. A
  document that is opened again keeps the changes that were not written.
- A range that is outside of the document changes nothing instead of taking
  the length of the text with it.
- The store lets a document go when it is closed and not used, so that a long
  session does not hold every file of the project.

## Tasks (Priority Order)

- [ ] **ED1.** Give the piece table its history. Undo and redo are the two
      things the editor cannot do without, and the piece table has no
      history at all.
- [ ] **ED2.** Move the version and the dirty mark into the piece table. They
      are in the store today, so a piece table that is used on its own has no
      way to say what has changed.
- [ ] **ED3.** Convert a place in the text into a line and a column, and back.
      The range of a document is given in lines and columns by the extension
      host, and the core has to find the place in the text.
- [ ] **ED4.** Keep the selections in the core. The selection of the user is
      known to the page only. An extension that asks where the cursor is gets
      nothing.
- [ ] **ED5.** Find in the text. The search of the editor searches the files
      of the folder; the search of a document searches one document.
- [ ] **ED6.** Finish the delayed flush. The document sync service waits 50
      milliseconds before it writes, but the flush itself is a comment. The
      text of a document therefore reaches the extension host late, or not at
      all.
- [ ] **ED7.** Expose the content of a document. There is no `document/get`;
      the router has `$tryOpenDocument`, `$tryCreateDocument` and
      `$trySaveDocument` only.
- [ ] **ED8.** Let the store give the buffers of a document back when it is
      closed. The store can let a document go, but the piece table of a
      document that was closed is not given back until the whole store is
      gone.

## Related
- `src/core/ipc/TODO.md` — `MainThreadDocuments`
- `src/core/plugins/DocumentSyncService.cpp` — the plugin that is dead
- `src/core/fs/TODO.md` — where the text of a document comes from
