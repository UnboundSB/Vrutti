# Vrutti IDE — scripts/ TODO

**Scope:** `vrutti_ide/scripts/` only. Parent `vrutti/` never touched.

## Purpose
The generators, the checks and the tests that stand beside the code.

## Files

### The generators
| File | What it does | State |
|------|--------------|-------|
| `generate_structure_docs.py` | Writes the `structure.md` and the `TODO.md` of every folder | Real |
| `generate_error_codes.py` | Writes the mirror of the error codes for Node.js | Real |
| `generate_proxy_ids.py` | Writes the numbers of the shapes of the protocol | Real |
| `generate_exthost_fallbacks.py` | Writes the safe answer of every call | Real |

### The checks and the tests
| File | What it does | State |
|------|--------------|-------|
| `audit_exthost_handlers.py` | Counts what the core answers of the upstream protocol | Real |
| `build_exthost.js` | Bundles the entry point of the host with esbuild | Real |
| `check_docs_site.js` | Checks the shape of the site of the editor | Real |
| `count_checks.js` | Counts the checks of every suite, one by one | Real |
| `shoot_site.py` | Cuts a long picture of the site into the pieces that are read one by one | Real |
| `test_exthost_activation.js` | Activates an extension in the real host | Real |
| `test_exthost_handshake.js` | The handshake of the host against the real core | Real |
| `test_exthost_quick_pick.js` | An extension asks the user a question through the real host | Real |
| `lib/` | The helpers of the three tests | Real |

## What works
- Every generator can be asked whether its output is in step with its
  source, and says so without writing anything:

```
python scripts/generate_error_codes.py --check     # 89 codes
python scripts/generate_proxy_ids.py --check        # 168 ids
python scripts/generate_exthost_fallbacks.py --check # 516 entries
python scripts/generate_structure_docs.py --check   # 61 folders
```

- The four checks are in `package.json`, so `npm run check:errors` and the
  three others are one command each.
- The shape of the site of the editor is checked by one more script:

```
node scripts/check_docs_site.js
```

It looks at the tags, at the links that stay inside the site, at the anchors
of the home page, at the style and the script, and at the frame of the
documents.
- The audit prints the backlog of the protocol:

```
python scripts/audit_exthost_handlers.py
```

It says that of the 516 calls of the upstream protocol, 100 are answered and
416 are not.

- The activation test runs a real extension in the real extension host and
  says whether it woke up and whether it made an error.
- The quick pick test runs a real extension in the real extension host, lets
  it ask the user a question, and says whether the answer of the user
  reached the extension.

## Tasks (Priority Order)

- [ ] **SCR1.** Move the scripts of the root into this folder. The root
      holds `build_installer.ps1`, `package_release.ps1`, `test_install.ps1`,
      `gen_docs.ps1`, `update_structures.js` and `fetch-icons.js`.
- [ ] **SCR2.** Make one command that builds everything: the core, the page,
      the bundle of the host, and then the checks. Today the build of the
      page is a separate command and the release can be made with a page of
      the last month.
- [ ] **SCR3.** Make one command that runs everything: the 23 suites of the
      core, the three tests of the host, the four checks of the generators,
      the check of the shape of the site and the checks of the safety of the
      page.
- [x] **SCR4.** Check that no path is written down in the source. The page
      used to read a stylesheet from the disk of the reference editor, at
      `d:/vrutti/out/vs/workbench/workbench.desktop.main.css`; the path is
      gone, and `scripts/test_page_safety.js` fails if one comes back.
- [ ] **SCR5.** Check that no shell is used in the C++. There is no `_popen`
      and no `system()` left; the source control was the last one. A check
      keeps it that way.
- [ ] **SCR6.** Write the release script that the old TODO promised:
      `build-core.ps1`, `build-frontend.ps1`, `release.ps1`, `version.ps1`
      and `clean.ps1`.
- [ ] **SCR7.** Say what `gen_docs.ps1` does now that the generator of the
      structure writes the documents. The two may not be talking about the
      same thing.
- [ ] **SCR8.** Keep `__pycache__` out of the tree.

## Related
- `scripts/lib/TODO.md` — the helpers of the tests
- `docs/TODO.md` — the documents
- `src/core/ipc/TODO.md` — what the audit counts
