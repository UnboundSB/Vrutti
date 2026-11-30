# Vrutti IDE — src/core/theme/ TODO

**Scope:** `vrutti_ide/src/core/theme/` only. Parent `vrutti/` never touched.

## Purpose
The colours of the terminal, made out of the colours of the theme that the
user has chosen.

## Files
| File | What it does | State |
|------|--------------|-------|
| `TerminalPalette.h/.cpp` | Builds the palette of the terminal out of a theme | Real, tested |

The theme service itself is a plugin: `src/core/plugins/ThemeService.cpp`.

## What the palette does
The terminal of the editor is drawn by the page, and the page needs a colour
for every part of it. The colours of the theme are the baseline:

- a theme that names the colours of the terminal is obeyed: `terminal.*` is
  read first, and the tokens of the reference editor are read as they are;
- a theme that says nothing about the terminal is taken from the editor: the
  terminal is a part of the editor, and it is drawn in the colours of the
  editor -- `editor.background`, `editor.foreground`, `editorCursor.foreground`,
  `editor.selectionBackground`;
- the sixteen colours of the escape sequences are then made out of the hues
  the world agrees on -- the red of the errors, the green of what is right,
  the yellow of the warnings -- with a lightness that the background of the
  theme can carry;
- every one of those sixteen is checked to be readable on the background of
  the theme, and is pushed away from it until it is.

The palette is handed to the page as the CSS variables
`--vrutti-terminal-bg`, `--vrutti-terminal-fg`, `--vrutti-terminal-cursor`,
`--vrutti-terminal-cursor-fg`, `--vrutti-terminal-selection`,
`--vrutti-terminal-border` and the sixteen `--vrutti-terminal-ansi-*`.

## The proof
`src/tests/integration/TerminalPaletteTest.cpp` says that a theme carries the
colours of its terminal, that a theme that names them is obeyed, that the
sixteen colours are made, that every one of them can be read on the
background, and that the bright ones are lighter than the plain ones.

## Tasks (Priority Order)

- [ ] **THM1.** Read the colours of the theme that are written as numbers.
      A theme may write its colours as `#rgb`, `#rrggbb`, `#rrggbbaa` and
      `#rrggbbaa`; it may also write them as `rgb(...)`, as a name such as
      `red`, or as a reference to another colour of the same theme. The
      parser reads the hexadecimal forms and falls back for the others.
- [ ] **THM2.** Read the colours of the theme that the theme names after
      another colour. A theme may write `"terminal.foreground":
      "editor.foreground"`, or give a colour of its own a name and use that
      name in the tokens of the terminal.
- [ ] **THM3.** Take the alpha of a theme into account. A background with an
      alpha has to be put over the background of the editor before it is
      compared with the other colours.
- [ ] **THM4.** Make the palette of the terminal reachable from the icon
      theme as well. The icon theme has its own service and its own colours,
      and the terminal does not need them; the point is that the two themes
      are loaded together.
- [ ] **THM5.** Move the theme service into this folder. It is a plugin
      today, and it is one of the plugins that is really used. See
      `src/core/plugins/TODO.md`.

## Related
- `src/core/plugins/ThemeService.cpp` — the service that reads the themes
- `src/ui/frontend/src/ThemeBridge.ts` — the page that applies the variables
- `src/ui/frontend/src/components/vrutti-terminal.ts` — the page of the terminal
- `src/core/config/ThemeSettings.h` — the setting of the theme
