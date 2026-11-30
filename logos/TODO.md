# Vrutti IDE — logos/ TODO

**Scope:** `vrutti_ide/logos/` only. Parent `vrutti/` never touched.

## Purpose
The pictures of the editor: the mark, the icon of the program and the
pictures that the readme shows.

## Files
| File | What it does | State |
|------|--------------|-------|
| `logo-512x512.png` | The mark of the editor | Real |
| `icon.ico` | The icon of the program on windows | Real |
| `favicon-16x16.png` | The little picture of the page | Real |
| `favicon-32x32.png` | The picture of the page | Real |

## What works
- The icon of the program is the one in `src/app/vrutti_app.rc`, and the
  installer uses the same one.
- The mark is the same one that is in the banner of the readme and in
  `src/ui/frontend/public/vrutti-logo.png`.

## Tasks (Priority Order)

- [x] **LOG1.** The list of the pictures.
- [x] **LOG2.** The icon of the program on windows.
- [x] **LOG3.** The pictures of the installer.
- [ ] **LOG4.** Draw the mark in vector art. Every picture here is a raster
      picture, so it is not sharp at every size and it cannot be given a
      colour that fits the theme. The banner of the readme is already drawn
      as vector art, with the mark in it.
- [ ] **LOG5.** Make the small sizes of the mark by hand. A picture that is
      made by making a large one smaller is not readable at sixteen
      pixels.
- [ ] **LOG6.** Say under what licence the pictures are.

## Related
- `src/app/vrutti_app.rc` — the resources of the program
- `installer/TODO.md` — the installer
- `docs/images/TODO.md` — the artwork of the readme
