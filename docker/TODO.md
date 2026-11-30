# Vrutti IDE — docker/ TODO

**Scope:** `vrutti_ide/docker/` only. Parent `vrutti/` never touched.

## Purpose
The entry point of the editor in the container.

## Files
| File | What it does | State |
|------|--------------|-------|
| `entrypoint.sh` | Starts the editor, with the screen of the host if there is one | Real |

## What works
- The editor is a program with a window, so it needs a screen. When the
  container is given the screen of the host -- the socket of the system
  windowing of X11 is mounted and `DISPLAY` is set -- that screen is used
  and the window of the editor appears on the screen of the user.
- When there is no screen of the host, a virtual one is made with
  `xvfb-run`, so that the editor starts, keeps running, and its log can be
  read from the terminal of the container.
- The first word that is given to the container is the folder that is open
  in the editor. When it is not given, the folder of the work is used.

## Tasks (Priority Order)

- [ ] **DOK1.** Say that the editor can be run in the container at all.
      The editor is built for windows; the container is a linux one, and
      the program of the container is `/opt/vrutti/vrutti`, which is not
      the name of the program that the build gives (`vrutti_app.exe`).
      Either the build has to give a program for linux, or the container
      has to say that it does not work.
- [ ] **DOK2.** Say which version of the editor the container runs.
- [ ] **DOK3.** Keep the log of the editor somewhere the user can read it.
- [ ] **DOK4.** Say how the extensions get into the container.

## Related
- `docs/DOCKER.md` — the document of the container
- `Dockerfile` — the image
- `docker-compose.yml` — the container
