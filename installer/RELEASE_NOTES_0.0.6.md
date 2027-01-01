# Vrutti Alpha 0.0.6 — MigratingTurtle

The installer and the portable zip are attached below. Windows 10 / 11,
64-bit.

## What is new

- **The editor is quiet when it is idle.** The read loop of the terminal
  used to spin a whole core while no shell was writing: it waited on a pipe
  that reported "ready" with nothing to read, and it never gave the slice
  back. The loop now sleeps its slice when the pipe is at rest, so an idle
  Vrutti sits at the floor of the system instead of pinning a core. The fan
  stays off and the machine stays cool.
- **Plugins load only when they are used.** Search, the themes and the
  extension host are no longer read at start. Each one is registered as a
  signal, and its DLL is loaded the first time the feature is asked for and
  let go again when the feature closes. Less is in memory before the first
  keystroke.
- **A crash on the way out is gone.** The loader that hands out a plugin
  keeps the library alive for as long as the plugin is used; before, the
  handle could be dropped under a live pointer.
- **The earlier lean-downs stay.** The terminal read and write wait, the
  watchdog of the pipe, the filtering of the messages and the guard on the
  repaint of the last round are all still in.

## Before you run it

**Windows will show "Windows protected your PC"** when the installer is
started: the file is not signed. That is expected for now. To run it
anyway, choose `More info` and then `Run anyway`. To check that the file
is the one that was published:

```
SHA256: 10d640323723eb2d21cc6ab45f870a36eb902132bb525ab350cda3e4eedf8eed
```

```powershell
Get-FileHash .\Vrutti_Alpha_0.0.6_MigratingTurtle_Setup.exe -Algorithm SHA256
```

## What the alpha does not do yet

- Completion, hover and the diagnostics of extensions are not answered
  yet: an extension like Pylance installs and runs, but its intelligence
  has no pipe to reach the editor through. That is the next work.
- The editor is Windows only for now.