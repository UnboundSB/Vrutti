# Vrutti IDE — src/ui/frontend/ TODO

**Scope:** `vrutti_ide/src/ui/frontend/` only. Parent `vrutti/` never touched.

## Purpose
The page of the editor: the Lit components, the build with Vite, and the one
file that the window holds.

## Files
| File or folder | What it does | State |
|----------------|--------------|-------|
| `src/` | The components, in TypeScript | Real |
| `public/` | The page of the help and the logo | Real |
| `dist/` | The build that ships | Built |
| `dist_new/` | An older build | Stale, delete it |
| `package.json` | The dependencies: Lit, CodeMirror 6, xterm.js, Vite | Real |
| `vite.config.ts` | The build: one file, no network | Real |
| `index.html` | The page that the window holds | Real |

## What works
- The page is built into one file. `npm run build` gives an `index.html` of
  about 1.35 MB, and it does not ask for anything over the network.
- The editor is CodeMirror 6: the languages, the folding, the completion,
  the lint, the history, the minimap and the colours of the theme.
- The terminal is xterm.js, and it takes its colours from the theme of the
  editor -- the background, the foreground, the cursor, the selection and
  the sixteen colours of the terminal. The colours are worked out in the
  core and given to the page as `--vrutti-terminal-*`; the page reads them
  and gives them to xterm.js.
- The page is a real workbench: the explorer, the editor, the terminal, the
  search, the source control with a graph of git, the problems, the
  extensions, the settings, the quick pick, the tree of the files, the
  debug, the output, the status bar and the menu.

## Tasks (Priority Order)

- [x] **FE1.** Decode the base64 with `TextDecoder`. `main.ts` used to use
      `decodeURIComponent(escape(atob(b64)))`; `escape` is a function of
      Netscape that was never standard, and the pair it is in throws on a
      text that is not Latin-1. `TextDecoder` is in the page already, and it
      is used now.
- [x] **FE2.** Encode the input of the terminal as UTF-8. `vrutti-terminal.ts`
      called `btoa(data)` on the text the user typed, and `btoa` throws on
      any character above U+00FF: a letter outside Latin-1 in the terminal
      could not be typed at all. The text is written into bytes of UTF-8
      first, and the bytes are what is carried as base64.
- [ ] **FE3.** Keep the settings out of `localStorage`. The page keeps the
      theme, the name of the user and the data of the icon theme in the
      storage of the browser. The core has the settings; the page has to ask
      the core and not keep a second copy.
- [x] **FE4.** Put the extensions of the user in a frame of their own. The
      style of an extension used to go into the document of the page with
      `style.innerHTML`, and the code used to go in with
      `script.innerHTML`. The page also read a stylesheet from the disk of
      the reference editor and put it in the document of the page. Now the
      code of an extension is refused, the style is cleaned before it is
      drawn, the stylesheet from the disk is gone, and the view of an
      extension runs in a frame with no origin of the page.
- [x] **FE5.** Take the pictures of the extensions out of the page with
      `unsafeHTML`. The search did it twice: it put the picture of a file
      into the page without a word of checking. It cleans them now with
      `sanitizeSvg`, the same rule that the source control already had.
- [ ] **FE6.** Give the page a test runner of its own. `vitest` would give
      the page the same kind of proof that the core has. There is none
      today.
- [ ] **FE7.** Build the page in the build of the editor. The build of the
      page is a separate command; the build of the editor has to call it, or
      a release can be made with a page of the last month.
- [ ] **FE8.** Delete `dist_new/`. It is an older build that nothing uses.
- [ ] **FE9.** Keep the theme of the page and the theme of the core in step.
      The page applies the colours that the core sends, and it also keeps a
      copy of them in `localStorage` and puts it back when the core has not
      answered yet. Two truths.

## Related
- `src/ui/frontend/src/TODO.md` — the source of the page
- `src/ui/frontend/src/components/TODO.md` — the components
- `src/ui/compositor/TODO.md` — the window that holds the page
- `src/core/theme/TODO.md` — the colours of the theme
