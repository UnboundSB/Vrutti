# Vrutti IDE — src/app/ TODO

**Scope:** `vrutti_ide/src/app/` only. Parent `vrutti/` never touched.

## Purpose
The door of the editor: the program that starts everything.

## Files
| File | What it does | State |
|------|--------------|-------|
| `main.cpp` | The start: the folder, the pipe, the host, the window | Real |
| `vrutti_app.rc` | The resources of the program on windows | Real |

## What works
- The pipe of the extension host is made of the number of the process, so
  that two editors that run at the same time never share the same pipe.
  It used to be one name for all of them.
- The runtime of Node.js and the script that starts the host are found from
  the folder of the program, not written down in the source.
- The host is started without a shell.
- The folder that is open is given to the editor on the command line.

## Tasks (Priority Order)

- [ ] **A1.** Take the extension host with the editor when the editor goes.
      The process of the host is started and not kept, so the host may
      stay behind when the editor is closed.
- [ ] **A2.** Take the tree of the host with it. The host starts language
      servers and debug adapters of the extensions; those have to go with
      it.
- [ ] **A3.** Open more than one folder. The command line takes one
      folder; the core holds one folder; the workbench of the reference
      editor holds a list. See `src/core/workspace/TODO.md`.
- [ ] **A4.** Have a mode that stands beside the program. When the editor is
      put in a folder and carried from one machine to another, the settings
      and the extensions have to come with it.
- [ ] **A5.** Write down what happens when the editor falls. A handler that
      writes the reason into the log before the program goes.
- [ ] **A6.** Give the program its flags. `--help` and `--version` are the
      two that are asked for the most.
- [ ] **A7.** Say what the editor does when it cannot open a window. The
      window has to fail with a code that is not zero and with a reason in
      the log.
- [ ] **A8.** Check the name of the pipe. The name is made of the number of
      the process, so it cannot be anything else today; the check is worth
      having if that ever changes.
- [ ] **A9.** Take the extension host with the editor when the editor goes
      away, and say how long the editor waits. The wait has to be short
      enough for the user and long enough for the host.

## Related
- `src/core/ipc/TODO.md` — the pipe and the host
- `src/ui/compositor/TODO.md` — the window
- `src/ext/TODO.md` — the host that is started
- `docs/EXTENSION_COMPATIBILITY.md` — the mandate of the compatibility
