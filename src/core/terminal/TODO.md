# Vrutti IDE — src/core/terminal/ TODO

**Scope:** `vrutti_ide/src/core/terminal/` only. Parent `vrutti/` never touched.

## Purpose
The shell of the user: the process it runs in, the words it writes, and the
keys it receives. On windows the shell is given a console of its own, so that
it writes its colours and its prompt the way the user expects them; on the
other systems it is given a pty.

## Files
| File | What it does | State |
|------|--------------|-------|
| `TerminalProcess.h/.cpp` | The process of the shell, the console, the threads | Real, tested |
| `ReplProcess.h/.cpp` | A process that is asked a question and answers | Real |

## What works
- The shell of windows is given a console of the pseudoconsole. It writes its
  prompt, its colours and its answers through the pipe, and the programs that
  want the whole screen have a screen.
- The child is given the console the right way. It inherits nothing of the
  editor, and the pipes of the console are not its own words. The bug this
  fixes was that the child took the standard handles of the editor, wrote
  its prompt into them, and the console stayed empty: the command that the
  user typed was written on the screen and never ran.
- The ends of the pipes that the editor keeps are not given to the child, so
  the console knows when the user is done.
- The size of the console is the size of the panel. `ResizePseudoConsole` is
  called when the panel is resized.
- The end of a line is right for the way the shell is given its keys: a
  console wants the carriage return of the keyboard, a pipe wants the line
  feed of a stream of words.
- The shell is taken away with everything it started: the process is put in
  a job of its own that is killed when the editor goes away.
- The console is closed after the shell is gone, and the threads are waited
  for before the editor is done with it.
- When the console cannot be made, the shell is given plain pipes: it is
  still a real shell that runs the commands, but it has no colours.

## The proof
`src/tests/integration/TerminalProcessTest.cpp` opens a shell, waits for its
prompt, types a command, waits for the answer, checks the place the shell
started in, checks that the shell writes its colours, checks the size of the
console and stops the shell.

## Tasks (Priority Order)

- [ ] **T1.** Answer the call of the extension host. The upstream shape is
      `MainThreadTerminalService`, with nineteen methods, and all nineteen
      have a handler -- but the handlers only carry the call to the page. The
      page then makes the shell with the bridge of the compositor, and the
      extension host is not part of that. An extension that asks for a
      terminal of its own does not get one.
- [ ] **T2.** Give the terminal its profiles. The upstream protocol has
      `$registerProfileProvider` and `$unregisterProfileProvider`; the
      handlers answer and forget. The shell of the user is always the same
      one, and the folder it starts in is the one that is open.
- [ ] **T3.** Let the terminal of the extension host be a real terminal. The
      shell that the extension host makes has to be the same kind of thing as
      the one the page makes: a console of its own, with its own colours and
      its own size.
- [ ] **T4.** Give the shell its environment. The shell of the user starts
      with the environment of the editor. The variables that the user sets
      for the terminal -- `$PATH`, the language of the shell, the proxy --
      are not there.
- [ ] **T5.** Let the page choose the shell. The shell is always
      `powershell.exe -NoLogo` on windows. The setting for it does not exist.
- [ ] **T6.** Take the dead `TerminalService` plugin out. See
      `src/core/plugins/TODO.md`.

## Related
- `src/core/plugins/TerminalService.cpp` — the plugin that is dead
- `src/ui/compositor/Window.cpp` — the bridge that starts the shell
- `src/ui/frontend/src/components/vrutti-terminal.ts` — the page of the terminal
- `src/core/ipc/TODO.md` — `MainThreadTerminalService`
