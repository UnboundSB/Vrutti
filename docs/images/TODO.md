# Vrutti IDE — docs/images/ TODO

**Scope:** `vrutti_ide/docs/images/` only. Parent `vrutti/` never touched.

## Purpose
The artwork of the editor: the banner, the picture of the workbench and the
diagrams that the readme shows. Everything here is drawn by hand as vector
art, so the writing stays sharp at any size and the files stay small.

## Files
| File | What it does | State |
|------|--------------|-------|
| `hero.svg` | The banner at the top of the readme | Real |
| `editor.svg` | The picture of the workbench | Real |
| `architecture.svg` | The diagram of the architecture | Real |
| `extensions.svg` | The diagram of how an extension reaches the core | Real |

## What works
- The diagrams describe the architecture that is really there, not the one
  that is planned.
- The drawings are valid XML; a bracket in a text is escaped, so the
  rendering does not break.
- The colours are the palette of the editor: `#1a1b26`, `#1e1e1e`,
  `#23273b`, `#3b4261`, `#7aa2f7`, `#f7768e`, `#9ece6a`, `#e0af68`,
  `#c0caf5`.

## Tasks (Priority Order)

- [x] **IMG1.** The banner.
- [x] **IMG2.** The picture of the workbench.
- [x] **IMG3.** The diagram of the architecture.
- [x] **IMG4.** The diagram of the extension bridge.
- [ ] **IMG5.** Draw the terminal in the colours of the theme. The terminal
      takes its colours from the theme of the editor, and the picture of
      the workbench still shows the old colours.
- [ ] **IMG6.** Draw the other surfaces of the editor: the gallery of the
      extensions, the settings, the graph of git, the differences.
- [ ] **IMG7.** Export each drawing as a PNG, for the places that cannot
      show vector art.
- [ ] **IMG8.** Make a short loop of the banner for the page of the
      repository.

## Related
- `docs/TODO.md` — the documents
- `README.md` — where these are shown
- `src/ui/frontend/src/main.ts` — the palette of the workbench
