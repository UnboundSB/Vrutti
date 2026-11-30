# Vrutti IDE — src/ext/builtin-themes/ TODO

**Scope:** `vrutti_ide/src/ext/builtin-themes/` only. Parent `vrutti/` never touched.

## Purpose
The themes that ship with the editor. Four of them: two dark, two light.

## Files
| File | What it does | State |
|------|--------------|-------|
| `default-dark.json` | The dark theme, in the format of the reference editor | Real |
| `default-light.json` | The light theme, in the format of the reference editor | Real |
| `vrutti-glass-dark.json` | The glass dark theme, in the format of CSS variables | Real |
| `vrutti-glass-light.json` | The glass light theme, in the format of CSS variables | Real |
| `package.json` | The manifest that contributes the four themes | Real |

## What works
- The themes are found by the core, in `src/core/plugins/ThemeService.cpp`,
  which reads this `package.json` and then the theme that is named by it.
- The chosen theme is put on the page as `--vrutti-*` variables by
  `ThemeBridge.ts`, and the terminal takes its colours from the same set.
- A theme may name a file of its own package -- an include, or a colour
  file -- but not a file outside of it. The core refuses the others.

## Tasks (Priority Order)

- [x] **THM1.** The dark theme. `default-dark.json` exists and the manifest
      contributes it as "vrutti default dark".
- [x] **THM2.** The light theme. `default-light.json` exists and the
      manifest contributes it as "vrutti default light".
- [ ] **THM3.** The pastel theme. It was promised and it was never written;
      the only mention of it in the whole tree is this line.
- [ ] **THM4.** Bring the two glass themes into the format of the reference
      editor. `default-dark.json` and `default-light.json` carry the colour
      names and the colours of the tokens, and an extension that asks for
      `workbench.color.*` finds them. The glass themes carry only the
      `--vrutti-*` variables, so an extension that asks the core for a
      colour finds nothing.
- [ ] **THM5.** Give the glass themes their `tokenColors`. The editor draws
      the text of the user with the colours of the tokens of the theme, and
      the glass themes have none, so their text is drawn in one colour.
- [ ] **THM6.** Give the default dark theme a foreground for the terminal
      and the sixteen colours of the terminal. It has `terminal.background`
      and nothing else, so the palette of the terminal is worked out from the
      colours of the editor. That works, and it is a guess; a theme should be
      able to say the colour of its terminal.
- [ ] **THM7.** Name the themes in the manifest the way the reference editor
      names them, so that a theme of the user that expects a name finds the
      one it wants.

## Related
- `src/core/theme/TODO.md` — the palette of the terminal and the themes
- `src/core/plugins/ThemeService.cpp` — finds the themes and reads them
- `src/ui/frontend/src/ThemeBridge.ts` — puts the colours on the page
- `src/tests/integration/ThemeServiceTest.cpp` — the proof
