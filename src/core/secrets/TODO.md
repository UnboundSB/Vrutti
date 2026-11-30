# Vrutti IDE — src/core/secrets/ TODO

**Scope:** `vrutti_ide/src/core/secrets/` only. Parent `vrutti/` never touched.

## Purpose
The keys of the extensions: the tokens of GitHub, of Azure, of a registry. The
upstream workbench keeps them in the store of the system, and never in the
settings of the user.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The upstream shape is `MainThreadSecretState`, with four methods, and it has
no handler at all. The legacy API of the extensions can ask for a secret, and
the answer is the default of the return type.

The store of the system is the right place for a secret: the credential
manager of windows and the key ring of the other systems keep it out of reach
of the rest of the machine.

## Tasks (Priority Order)

- [ ] **SEC1.** Write the service and the provider: a secret has a name, a
      value and a folder, and the folder is the name of the extension.
- [ ] **SEC2.** Use the credential manager of windows (`CredWrite`,
      `CredRead`, `CredDelete`).
- [ ] **SEC3.** Use the key ring of the other systems. The secret service of
      the desktop is the one to ask; `libsecret` is the one behind it on
      linux.
- [ ] **SEC4.** Expose the service over the IPC, as `secrets/store`,
      `secrets/get` and `secrets/delete`, and answer
      `MainThreadSecretState`.
- [ ] **SEC5.** Answer the calls of the extensions: `secrets.store`,
      `secrets.get`, `secrets.delete`.
- [ ] **SEC6.** Keep a secret out of the log and out of the crash report.
      A secret that is written to the log of the editor is a secret that is
      given away.

## Related
- `src/core/ipc/TODO.md` — `MainThreadSecretState`
- `src/core/storage/TODO.md` — the storage of the user, where a secret does
  not belong
- `src/ext/api/TODO.md` — the calls of the extensions
