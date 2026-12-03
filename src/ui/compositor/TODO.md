# Vrutti IDE — src/ui/compositor/ TODO

**Scope:** `vrutti_ide/src/ui/compositor/` only. Parent `vrutti/` never touched.

## Purpose
The native window. It holds the page, it gives the page its bindings, and it
is the window the user sees.

## Files
| File | What it does | State |
|------|--------------|-------|
| `Window.h` | The window, the bridge and the plugins it holds | Real |
| `Window.cpp` | The WebView2 window and the forty-eight bindings | Real |

## What works
- The window is a WebView2 window with a real bridge: the page asks the
  window for something and the window gives it the answer.
- The bindings are checked. `WindowBridgeTest.cpp` reads the source of the
  window and says so when a binding reads its arguments with the wrong
  reader. That test found a real fault: the reader of a message of the
  bridge asks for two things -- the name of the method and its payload --
  and a call that gave one thing was read as nothing at all. The explorer,
  the making of a file, the renaming, the removal of a file and the source
  control had all stopped working without a word.
- The programs are started without a shell. The source control used to build
  a command for a shell, and a shell does not know what a backslash in
  front of a quote means: the folder came out as `\"C:\work\"` and every
  question of the source control failed. The question is split into the
  program and its arguments, git is run without a shell, and the folder of
  the workspace is given to the program by the system itself. Only git may
  be run that way. (`ProcessRunnerTest.cpp`.)
- The text that goes into the page is escaped. `jsEscape()` handles the
  backslash, the quote, the line ends and the control characters.
- The workers of the window are waited for before the window goes away.

## The bindings

| Group | How many | What they do |
|-------|----------|--------------|
| The window | 6 | Close, minimise, maximise, drag, the message bus, the tools of the page |
| The files | 12 | List, read, write, create, delete, rename, the folders, the dialogs |
| The terminal | 4 | Start, write, resize, close |
| The extensions | 3 | Install, remove, ask for the list |
| The editor | 5 | Opened, closed, edited, the selection, the commands |
| The languages | 2 | The completions and the hover |
| The settings | 2 | Read and write |
| The workspace | 3 | The folder that is open, and whether a path is there |
| The search | 1 | The search, in the background |
| The debug | 2 | Start and evaluate |
| The rest | 8 | The source control, the media of the background, the tools |

## Tasks (Priority Order)

- [x] **WIN1.** Do not put the code of an extension into the document of the
      page. The page did it: the style of an extension went in with
      `style.innerHTML`, and the code of an extension went in with
      `script.innerHTML`. An extension could then read the page and change
      it. Now the code of an extension is refused and never reaches the
      page, the style is cleaned before it is drawn, and the view of an
      extension runs in a frame with no origin of the page and with a policy
      of its own.
- [ ] **WIN2.** Do not write a program into the page with `eval`. The
      window does it in eight places. The text is escaped today, but the
      shape of it is the shape of an injection: a string is turned into
      code. The page should have a function that takes the payload, and the
      window should give it the payload.
- [ ] **WIN3.** Do not run a program through a shell. There is no `_popen`
      and no `system()` left in the C++ of the editor; the source control
      was the last one and it is fixed. This task is to keep it that way,
      and to say so in the test.
- [ ] **WIN4.** Give the pipe of the extension host up when the window goes
      away. The window waits for its workers, but the pipe is not closed, and
      the host may wait for ever.
- [ ] **WIN5.** Give the read of the pipe a way to be called off. A window
      that is closing waits for the read to end, and the read waits for the
      host, and the host waits for the window.
- [ ] **WIN6.** Keep the state of the window: its size, where it is, and
      whether it is big.
- [ ] **WIN7.** Open more than one window. The page can ask for it --
      `vruttiOpenNewWindow` is bound -- and the window does not do it.
- [ ] **WIN8.** Keep the window out of the way when the user drags it. The
      drag is bound; the snapping and the rule that follows the screen are
      not there.
- [ ] **WIN9.** Say where the log of the window goes. The errors of the
      window are printed on the console of the editor, and the user cannot
      reach them.

## Related
- `src/ui/TODO.md` — the whole of the user interface
- `src/app/main.cpp` — starts the window and the pipe
- `src/tests/integration/WindowBridgeTest.cpp` — the proof of the bindings
- `src/tests/integration/ProcessRunnerTest.cpp` — the proof that git is run without a shell
