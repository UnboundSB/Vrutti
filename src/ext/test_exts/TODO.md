# Vrutti IDE — src/ext/test_exts/ TODO

**Scope:** `vrutti_ide/src/ext/test_exts/` only. Parent `vrutti/` never touched.

## Purpose
The extensions that the tests use. Three real ones and one little one of our
own.

## Files
| Extension | What it is | State |
|-----------|------------|-------|
| `vrutti-hello/` | A small extension of our own that says hello | Real, used |
| `gitlens/` | The extension of the history of git | Third party |
| `prettier-vscode/` | The extension of the formatter | Third party |
| `vscode-eslint/` | The extension of the linter | Third party |

## What works
- `vrutti-hello` is the extension that `scripts/test_exthost_activation.js`
  installs and wakes up in the real host. The extension runs, and it makes no
  error.
- `ExtensionInstallE2ETest.cpp` writes a `.vsix` of its own, installs it
  with the core, and sees it run in the real host.

## Tasks (Priority Order)

- [ ] **TEX1.** Run the three real extensions in the real host and write
      down what happens. They are the ones that matter: they use the parts
      of the API that an ordinary extension uses -- the commands, the views,
      the languages, the webviews -- and every one of those is a shape that
      the core does not answer yet. The list of the answers is in
      `src/core/ipc/TODO.md`.
- [ ] **TEX2.** Check that the contributions of an extension reach the
      registry of the page. The views and the commands of an extension are
      told to the page by the core; the page has to put them in
      `src/ui/frontend/src/core/Registry.ts`.
- [ ] **TEX3.** Write down the parts of the `vscode` API that each of the
      three uses. The old plan was to shim those parts; the plan is closed,
      but the list is still worth having: it says which shapes of the
      protocol have to be answered first.
- [ ] **TEX4.** Add an extension that brings a language server, and one that
      brings a debug adapter. The two paths -- `MainThreadLanguageFeatures`
      and `MainThreadDebugService` -- are the biggest that are missing, and
      the only way to know what they have to answer is to watch an extension
      that needs them.
- [ ] **TEX5.** Add an extension that brings a theme, and one that brings a
      view, so that the paths of the themes and of the views are covered.
- [ ] **TEX6.** Say where these extensions came from and under what licence
      they are here. They are the extensions of other people, shipped in the
      tree of the editor.

## Related
- `src/ext/TODO.md` — the host that runs them
- `src/core/ipc/TODO.md` — the shapes that the core does not answer yet
- `docs/EXTENSION_COMPATIBILITY.md` — the mandate and the gap
- `src/tests/integration/ExtensionInstallE2ETest.cpp` — the end to end proof
