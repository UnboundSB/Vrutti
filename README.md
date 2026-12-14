<div align="center">

<img src="https://raw.githubusercontent.com/UnboundSB/Vrutti/main/logos/logo-512x512.png" width="104" alt="Vrutti IDE logo">

# Vrutti IDE

### Fast. Light. Native. A 6 MB code editor with no Electron.

<img src="https://img.shields.io/badge/release-0.0.5%20SleepyRabbit-7aa2f7?style=flat-square&labelColor=1a1b26" alt="Latest release">
<img src="https://img.shields.io/badge/license-MIT-9ece6a?style=flat-square&labelColor=1a1b26" alt="License">
<img src="https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-e0af68?style=flat-square&labelColor=1a1b26" alt="Platform">
<img src="https://img.shields.io/github/stars/UnboundSB/Vrutti?style=flat-square&label=stars&labelColor=1a1b26" alt="Stars">
<img src="https://img.shields.io/github/forks/UnboundSB/Vrutti?style=flat-square&label=forks&labelColor=1a1b26" alt="Forks">
<img src="https://img.shields.io/github/issues/UnboundSB/Vrutti?style=flat-square&label=issues&labelColor=1a1b26" alt="Issues">

<br>

<a href="https://github.com/UnboundSB/Vrutti/releases/download/vrutti-early-release0.0.5/Vrutti_Alpha_0.0.5_SleepyRabbit_Setup.exe"><img src="https://img.shields.io/badge/%E2%9A%99%20Download%20for%20Windows-7aa2f7?style=for-the-badge&logo=github&logoColor=white" alt="Download Vrutti for Windows"></a>
&nbsp;&nbsp;
<a href="https://github.com/UnboundSB/Vrutti/releases"><img src="https://img.shields.io/badge/%F0%9F%93%96%20All%20releases-414868?style=for-the-badge&logo=github&logoColor=white" alt="All Vrutti releases"></a>
&nbsp;&nbsp;
<a href="https://github.com/UnboundSB/Vrutti/archive/refs/tags/vrutti-early-release0.0.5.tar.gz"><img src="https://img.shields.io/badge/%F0%9F%93%BC%20Source%20code-414868?style=for-the-badge&logo=github&logoColor=white" alt="Download the Vrutti source"></a>
&nbsp;&nbsp;
<a href="https://unboundsb.github.io/Vrutti/"><img src="https://img.shields.io/badge/%F0%9F%93%A8%20The%20site-7aa2f7?style=for-the-badge&logo=github&logoColor=white" alt="The site of Vrutti"></a>

</div>

<br>

<img src="docs/images/hero.svg" alt="Vrutti IDE — a tree of circuitry drawn in the brand gradient" width="100%">

<br>

**Vrutti is a code editor built the hard way, on purpose.** The core is native
C++, the interface is built from web components, and extensions run in a real
Node.js extension host against the real `vscode` API — not a shim, not a mock.

<div align="center">

| ⚡ Native core | 🧩 Real extensions | 🎨 Modern interface | 🪶 Light footprint |
|:---:|:---:|:---:|:---:|
| Buffers, files, terminals and search live in C++ | Your marketplace extensions load and activate unmodified | Lit web components, dark and pastel themes, a Git graph you can actually drag | One native process, one extension host, no Electron tax |

</div>

---

## ⬇️ Download

<div align="center">

| | 🪟 Windows installer | 📦 Source code | 📚 Older builds |
|---|:---:|:---:|:---:|
| **What** | `Vrutti_Alpha_0.0.5_SleepyRabbit_Setup.exe` | The full repository | Every tagged release |
| **Size** | 31.4 MB | — | — |
| **Format** | Inno Setup 6, LZMA2 | `.tar.gz` / `.zip` | `.exe` |
| **Needs admin** | Yes — installs to `Program Files` | No | — |
| **Get it** | [**Download →**](https://github.com/UnboundSB/Vrutti/releases/download/vrutti-early-release0.0.5/Vrutti_Alpha_0.0.5_SleepyRabbit_Setup.exe) | [**Download →**](https://github.com/UnboundSB/Vrutti/archive/refs/tags/vrutti-early-release0.0.5.tar.gz) | [**Releases →**](https://github.com/UnboundSB/Vrutti/releases) |

</div>

<sub>Pre-built and ready to run — no Docker, CMake, or compiler required.</sub>

### Verify what you downloaded

Every release ships a checksum. To confirm the file is the one we published:

```powershell
Get-FileHash .\Vrutti_Alpha_0.0.5_SleepyRabbit_Setup.exe -Algorithm SHA256
```

```
SHA256: a24a6f1234dc7aad26ed87eb77f7d4236f2f6d624770d64137f99d994df68ab9
```

### System requirements

| | |
|---|---|
| **Operating system** | Windows 10 or 11, 64-bit |
| **Memory** | 512 MB free |
| **Disk** | 200 MB for the installation |
| **Runtime** | None — the extension host runtime ships with the app |

---

## 📸 See it in action

<img src="docs/images/editor.svg" alt="The Vrutti workbench: activity bar, file explorer, tabs, a syntax-highlighted editor, an integrated terminal and a status bar" width="100%">

The workbench is built from Lit web components — activity bar, explorer, tab
strip, editor groups, diff view, panel, quick pick, debug console, problems and
a status bar. The terminal is xterm.js, the editor is CodeMirror 6 with a
minimap, and the syntax highlighting understands C++, JavaScript, JSON and
Python out of the box.

---

## ✨ What is inside

<div align="center">

<table>
<tr>
<td width="50%" valign="top">

**🧩 An extension host that is not a shim**

Extensions load from a marketplace, activate on the event they declare, and
call the same API the reference editor ships. Vrutti listens on the calls the
host makes and answers them from native code.

</td>
<td width="50%" valign="top">

**⚙️ A native core that does the work**

File operations, the piece-table text model, terminals, search, settings and
themes are implemented in C++ behind a plugin interface. The UI is a thin
client of that core.

</td>
</tr>
<tr>
<td valign="top">

**🌳 A Git graph you can use**

A hardware-accelerated SVG canvas that draws branches and commits as a
topological graph, with drag-to-pan, interactive zoom, reflog parsing, and
direct actions on a commit — revert, rename, delete.

</td>
<td valign="top">

**🖥️ Terminal, tasks and debugging**

An embedded terminal with shell integration, a task runner driven by
`tasks.json`, a debug console and a debug adapter client that speaks the
Debug Adapter Protocol.

</td>
</tr>
<tr>
<td valign="top">

**🎨 Themes that extensions can ship**

A native theme service handles the built-in themes and the themes an
extension contributes through its manifest. Icon themes work the same way.

</td>
<td valign="top">

**🧭 A workbench that knows the shortcuts**

Find and replace, a problems panel, a diff editor, split editor groups, a
command palette, context menus, and a settings editor that writes valid
configuration every single time.

</td>
</tr>
</table>

</div>

---

## 🧩 Extension support

<img src="docs/images/extensions.svg" alt="How an extension reaches the native core: the extension calls the API, the extension host forwards the call over a named pipe, and the native core answers" width="100%">

The contract Vrutti builds toward:

> **If an extension works in the reference editor, the goal is that it works
> in Vrutti.**

That means the `vscode` API is served by a real extension host process, not by
a compatibility layer that grows holes. The extension's own code is what runs.
The table below says how far the answers reach today; the work that widens it
is the backlog of the project.

### Where the project stands

The host speaks the full upstream protocol — **87 actor shapes, 516 methods**.
Vrutti answers the ones an ordinary extension touches and returns a safe
default for the ones it does not, so a missing feature never turns into a
broken extension.

| | |
|---|---|
| **Protocol shapes** | 87 |
| **Protocol methods** | 516 |
| **Methods answered** | 105 of 516 |
| **Audit** | `python scripts/audit_exthost_handlers.py` prints the live backlog |

The audit is part of the build, not a document that drifts. The same is true
of the fallback table: it is generated from the protocol signatures, so the
answer given to a missing feature always matches the type the caller expects.

Read more in **[docs/EXTENSION_COMPATIBILITY.md](docs/EXTENSION_COMPATIBILITY.md)**.

---

## 🏗️ Architecture

<img src="docs/images/architecture.svg" alt="The Vrutti architecture: a Lit frontend, an IPC bridge and a Node.js extension host above a native C++ core" width="100%">

Three processes, one contract:

| Layer | Technology | Lives in | What it owns |
|---|---|---|---|
| **Frontend** | Lit, TypeScript, Vite | `src/ui/frontend` | The workbench: tabs, panels, views, the editor surface |
| **Bridge** | Named pipe, newline-delimited JSON | `src/core/ipc` | Requests, replies, cancellation, deadlines |
| **Extension host** | Node.js, ES module bundle | `src/ext/exthost` | The `vscode` API, extension activation, the extension processes |
| **Core** | C++20, CMake | `src/core` | Files, buffers, terminals, tasks, search, settings, themes, plugins |

The bridge is a private named pipe — one per window, never a TCP port, never
reachable from another machine. Every request has a deadline, so a silent
peer cannot hang an extension forever.

The core is built as native plugins behind an `IPlugin` interface, so a
feature can be added without touching the router.

---

## 🚀 Quick start

<table>
<tr><td width="8%" align="center"><b>1</b></td><td>Download the installer above</td></tr>
<tr><td align="center"><b>2</b></td><td>Run it — the installer offers to launch Vrutti when it finishes</td></tr>
<tr><td align="center"><b>3</b></td><td>Open a project folder; nothing needs configuring</td></tr>
<tr><td align="center"><b>4</b></td><td>Open the Extensions view and install the extensions you already use</td></tr>
</table>

<details>
<summary><b>Running it in a container</b> — the whole editor in one image</summary>

<br>

```bash
docker build -t vrutti-ide .

# the editor on a virtual screen; the log of the editor is on the terminal
docker run --rm -v "$PWD:/workspace" vrutti-ide /workspace

# the editor on the screen of the host (linux)
docker run --rm -e DISPLAY="$DISPLAY" \
    -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
    -v "$PWD:/workspace" vrutti-ide /workspace

# the tests of the editor
docker run --rm vrutti-ide-tests
```

The image holds the page of the editor, the native core, the window, the
plugins and the extension host. The editor is a program with a window, so
it needs a screen: the image makes a virtual one with Xvfb, and the screen
of the host is used when it is given to the container.

**[docs/DOCKER.md](docs/DOCKER.md)** has the whole story, including what
the container cannot do.

</details>

<details>
<summary><b>Building from source</b> — only needed if you are changing Vrutti itself</summary>

<br>

**Requirements**

| Tool | Version | Why |
|---|---|---|
| CMake | 3.20+ | Builds the native core |
| A C++20 compiler | MinGW-w64 (ucrt64) | Builds the native core |
| Node.js | 20.11+ | Builds the frontend and the extension host bundle |
| [Inno Setup 6](https://jrsoftware.org/isdl.php) | 6.x | Packages the installer |

<sub>The native core is built and tested with MinGW-w64 (ucrt64). The CMake
configuration targets that toolchain.</sub>

**Steps**

```powershell
git clone https://github.com/UnboundSB/Vrutti.git
cd Vrutti
```

```powershell
# 1. The native core
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

```powershell
# 2. The frontend
cd src/ui/frontend
npm install
npm run build
cd ../..
```

```powershell
# 3. The extension host bundle
npm install
npm run build:exthost
```

```powershell
# 4. A portable zip, then the installer
.\package_release.ps1     # vrutti_early_release.zip
.\build_installer.ps1     # Vrutti_Setup.exe
```

**Checks**

```powershell
ctest --test-dir build --output-on-failure     # the native test suites
python scripts/audit_exthost_handlers.py       # the extension host backlog
python scripts/generate_error_codes.py --check # the error code registry
python scripts/generate_exthost_fallbacks.py --check # the fallback table
python scripts/generate_structure_docs.py --check    # the generated folder docs
```

</details>

---

## 🗂️ Project layout

```
vrutti_ide/
├── src/
│   ├── core/          # the native C++ core
│   │   ├── ipc/       #   the bridge: protocol router, client, framing
│   │   ├── fs/        #   the file service behind workspace.fs
│   │   ├── editor/    #   the piece-table text model
│   │   ├── plugins/   #   the native plugin host
│   │   └── ...        #   terminal, configuration, themes, webview
│   ├── plugins/       # the lazily loaded search plugin
│   ├── ui/frontend/   # the Lit workbench
│   ├── ext/           # the extension host, the bridge, the built-in themes
│   └── tests/         # native and integration test suites
├── docs/              # architecture, compatibility and hardening notes
├── scripts/           # generators, audits and build helpers
├── installer/         # the Inno Setup script
└── errcode.md         # the error code registry
```

Every folder carries a `structure.md` that lists its files and public API, and
a `TODO.md` that lists what is still to be done there. Both are generated, so
they cannot go stale.

---

## 🗺️ Documentation

| | |
|---|---|
| **[unboundsb.github.io/Vrutti](https://unboundsb.github.io/Vrutti/)** | The site of the editor: the shape of it, the proof of it and the way it is built |
| **[repor.md](repor.md)** | The manifest of the tiers: how the pieces fit together |
| **[SYSTEM_ARCHITECTURE.md](SYSTEM_ARCHITECTURE.md)** | The rules of the system: the mandates, the boundaries, the protocol |
| **[architecture.md](architecture.md)** | The architecture of the upstream tree, which is the reference and is never modified |
| **[docs/EXTENSION_COMPATIBILITY.md](docs/EXTENSION_COMPATIBILITY.md)** | The extension contract and the plan to satisfy it |
| **[docs/BACKEND_HARDENING.md](docs/BACKEND_HARDENING.md)** | The prioritized plan that makes the backend airtight |
| **[docs/DOCKER.md](docs/DOCKER.md)** | Running the whole editor in a container |
| **[docs/VERIFICATION.md](docs/VERIFICATION.md)** | What works, what does not, and how it was shown |
| **[docs/component-model.md](docs/component-model.md)** | The decision about the component model, and why there is no framework of its own |
| **[docs/HANDOFF.md](docs/HANDOFF.md)** | The handoff: the state of the work and the queue behind it |
| **[problem.md](problem.md)** | The catalogue of the problems, and what became of every one of them |
| **[errcode.md](errcode.md)** | Every error code in the application, in one table |
| **[tasks.md](tasks.md)** | The release roadmap |
| **[task.md](task.md)** | Where the project stands |

---

## 🤝 Contributing

<div align="center">

| Fork | Build | Submit | Get credited |
|:---:|:---:|:---:|:---:|
| [Fork the repo](https://github.com/UnboundSB/Vrutti/fork) | Build & test locally | [Open a PR](https://github.com/UnboundSB/Vrutti/pulls) | Added to the contributors list |

</div>

Found a bug? [Open an issue](https://github.com/UnboundSB/Vrutti/issues) — a
one-line report is more useful than no report, and contributions of any size
are welcome.

The backend comes first: a feature lands as a native plugin, then an IPC
method, then the frontend that uses it. The rationale is in
[docs/BACKEND_HARDENING.md](docs/BACKEND_HARDENING.md).

---

## 📄 License

Vrutti is released under the MIT License — see [LICENSE](LICENSE) for the full
terms.

The bundled third-party code keeps its own notices. They travel with every
release in `THIRD_PARTY_NOTICES.md`, and the full attribution list is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

<div align="center">
<sub>Built for developers who want a fast, modern editor without the setup overhead.</sub>
</div>
