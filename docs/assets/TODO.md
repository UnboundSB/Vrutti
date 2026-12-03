# Vrutti IDE — docs/assets/ TODO

**Scope:** `vrutti_ide/docs/assets/` only. Parent `vrutti/` never touched.

## Purpose
The two files of the site of the editor: the style and the little script that the page uses.

## Files
| File | What it does | State |
|------|--------------|-------|
| `site.css` | The whole style of the site: the colours of the editor, the layout, the diagrams and the style of the documents | Real |
| `site.js` | The three small things the site does: the numbers count up, the bars fill, the navigation says where you are | Real |

## What works
- Nothing is loaded from anywhere else. The site is plain HTML, this style and
  this script, so it works from a disk and from the pages of GitHub, without a
  build step and without a network.
- The colours of the style are the colours of the editor: `#0f111a`, `#1a1b26`,
  `#1f2335`, `#3b4261`, `#7aa2f7`, `#bb9af7`, `#7dcfff`, `#c0caf5`.
- The movement is quiet when the reader has asked for less of it: every
  animation is switched off by `prefers-reduced-motion`.

## Tasks (Priority Order)

- [x] **AST1.** The style of the site, with the palette of the editor.
- [x] **AST2.** The small script: the numbers, the bars and the navigation.
- [x] **AST3.** The style of the documents, so that the pages of the
      repository look like the site and not like a list of words.
- [ ] **AST4.** Put the style and the script into one file that is inlined
      into the page, so that the site is one request and not three. The site
      is small enough today that it does not matter yet.
- [ ] **AST5.** Draw the icons of the site as one sprite, so that the page
      asks for one picture and not twenty.
- [ ] **AST6.** Give the site a second look on the screens of a phone. The
      layout falls into one column already, but the diagrams are still wide.

## Related
- `docs/TODO.md` — the documents of the editor
- `docs/index.html` — the site itself
- `docs/_layouts/doc.html` — the frame of the documents
