# Vrutti IDE — docker/ TODO

**Scope:** `vrutti_ide/docker/` only. Parent `vrutti/` never touched.

## Purpose
The entry point of the editor in the container.

## Files
| File | What it does | State |
|------|--------------|-------|
| `entrypoint.sh` | Makes the screen of the container and starts the editor | Real |

## What works
- The editor is a program with a window, so it needs a screen. When the
  container is given the screen of the host -- the socket of the system
  windowing of X11 is mounted and `DISPLAY` is set -- that screen is used
  and the window of the editor appears on the screen of the user. Otherwise
  a virtual screen is made, so that the editor starts, keeps running and its
  log can be read from the terminal of the container.
- The first word that is given to the container is the folder that is open
  in the editor. When it is not given, the folder of the work is used.
- The screen is made by the entry point and not by `xvfb-run`. `xvfb-run`
  waits for Xvfb to say that it is ready with a signal, and the signal is
  sometimes lost: the screen comes up, the editor is never started, and the
  container says nothing at all. The entry point starts Xvfb itself and
  waits for the socket of it -- `/tmp/.X11-unix/X99` -- which is the thing
  the editor connects to.
- The editor takes the place of the entry point, so the signal that stops
  the container reaches the editor itself.
- The whole editor runs in the container: the core, the page, the window of
  webkit, the extension host of node and the handshake between them.

## The proof
- The image builds: `docker build -t vrutti-ide .`
- The editor runs in it and its log says that the host of the extensions
  shook hands: *Extension Host connected*, *Configuration initialised*,
  *Workspace initialised*, *Startup activation requested*.
- The suites of the core run in it: `docker build --target tests -t
  vrutti-ide-tests .` and `docker run --rm vrutti-ide-tests` gives 23 suites
  of 636 checks, all of them passed. Two more checks run here than on
  windows, because a link of a folder may be made here and not there.

## Tasks (Priority Order)

- [x] **DOK1.** The editor of linux builds and runs. The program is called
      `vrutti` on every system -- the target of the build is `vrutti_app`
      and its name is set to `vrutti` -- so the image carries the right one.
- [x] **DOK2.** The suites of the core run in the container: 23 suites, 636
      checks, no failure.
- [x] **DOK3.** The screen of the container is made here, and the editor
      starts by itself.
- [x] **DOK4.** The log of the editor is on the terminal of the container.
- [ ] **DOK5.** Let the editor be given the screen of the host by name and
      not only by the socket. The socket of a screen is named with an `X` in
      front of the number of it -- `/tmp/.X11-unix/X0` -- and the entry
      point looks for that name now, but a screen that is on another machine
      of the network is not there at all.
- [ ] **DOK6.** Say which version of the editor the image runs. The image
      is built from the tree, so it is the tree of that moment, but nothing
      says so.
- [ ] **DOK7.** Put the log of the editor in a file of the container, so
      that it can be read after the container is gone.
- [ ] **DOK8.** Let the extensions get into the container. The folder of the
      extensions of the user is a volume, but nothing puts an extension in
      it.
- [ ] **DOK9.** Carry the program of the search for the other systems. The
      image takes `ripgrep` from the system, so the search works there; the
      program of windows is the one of `bin/`.
- [ ] **DOK10.** Make the image smaller. It carries a browser, a toolkit, a
      virtual screen and node.

## Related
- `docs/DOCKER.md` — the document of the container
- `Dockerfile` — the image
- `docker-compose.yml` — the container
- `src/tests/TODO.md` — the suites that run in it
