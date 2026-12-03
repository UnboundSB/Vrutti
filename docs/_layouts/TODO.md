# Vrutti IDE — docs/_layouts/ TODO

**Scope:** `vrutti_ide/docs/_layouts/` only. Parent `vrutti/` never touched.

## Purpose
The frame of the pages of the documents: the one template that every document of the site is put into.

## Files
| File | What it does | State |
|------|--------------|-------|
| `doc.html` | The frame of the documents: the head, the navigation, the crumb that points at the source and the foot | Real |

## What works
- The frame is one file, and every document of the site is put into it.
  The document itself stays plain markdown, and the site is built from it
  by the pages of GitHub.
- The frame loads nothing from outside the repository. The only thing it
  takes from elsewhere is the icon of the editor.
- The folder starts with an underscore, so the pages of GitHub keep it out
  of the published site.

## Tasks (Priority Order)

- [ ] **LYT1.** Put the navigation of the documents in the frame itself, so
      that a new section of the site is one line of the frame and not one
      line of every document.
- [ ] **LYT2.** Give the frame the table of the contents of the document,
      built from the headings of the markdown.
- [ ] **LYT3.** Print the date of the last change of the document, so that
      the reader knows how fresh the words are.

## Related
- `docs/index.html` — the site itself
- `docs/assets/TODO.md` — the style and the script of the site
- `docs/TODO.md` — the documents of the editor
