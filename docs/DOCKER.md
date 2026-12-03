---
layout: doc
title: Docker
description: The whole editor, built and run inside a container.
---

# Running Vrutti IDE in a container

The whole editor can be built and run inside Docker: the page of the editor,
the native core, the window and the extension host all live in one image.

| | |
|---|---|
| **Image** | `vrutti-ide:latest` (built from `Dockerfile` at the root of the repository) |
| **Base** | Debian bookworm, Node.js 22, WebKitGTK 4.0 |
| **Entry point** | `docker/entrypoint.sh` |
| **Tests** | the `tests` stage of the same `Dockerfile` |

---

## Build the image

```bash
docker build -t vrutti-ide .
```

The build has four stages:

| Stage | What it does |
|---|---|
| `frontend` | builds the page of the editor (`tsc` + `vite`) |
| `builder` | builds the native core, the window, the plugins and the test suites with CMake |
| `tests` | runs the native test suites without a screen |
| `runtime` | holds the editor, the extension host and the tools, and nothing else |

The stage of the editor that runs is the last one of the file, so a build
without a target gives the editor and not the tests.

The `tests` stage sits on top of `builder` and runs the native test suites
without a screen. It carries the node that runs the extension host and the
program of the search, so that every suite runs in the container and not
only the ones that do not need them:

```bash
docker build --target tests -t vrutti-ide-tests .
docker run --rm vrutti-ide-tests
```

The run gives **23 suites of 636 checks**, and every one of them passes. Two
more checks run here than on windows, because a link of a folder may be made
on linux and not on windows. The
same suites run on windows with the same numbers, so nothing is skipped in
the container.

A single suite can be run on its own — the words after the name of the image
replace the command of the image:

```bash
docker run --rm vrutti-ide-tests sh -c "ctest --test-dir build -R JsonFuzzTest --output-on-failure"
```

The node of the image is node 22 and not node 20: the service layer of the
extension host asks node for `module.registerHooks`, and node has that
since 22.15. With an older node the host starts but no extension is woken
up, and the editor says so in its log.

---

## Run the editor

The editor is a program with a window, so it needs a screen. There are two
ways to give it one.

### A virtual screen (no setup)

```bash
docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace
```

The container makes a virtual screen with Xvfb, the editor opens its window
there and keeps running. The log of the editor — the handshake with the
extension host, the extensions that are loaded — is on the terminal of the
container.

The screen is made by the entry point of the container and not by
`xvfb-run`. `xvfb-run` waits for Xvfb to say that it is ready with a signal,
and the signal is sometimes lost: the screen comes up, the editor is never
started, and the container says nothing at all. The entry point starts Xvfb
itself and waits for the socket of it — `/tmp/.X11-unix/X99` — to be there,
which is the thing the editor connects to.

### The screen of the host (the window is visible)

On Linux the socket of the system windowing is enough:

```bash
docker run --rm \
    -e DISPLAY="$DISPLAY" \
    -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
    -v "$PWD:/workspace" \
    vrutti-ide /workspace
```

The socket of a screen is named with an `X` in front of the number of it —
the first screen of a machine is `/tmp/.X11-unix/X0` — and the entry point
looks for that name.

On Windows and macOS a server of X11 has to be running on the host
(VcXsrv on Windows, XQuartz on macOS) and it has to allow the connection of
the local machine. The screen of WSLg (`\\wsl$\...` with WSL2) works as
well when the container runs inside WSL2.

With `docker compose` both ways are one command:

```bash
docker compose up editor          # the editor on the screen of the host
docker compose run --rm tests     # the test suites
```

---

## What is inside the image

```
/opt/vrutti/
├── vrutti                     the editor
└── src/
    ├── ext/                   the extension host, the themes, the tools
    └── ui/frontend/dist/      the page of the editor
```

The native bridge of the extension host is a program of windows and is not
in the image: in the container the host talks to the core over a socket of
the system.

The program finds its page, its themes and its extension host by its own
place, so the tree of the editor keeps the shape it has on the machine.

| Path in the container | What it holds |
|---|---|
| `/workspace` | the folder the user works in — mount it |
| `/root/.vrutti` | the extensions and the themes the user installed — keep it |
| `/root/.config/Vrutti` | the settings of the user — keep it |
| `/root/.vrutti/extensions` | where the extensions are installed |

Both places of the user can be moved with the environment:

| Variable | What it does |
|---|---|
| `VRUTTI_WORKSPACE` | the folder that is open when no folder is given |
| `VRUTTI_SETTINGS_DIR` | the folder of the settings of the user |

---

## The extension host in the container

The extension host is the real upstream service layer, bundled into
`src/ext/exthost/extensionHostProcess.mjs`. That bundle is **not** part of
the repository: it is built from the upstream source tree with

```bash
npm install
npm run build:exthost
```

and the file is left out of version control on purpose (it is a build
product, and it carries the code of a third party).

The Docker build copies it when it is there, so:

* **with the bundle present** (the usual case in a working tree) the
  extensions of the container are the real thing;
* **without the bundle** the editor still starts and the core still works —
  the bootstrapper says plainly that the extension host is unavailable, and
  no extension is loaded. The build of the image says the same thing while
  it is made.

Nothing is faked in either case.

---

## Honest limits of the container

| | |
|---|---|
| **The window** | the editor is a desktop program. In a container it needs a screen, and the screen of the host has to be given to it. The virtual screen of Xvfb starts the editor but shows nothing to anybody. |
| **The terminal of the editor** | the shell of the container is the shell of the container. The commands of the user run inside the container, not on the host. In the container the terminal is a real console of the system, so the colours of the shell are there; on windows the terminal of the editor is a pipe, and the colours of the shell are not. |
| **The extensions** | the bundle of the extension host has to be built from the upstream tree, as described above. |
| **The tests** | every suite of the editor runs in the container. None of them is skipped there: the suites that needed windows alone (the terminal, the plugins, the protocol) were made to run on the systems of the family of linux. |
| **The native plugins** | the plugins of the core are shared libraries of the system. The image holds the ones that were built with it. |
| **The search** | the search of the editor uses `ripgrep`. The image carries it, and the editor finds it on the path of the system. |

---

## Keeping the work of the user

```bash
docker volume create vrutti-home
docker volume create vrutti-settings

docker run --rm \
    -v "$PWD:/workspace" \
    -v vrutti-home:/root/.vrutti \
    -v vrutti-settings:/root/.config/Vrutti \
    vrutti-ide /workspace
```

The extensions that are installed and the settings of the user then live in
the volumes and survive the container.

---

## The image without docker compose

```bash
# Build
docker build -t vrutti-ide .

# The editor, on a virtual screen
docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace

# The editor, on the screen of the host (linux)
docker run --rm -e DISPLAY="$DISPLAY" \
    -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
    -v "$PWD:/workspace" vrutti-ide /workspace

# The tests
docker build --target tests -t vrutti-ide-tests .
docker run --rm vrutti-ide-tests

# A shell in the image
docker run --rm -it --entrypoint sh vrutti-ide
```
