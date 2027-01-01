# Vrutti IDE

<div align="center">

![Vrutti IDE](https://raw.githubusercontent.com/UnboundSB/Vrutti/main/logos/logo-512x512.png)

# Vrutti IDE

### Fast. Light. Native. A 6 MB Code Editor Without Electron.

**A modern, lightweight, native-powered development environment built using C++20, Lit, TypeScript, CodeMirror 6, and a real Node.js extension host.**

[![Release](https://img.shields.io/badge/release-0.0.6%20MigratingTurtle-7aa2f7?style=flat-square&labelColor=1a1b26)](https://github.com/UnboundSB/Vrutti/releases)
![License](https://img.shields.io/badge/license-MIT-9ece6a?style=flat-square&labelColor=1a1b26)
![Platform](https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-e0af68?style=flat-square&labelColor=1a1b26)
![Architecture](https://img.shields.io/badge/architecture-x64-7aa2f7?style=flat-square&labelColor=1a1b26)
![Language](https://img.shields.io/badge/core-C%2B%2B20-7aa2f7?style=flat-square&labelColor=1a1b26)
![Frontend](https://img.shields.io/badge/frontend-Lit%20%2B%20TypeScript-e0af68?style=flat-square&labelColor=1a1b26)
![Extension Host](https://img.shields.io/badge/extensions-Node.js-9ece6a?style=flat-square&labelColor=1a1b26)

[![Download Vrutti](https://img.shields.io/badge/⚙%20Download%20for%20Windows-7aa2f7?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/UnboundSB/Vrutti/releases/download/vrutti-early-release0.0.6/Vrutti_Alpha_0.0.6_MigratingTurtle_Setup.exe)
[![All Releases](https://img.shields.io/badge/📖%20All%20Releases-414868?style=for-the-badge&logo=github)](https://github.com/UnboundSB/Vrutti/releases)
[![Source Code](https://img.shields.io/badge/📦%20Source%20Code-414868?style=for-the-badge&logo=github)](https://github.com/UnboundSB/Vrutti/archive/refs/tags/vrutti-early-release0.0.6.tar.gz)
[![Website](https://img.shields.io/badge/🌐%20Official%20Website-7aa2f7?style=for-the-badge&logo=github)](https://unboundsb.github.io/Vrutti/)

</div>

---

# Table of Contents

1. [Introduction](#-introduction)
2. [Why Vrutti Exists](#-why-vrutti-exists)
3. [Core Philosophy](#-core-philosophy)
4. [Project Highlights](#-project-highlights)
5. [Download and Installation](#-download-and-installation)
6. [System Requirements](#-system-requirements)
7. [Visual Overview](#-visual-overview)
8. [Complete Feature Breakdown](#-complete-feature-breakdown)
9. [Editor Architecture](#-editor-architecture)
10. [Native C++ Core](#-native-c-core)
11. [Frontend Architecture](#-frontend-architecture)
12. [Extension Host Architecture](#-extension-host-architecture)
13. [Extension Compatibility](#-extension-compatibility)
14. [IPC Communication Architecture](#-ipc-communication-architecture)
15. [File System and Text Buffer Management](#-file-system-and-text-buffer-management)
16. [Terminal and Task Management](#-terminal-and-task-management)
17. [Git Integration](#-git-integration)
18. [Themes and Customization](#-themes-and-customization)
19. [Debugging Architecture](#-debugging-architecture)
20. [Security and Reliability](#-security-and-reliability)
21. [Project Structure](#-project-structure)
22. [Build from Source](#-build-from-source)
23. [Development Workflow](#-development-workflow)
24. [Testing and Verification](#-testing-and-verification)
25. [Docker Support](#-docker-support)
26. [Current Development Status](#-current-development-status)
27. [Known Limitations](#-known-limitations)
28. [Roadmap](#-roadmap)
29. [Contributing](#-contributing)
30. [License](#-license)

---

# 1. 🚀 Introduction

**Vrutti IDE is a lightweight, native-powered code editor designed to deliver a modern development experience without the resource overhead traditionally associated with Electron-based desktop applications.**

Most modern desktop code editors use a web-based architecture packaged inside a desktop runtime. Although this approach provides flexibility and cross-platform development capabilities, it can introduce additional memory consumption, process overhead, startup costs, and unnecessary runtime dependencies.

Vrutti takes a different architectural approach.

Instead of putting the entire application inside Electron, Vrutti separates the responsibilities of the editor into dedicated components:

- A native C++20 backend responsible for core application operations.
- A modern web-component frontend responsible for the user interface.
- A real Node.js extension host responsible for loading and executing extensions.
- A private inter-process communication layer connecting the frontend, native core, and extension host.

The objective is to combine the flexibility of a modern web-based development interface with the efficiency and control of native application architecture.

## What makes Vrutti different?

Vrutti is not simply another text editor with syntax highlighting.

It is designed as a modular development environment with dedicated systems for:

- Workspace and file management.
- Text buffer management.
- Code editing and syntax highlighting.
- Integrated terminal functionality.
- Search and file discovery.
- Git visualization and operations.
- Extension management and activation.
- Theme and icon customization.
- Task execution.
- Debug Adapter Protocol communication.
- Editor settings and configuration.
- Native plugin integration.

The project emphasizes a clear separation between interface rendering and application logic.

The frontend presents the development environment, while the native backend owns the operations that power it.

**The fundamental architectural principle is simple: the UI should not need to implement the underlying editor infrastructure itself.**

---

# 2. 💡 Why Vrutti Exists

Modern code editors are powerful, but their underlying architectures can be unnecessarily resource-intensive for users who need a responsive development environment.

Electron-based applications bundle a browser runtime alongside the application. This makes it possible to develop desktop interfaces using web technologies, but the runtime introduces additional resource requirements.

Vrutti explores an alternative.

## Problems Vrutti aims to address

### 2.1 Excessive runtime overhead

Traditional Electron applications generally involve Chromium and Node.js runtime components.

Vrutti instead uses a native C++ core and a dedicated extension host.

This separates native application operations from the interface and extension execution environments.

### 2.2 Unnecessary process complexity

An editor should not require a large collection of loosely coordinated processes to perform basic operations.

Vrutti aims to keep its architecture controlled through a small number of clearly defined application components.

### 2.3 Backend logic inside the UI layer

When file operations, editor state, workspace management, and application services are tightly coupled to frontend code, the system becomes harder to maintain.

Vrutti moves important responsibilities into native services.

### 2.4 Extension compatibility

A modern editor needs more than a custom plugin format.

Developers already depend on established editor extensions and their APIs.

Vrutti therefore uses a real Node.js extension host and targets compatibility with the upstream `vscode` extension API.

### 2.5 Maintainability

Vrutti uses a modular native plugin architecture, generated documentation, protocol audits, and automated verification scripts.

These systems are intended to make the project easier to extend without allowing the internal architecture to become unmanageable.

---

# 3. 🧠 Core Philosophy

Vrutti follows six architectural principles.

| Principle | Explanation |
|---|---|
| Native first | Core application services should live in native C++ rather than being unnecessarily implemented in JavaScript. |
| Lightweight | Avoid unnecessary runtime dependencies and application overhead. |
| Modular | Features should be separated into independently maintainable components. |
| Extension compatible | Use a genuine extension host and the real extension API rather than a superficial compatibility shim. |
| Explicit communication | Components communicate through a defined IPC contract. |
| Verifiable development | Audits, tests, generated documentation, and build checks should validate the actual implementation. |

## Native-first architecture

The native backend owns important operations such as file management, text buffers, terminal services, search, settings, themes, and plugin infrastructure.

## Thin-client frontend

The frontend is responsible for rendering and interacting with the workbench.

It communicates with the native backend through the IPC bridge rather than duplicating backend functionality.

## Genuine extension execution

Extensions execute in a Node.js extension host.

The goal is to support existing extension behavior through actual API communication rather than pretending that every upstream API call is already implemented.

---

# 4. ✨ Project Highlights

<div align="center">

| ⚡ Native Core | 🧩 Real Extensions | 🎨 Modern Interface | 🪶 Lightweight |
|---|---|---|---|
| C++20 application services | Node.js extension host | Lit and TypeScript | No Electron |
| Native file operations | Upstream API compatibility | Modern workbench | Small application footprint |

</div>

## Main capabilities

### Native application infrastructure
- C++20 core.
- CMake build system.
- Modular native plugin architecture.
- Native file services.
- Native text buffer model.
- Configuration and theme services.

### Modern editing experience
- CodeMirror 6 editor.
- Syntax highlighting.
- Minimap.
- Multiple editor groups.
- Tab management.
- Diff editor.
- Find and replace.

### Development tools
- Integrated terminal using xterm.js.
- Task execution through `tasks.json`.
- Debug Adapter Protocol client.
- Debug console.
- Problems panel.

### Git functionality
- Interactive Git commit graph.
- SVG-based graph rendering.
- Drag-to-pan.
- Interactive zoom.
- Reflog parsing.
- Commit-related actions.

### Extension ecosystem
- Real Node.js extension host.
- Extension activation events.
- Marketplace-oriented extension loading.
- Native API request handling.
- Generated protocol fallback registry.

---

# 5. 📥 Download and Installation

Vrutti currently provides a Windows installer and source-code distribution.

## Latest release

**Vrutti Alpha 0.0.6 — MigratingTurtle**

| Property | Details |
|---|---|
| Release | 0.0.6 MigratingTurtle |
| Installer | `Vrutti_Alpha_0.0.6_MigratingTurtle_Setup.exe` |
| Installer size | 31.6 MB |
| Package format | Inno Setup 6 |
| Compression | LZMA2 |
| Platform | Windows 10 / 11, 64-bit |
| Installation location | Program Files |
| Administrator permission | Required by the current installer |

### Download options

| Package | Description |
|---|---|
| Windows installer | Ready-to-install desktop application |
| Source archive | Complete source repository |
| GitHub releases | Previous and future tagged builds |

**Windows installer:**  
https://github.com/UnboundSB/Vrutti/releases/download/vrutti-early-release0.0.6/Vrutti_Alpha_0.0.6_MigratingTurtle_Setup.exe

**Source archive:**  
https://github.com/UnboundSB/Vrutti/archive/refs/tags/vrutti-early-release0.0.6.tar.gz

**All releases:**  
https://github.com/UnboundSB/Vrutti/releases

## Installation instructions

1. Download the Windows installer.
2. Locate the downloaded executable.
3. Run the installer with the required permissions.
4. Follow the installation wizard.
5. Allow the installer to launch Vrutti if desired.
6. Open an existing project folder.
7. Start editing.

No manual CMake configuration, compiler installation, or Docker setup is required for the prebuilt installer.

## Verify the installer

Always verify the downloaded installer using its SHA256 checksum.

Run PowerShell:

```powershell
Get-FileHash .\Vrutti_Alpha_0.0.6_MigratingTurtle_Setup.exe -Algorithm SHA256
```

Expected SHA256:

```text
10d640323723eb2d21cc6ab45f870a36eb902132bb525ab350cda3e4eedf8eed
```

The generated hash should match the published release checksum.

---

# 6. 💻 System Requirements

## Supported platform

| Component | Requirement |
|---|---|
| Operating system | Windows 10 / Windows 11 |
| Architecture | 64-bit |
| Memory | 512 MB free memory (stated minimum) |
| Storage | 200 MB installation space |
| Extension runtime | Bundled Node.js extension host |
| Native backend | Precompiled native application components |

The stated minimum memory and storage figures are release documentation specifications, not independently benchmarked recommendations.

## Development requirements

Building Vrutti from source requires additional tools.

| Tool | Version | Purpose |
|---|---|---|
| CMake | 3.20+ | Native build configuration |
| MinGW-w64 | UCRT64 | C++20 compilation |
| Node.js | 20.11+ | Frontend and extension-host build |
| npm | Compatible with Node.js | Dependency management |
| Inno Setup | 6.x | Windows installer packaging |
| Python | Compatible with project scripts | Audits and generation scripts |

---

# 7. 📸 Visual Overview

## The Vrutti workbench

![Vrutti IDE Workbench](docs/images/editor.svg)

The workbench is built using Lit web components.

Its interface is organized into several major regions:

1. Activity bar.
2. Explorer.
3. Editor tab strip.
4. Main editing surface.
5. Integrated terminal.
6. Additional utility panels.
7. Status bar.

The objective is to provide a familiar development environment while keeping rendering responsibilities separate from native application logic.

## Visual components

| Component | Responsibility |
|---|---|
| Activity bar | Navigation between major workbench views |
| Explorer | Workspace and file navigation |
| Editor tabs | Open document management |
| Editor groups | Multiple editing areas |
| Editor surface | Code editing and syntax highlighting |
| Minimap | Overview of document structure |
| Terminal panel | Interactive shell |
| Problems panel | Problem and diagnostic presentation |
| Debug console | Debugging-related output |
| Status bar | Current editor and workspace information |

---

# 8. 🧩 Complete Feature Breakdown

## 8.1 Code editor

The primary editing component uses CodeMirror 6.

CodeMirror provides the underlying editing engine, while Vrutti integrates it into the larger workbench.

### Current documented capabilities

- Syntax highlighting.
- Code editing.
- Document tabs.
- Multiple editor groups.
- Minimap.
- Find and replace.
- Diff editor.
- C++, JavaScript, JSON, and Python syntax highlighting.

### Design objectives

The editor architecture separates document management from the visible editing component.

This allows the native text model and frontend editor to have different responsibilities.

The native backend can manage buffer state while the frontend provides interactive editing functionality.

## 8.2 File explorer

The explorer provides the workspace navigation interface.

The native file service is responsible for filesystem operations.

The architecture separates filesystem access from the presentation layer.

### Responsibilities

- Workspace file navigation.
- File operations through native services.
- Workspace interaction.
- Communication with the frontend.

## 8.3 Editor tabs and groups

Vrutti includes a tab-based editing environment.

The workbench supports editor groups, allowing multiple editing areas within the same window.

This provides the foundation for working with several source files simultaneously.

## 8.4 Find and replace

The workbench includes find-and-replace functionality.

This provides a standard editing workflow for locating text and modifying matching content.

## 8.5 Diff editor

Vrutti includes a diff editor component.

Its purpose is to present differences between document versions or comparison inputs within the workbench.

## 8.6 Command palette and quick pick

The workbench includes a command palette and quick-pick interaction.

These provide command-oriented navigation and selection workflows.

## 8.7 Problems panel

The problems panel provides a dedicated area for problem-related information.

It is part of the workbench architecture and is distinct from the editor's main text surface.

## 8.8 Integrated terminal

Vrutti uses xterm.js for terminal rendering.

Terminal services are implemented on the native side.

The terminal is intended to provide an integrated command-line environment without requiring developers to leave the editor.

## 8.9 Task execution

Vrutti includes a task runner driven by `tasks.json`.

The task system provides a configuration-oriented mechanism for defining and executing development tasks.

## 8.10 Debug console

The debug console is part of the workbench's debugging environment.

It provides a dedicated interface for debugging-related output.

## 8.11 Theme support

Vrutti includes built-in themes and extension-contributed themes.

Theme management is handled by the native theme service.

## 8.12 Icon themes

Icon themes follow a similar contribution mechanism.

This allows extensions to contribute icon customization through their manifests.

---

# 9. 🏗️ Editor Architecture

Vrutti uses a layered, multi-process architecture.

![Vrutti Architecture](docs/images/architecture.svg)

## Architecture overview

| Layer | Technology | Location | Responsibility |
|---|---|---|---|
| Frontend | Lit, TypeScript, Vite | `src/ui/frontend` | Workbench and interface |
| IPC bridge | Named pipes, JSON | `src/core/ipc` | Inter-process communication |
| Extension host | Node.js | `src/ext/exthost` | Extension execution and API |
| Native core | C++20, CMake | `src/core` | Core editor functionality |

## 9.1 Frontend layer

The frontend is responsible for the user-facing application.

It renders the workbench and communicates with the native backend.

It does not need to own all application services.

## 9.2 IPC layer

The IPC layer provides a communication contract between the native core and other application components.

It uses:

- Private named pipes.
- Newline-delimited JSON.
- Request and response messages.
- Request cancellation.
- Deadlines and timeout handling.

## 9.3 Extension host

The extension host executes extension code in Node.js.

It exposes the extension API and forwards relevant requests to the native core.

## 9.4 Native core

The C++ core owns important application services.

These include:

- Filesystem operations.
- Text buffer infrastructure.
- Terminal services.
- Tasks.
- Search.
- Settings.
- Themes.
- Native plugins.
- Webview-related services.

## 9.5 Process isolation

Vrutti separates responsibilities rather than putting every subsystem inside one runtime.

This allows the frontend, extension host, and native backend to evolve independently within a defined communication contract.

The current architecture documentation describes three primary application components: frontend, native core, and extension host, connected through the IPC contract.

---

# 10. ⚙️ Native C++ Core

The native core is one of the most important architectural components of Vrutti.

It is implemented using C++20 and built using CMake.

Its purpose is to own application functionality that should not depend on the frontend's JavaScript execution environment.

## Native core responsibilities

| Subsystem | Responsibility |
|---|---|
| IPC | Communication routing and request handling |
| Filesystem | Native file operations |
| Editor | Text buffer infrastructure |
| Plugins | Native plugin loading |
| Terminal | Terminal service integration |
| Configuration | Settings management |
| Themes | Theme management |
| Search | Search service |
| Webview | Webview-related native infrastructure |

## Native plugin architecture

Vrutti uses an `IPlugin` interface.

The plugin system provides a modular approach to organizing native functionality.

Rather than placing every feature directly inside a central router, services can be organized behind plugin interfaces.

### Benefits

- Clearer feature boundaries.
- Easier service organization.
- Reduced coupling.
- More maintainable backend code.
- A foundation for future native extensions.

The architecture prioritizes backend implementation before frontend integration.

A feature is intended to follow this sequence:

**Native plugin → IPC method → Frontend integration.**

This makes the backend contract explicit before the user interface depends on it.

---

# 11. 🎨 Frontend Architecture

The Vrutti frontend uses:

- Lit.
- TypeScript.
- Vite.
- Web Components.
- CodeMirror 6.
- xterm.js.
- SVG-based visualization.

## Why Lit?

Lit provides a lightweight web-component development model.

It allows the workbench to be organized into reusable components without requiring the entire application to depend on a large frontend framework.

## Component-oriented design

The workbench is divided into separate interface components.

Examples include:

- Activity bar.
- Explorer.
- Editor tabs.
- Editor groups.
- Editor surface.
- Diff editor.
- Quick pick.
- Context menus.
- Debug console.
- Problems panel.
- Status bar.

This approach encourages separation of concerns.

## Frontend responsibilities

The frontend owns:

1. Interface rendering.
2. User interaction.
3. Workbench navigation.
4. Editor presentation.
5. Visualizations.
6. Displaying backend responses.
7. Sending requests through the IPC contract.

The frontend should not become a second implementation of the native backend.

---

# 12. 🧩 Extension Host Architecture

One of Vrutti's most important technical goals is compatibility with an existing extension ecosystem.

Instead of implementing extensions using an entirely custom runtime, Vrutti uses a real Node.js extension host.

The extension host is responsible for executing extension code and exposing the extension API.

![Extension Architecture](docs/images/extensions.svg)

## How extension communication works

The general workflow is:

1. An extension is installed or made available to the extension host.
2. The extension host loads the extension.
3. Activation conditions are evaluated.
4. The extension activates when its declared event occurs.
5. Extension code calls the `vscode` API.
6. The extension host handles the API request.
7. Requests requiring native functionality are forwarded through IPC.
8. The native core processes the request.
9. The response travels back through the communication layer.
10. The extension receives the result.

The important distinction is that extension code runs in a real Node.js environment.

Vrutti is not merely interpreting extension manifests or displaying marketplace entries.

## Extension activation

Extensions declare activation events.

The extension host is responsible for evaluating and responding to these activation requirements.

This allows extensions to load according to their declared behavior rather than requiring every extension to activate immediately.

## Compatibility objective

> If an extension works in the reference editor, it should work in Vrutti.

This is the long-term compatibility objective, not a claim that complete upstream compatibility has already been achieved.

---

# 13. 📊 Extension Compatibility

Extension compatibility is an actively measurable part of the project.

Vrutti maintains an upstream protocol inventory and audits the methods handled by the native implementation.

## Current documented compatibility status

| Metric | Current documented value |
|---|---:|
| Protocol actor shapes | 87 |
| Protocol methods | 516 |
| Methods answered | 113 |
| Methods remaining without full implementation | 403 |

<sub>These figures describe the documented release snapshot and should be regenerated against the current source before making a new release.</sub>

## Protocol coverage

The extension host speaks the upstream protocol.

Vrutti implements native responses for methods that have been integrated.

For methods that are not implemented, the fallback mechanism provides a type-compatible default where possible.

This is important because an extension may call methods that are not yet supported by the native backend.

A missing implementation should not automatically result in a malformed protocol response.

## Fallback system

The fallback table is generated from protocol signatures.

Its purpose is to ensure that fallback responses match the expected return types.

This makes the fallback mechanism more reliable than manually maintaining an unrelated collection of default responses.

However, a type-compatible fallback is not equivalent to implementing the actual feature.

For example, returning an empty result where a list is expected may preserve protocol compatibility while still leaving the extension functionality unavailable.

## Compatibility audit

Run:

```powershell
python scripts/audit_exthost_handlers.py
```

This script prints the current implementation backlog.

The audit is intended to reflect the actual source implementation rather than relying on a manually updated documentation table.

## Compatibility documentation

See:

[`docs/EXTENSION_COMPATIBILITY.md`](docs/EXTENSION_COMPATIBILITY.md)

This document describes the extension contract, compatibility gaps, and implementation plan.

---

# 14. 🔌 IPC Communication Architecture

IPC is the communication foundation connecting the editor's components.

Vrutti uses private named pipes and newline-delimited JSON.

## Why named pipes?

Named pipes provide local inter-process communication without requiring the application to expose a TCP service.

The current design uses a private pipe per window.

It is not intended to expose the bridge as a network-accessible endpoint.

## Message structure

The bridge uses JSON messages separated by newline boundaries.

Conceptually, a request and response follow this structure:

```json
{
  "id": 1001,
  "method": "example.method",
  "params": {}
}
```

A corresponding response:

```json
{
  "id": 1001,
  "result": {}
}
```

These examples illustrate the general request-response model, not necessarily the exact schema of every production IPC method.

## Communication responsibilities

The IPC infrastructure handles:

- Request routing.
- Response matching.
- Message framing.
- Cancellation.
- Request deadlines.
- Error propagation.

## Request deadlines

Each request has a deadline.

This is important because an unresponsive communication peer should not be allowed to hold a request indefinitely.

The deadline mechanism provides a controlled failure boundary for communication operations.

## IPC design objectives

- Avoid uncontrolled communication.
- Maintain predictable request-response behavior.
- Prevent silent peers from hanging requests indefinitely.
- Keep communication contracts explicit.
- Support modular native services.

---

# 15. 📁 File System and Text Buffer Management

File management and document editing are fundamental editor responsibilities.

Vrutti separates filesystem services from the text editing interface.

## Filesystem service

The native filesystem service is implemented behind the core architecture.

It provides the foundation for workspace file operations.

The extension API's filesystem functionality is part of the broader compatibility target.

## Piece-table text model

Vrutti's editor infrastructure includes a piece-table text model.

A piece table is a text-buffer design that represents document content through references to original and appended text storage.

Instead of treating every edit as a complete document replacement, a piece-table implementation can represent changes through pieces referring to existing or newly added text.

### Why piece tables?

A piece-table approach is useful for editor infrastructure because it can support:

- Efficient text modifications.
- Reduced unnecessary copying.
- Stable references to document content.
- Large-document editing strategies.
- Separation of document storage from visual rendering.

The exact performance characteristics depend on the implementation, indexing strategy, and workload.

## Backend and frontend separation

The native text model provides document infrastructure.

CodeMirror 6 provides the frontend editing engine.

Their integration must preserve consistent document state and avoid conflicting ownership of edits.

---

# 16. 🖥️ Terminal and Task Management

A development environment needs an integrated command-line workflow.

Vrutti combines xterm.js with native terminal services.

## Terminal architecture

| Component | Responsibility |
|---|---|
| xterm.js | Terminal rendering and interaction |
| Native core | Terminal service infrastructure |
| IPC | Communication between application components |
| Frontend | Terminal panel presentation |

## Terminal capabilities

The documented architecture includes an embedded terminal and shell integration.

This allows command-line workflows to be integrated into the editor environment.

## Task system

Vrutti includes a task runner driven by `tasks.json`.

Tasks provide a configuration-based mechanism for defining development operations.

Examples of common development task categories include:

- Build operations.
- Test execution.
- Project scripts.
- Repetitive development commands.

These examples describe typical task-system uses, not a guarantee that every upstream task feature is implemented.

## Debug console

The debug console provides a separate interface for debugging-related output.

---

# 17. 🌳 Git Integration

Vrutti includes an interactive Git graph built using an SVG-based visualization.

![Vrutti Git Graph](docs/images/hero.svg)

The Git graph is intended to make repository history easier to understand and interact with.

## Git graph architecture

The graph uses a hardware-accelerated SVG canvas according to the project's architecture documentation.

It represents commits and branches as a topological graph.

## Documented capabilities

| Feature | Description |
|---|---|
| Commit visualization | Displays repository history as a graph |
| Branch visualization | Represents branch relationships |
| Drag-to-pan | Moves around the graph |
| Interactive zoom | Changes graph scale |
| Reflog parsing | Reads Git reflog information |
| Commit actions | Provides direct commit-related actions |

## Commit operations

The documented graph includes actions such as:

- Revert.
- Rename.
- Delete.

These are repository-changing operations and should be used carefully.

Before introducing or executing destructive Git operations, the application should clearly communicate their effects to the user.

---

# 18. 🎨 Themes and Customization

Vrutti provides a theme architecture that supports built-in themes and extension-contributed themes.

## Native theme service

The native theme service is responsible for theme management.

Themes contributed by extensions can be discovered through their manifests.

## Icon themes

Icon themes follow a similar contribution mechanism.

This allows extensions to provide custom file and interface icons.

## Customization objectives

- Consistent theme management.
- Support for built-in themes.
- Extension-contributed themes.
- Extension-contributed icon themes.
- Centralized theme infrastructure.

---

# 19. 🐛 Debugging Architecture

Vrutti includes a Debug Adapter Protocol client.

The Debug Adapter Protocol provides a standardized communication interface between development environments and debugging adapters.

## DAP architecture

The editor communicates with debugging adapters through the DAP client.

The workbench also includes a debug console.

## Why DAP?

Using a standard protocol provides a foundation for integrating different debugging adapters without requiring every debugger to implement a completely different editor-specific communication mechanism.

The presence of a DAP client does not by itself establish support for every debugger, launch configuration, breakpoint operation, or upstream debugging API.

Actual compatibility depends on the implemented protocol operations and integration tests.

---

# 20. 🔐 Security and Reliability

Vrutti's architecture includes several design decisions intended to improve reliability and control.

## 20.1 Private IPC

The IPC bridge uses private named pipes.

The documented design does not expose the communication bridge through a public TCP port.

## 20.2 Request deadlines

Every request has a deadline.

This prevents a silent peer from holding a communication request indefinitely.

## 20.3 Modular backend

The native plugin architecture provides clearer service boundaries.

This makes it easier to identify which component owns a particular operation.

## 20.4 Generated protocol fallbacks

Fallback definitions are generated from protocol signatures.

This reduces the risk of manually maintained fallback types becoming inconsistent with the protocol.

## 20.5 Automated audits

The project includes scripts that audit extension handlers, error codes, fallback definitions, and generated documentation.

These mechanisms help detect architectural inconsistencies during development.

**Important:** These are architectural safeguards, not a claim that Vrutti has completed a formal security audit or that all extension code is sandboxed. Third-party extensions execute in a Node.js environment and should be treated as executable code.

---

# 21. 🗂️ Project Structure

The repository is organized around the native core, frontend, extension host, tests, documentation, and build tooling.

```text
vrutti_ide/
│
├── src/
│   │
│   ├── core/
│   │   ├── ipc/
│   │   │   ├── Protocol router
│   │   │   ├── IPC client
│   │   │   └── Message framing
│   │   │
│   │   ├── fs/
│   │   │   └── Native filesystem service
│   │   │
│   │   ├── editor/
│   │   │   └── Piece-table text model
│   │   │
│   │   ├── plugins/
│   │   │   └── Native plugin infrastructure
│   │   │
│   │   └── ...
│   │       ├── Terminal
│   │       ├── Configuration
│   │       ├── Themes
│   │       └── Webview
│   │
│   ├── plugins/
│   │   └── Lazily loaded search plugin
│   │
│   ├── ui/
│   │   └── frontend/
│   │       ├── Lit
│   │       ├── TypeScript
│   │       ├── Vite
│   │       └── Workbench components
│   │
│   ├── ext/
│   │   ├── exthost/
│   │   │   └── Node.js extension host
│   │   │
│   │   ├── Bridge
│   │   └── Built-in themes
│   │
│   └── tests/
│       ├── Native tests
│       └── Integration tests
│
├── docs/
│   ├── EXTENSION_COMPATIBILITY.md
│   ├── BACKEND_HARDENING.md
│   ├── DOCKER.md
│   ├── VERIFICATION.md
│   ├── component-model.md
│   ├── HANDOFF.md
│   └── ...
│
├── scripts/
│   ├── audit_exthost_handlers.py
│   ├── generate_error_codes.py
│   ├── generate_exthost_fallbacks.py
│   └── generate_structure_docs.py
│
├── installer/
│   └── Inno Setup configuration
│
├── package_release.ps1
├── build_installer.ps1
├── errcode.md
├── repor.md
├── SYSTEM_ARCHITECTURE.md
├── architecture.md
├── problem.md
├── tasks.md
├── task.md
└── README.md
```

## Generated documentation

Vrutti maintains generated documentation for its internal structure.

Each relevant folder carries:

- `structure.md` — describes the files and public API.
- `TODO.md` — describes remaining work.

These files are generated through scripts to reduce documentation drift.

---

# 22. 🛠️ Build from Source

Building from source is intended for contributors and developers modifying Vrutti itself.

## Prerequisites

Install:

1. CMake 3.20 or later.
2. MinGW-w64 UCRT64.
3. Node.js 20.11 or later.
4. npm.
5. Inno Setup 6.
6. Python for repository scripts.

The native core is documented as being built and tested with MinGW-w64 UCRT64.

## Step 1: Clone the repository

```powershell
git clone https://github.com/UnboundSB/Vrutti.git

cd Vrutti
```

## Step 2: Build the native core

Configure the CMake project:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

Build:

```powershell
cmake --build build
```

This compiles the native C++20 components.

## Step 3: Build the frontend

```powershell
cd src/ui/frontend

npm install

npm run build
```

After compilation:

```powershell
cd ../..
```

## Step 4: Build the extension host

```powershell
npm install

npm run build:exthost
```

This generates the extension-host bundle.

## Step 5: Package the application

Return to the repository root and execute:

```powershell
.\package_release.ps1
```

This generates:

```text
vrutti_early_release.zip
```

Build the Windows installer:

```powershell
.\build_installer.ps1
```

The installer is generated using the project's Inno Setup configuration.

---

# 23. 🔬 Development Workflow

Vrutti follows a backend-first feature development philosophy.

## Recommended implementation sequence

```text
Feature requirement
       |
       v
Architecture and API design
       |
       v
Native C++ implementation
       |
       v
Native plugin integration
       |
       v
IPC method registration
       |
       v
Request/response validation
       |
       v
Frontend integration
       |
       v
Integration tests
       |
       v
Documentation generation
       |
       v
Verification and release
```

## Why backend first?

The backend-first approach prevents the frontend from becoming the source of truth for application functionality.

It also provides a consistent contract for:

- Feature implementation.
- IPC communication.
- Error handling.
- Extension API integration.
- Testing.

## Development rules

- Keep backend and frontend responsibilities separate.
- Avoid duplicating native services in frontend code.
- Maintain the IPC contract.
- Add tests for new native functionality.
- Update extension compatibility handlers when necessary.
- Regenerate documentation after structural changes.
- Run the project audits before submitting changes.

---

# 24. 🧪 Testing and Verification

Testing is a fundamental part of the Vrutti development process.

The repository includes native and integration test suites, alongside automated architecture checks.

## Native tests

Run:

```powershell
ctest --test-dir build --output-on-failure
```

This executes the configured native test suites.

## Extension-host audit

```powershell
python scripts/audit_exthost_handlers.py
```

This reports extension-host implementation coverage and the remaining backlog.

## Error-code registry verification

```powershell
python scripts/generate_error_codes.py --check
```

This checks whether the generated error-code registry is consistent with the source.

## Extension fallback verification

```powershell
python scripts/generate_exthost_fallbacks.py --check
```

This verifies the generated fallback table.

## Structure documentation verification

```powershell
python scripts/generate_structure_docs.py --check
```

This checks the generated folder documentation.

## Verification philosophy

A feature should not be considered complete merely because its UI renders.

A complete implementation should have appropriate evidence that:

1. The native functionality exists.
2. The IPC contract is correct.
3. Errors are handled correctly.
4. The frontend communicates with the backend.
5. Relevant tests pass.
6. Documentation reflects the actual implementation.

See:

[`docs/VERIFICATION.md`](docs/VERIFICATION.md)

---

# 25. 🐳 Docker Support

Vrutti includes Docker support for running the editor in a container.

The container environment is designed to package the editor and its dependencies together.

## Build the image

```bash
docker build -t vrutti-ide .
```

## Run the editor

```bash
docker run --rm \
  -v "$PWD:/workspace" \
  vrutti-ide /workspace
```

## Run using the host Linux display

```bash
docker run --rm \
  -e DISPLAY="$DISPLAY" \
  -v /tmp/.X11-unix:/tmp/.X11-unix:rw \
  -v "$PWD:/workspace" \
  vrutti-ide /workspace
```

## Run tests

```bash
docker run --rm vrutti-ide-tests
```

## Container architecture

The Docker image includes the editor's application components and supports a virtual display through Xvfb.

When a host display is provided, the application can use the host's display socket.

Containerization is useful for testing and reproducible environments.

However, Docker does not automatically provide every capability of a native desktop installation.

For additional details:

[`docs/DOCKER.md`](docs/DOCKER.md)

---

# 26. 📈 Current Development Status

Vrutti is an early-release project.

Its architecture includes several substantial components, but the implementation should be evaluated feature by feature.

## Current release snapshot

| Area | Documented status |
|---|---|
| Native C++20 core | Implemented |
| Lit frontend | Implemented |
| CodeMirror 6 integration | Implemented |
| xterm.js integration | Implemented |
| Native IPC infrastructure | Implemented |
| Node.js extension host | Implemented |
| Upstream extension protocol inventory | 87 actor shapes / 516 methods |
| Extension API methods answered | 113 / 516 |
| Git graph | Implemented capabilities documented |
| Task runner | Implemented capability documented |
| DAP client | Implemented capability documented |
| Theme service | Implemented |
| Installer | Available |
| Docker configuration | Available |

These statuses describe the project's supplied release documentation. They should not be interpreted as proof of full feature parity with another editor.

## Extension compatibility is the major ongoing challenge

The existence of a working extension host is a foundation, not the end of compatibility work.

The documented 113 implemented methods leave substantial upstream functionality to implement and verify.

The compatibility audit should remain part of the release process.

---

# 27. ⚠️ Known Limitations

Vrutti is an alpha-stage project.

Users should understand the following limitations before depending on it for production development.

### Extension compatibility

Only 113 of the documented 516 protocol methods are currently answered.

Some extensions may therefore have incomplete functionality or may not work correctly.

### Platform support

The published installer targets Windows 10 and Windows 11, 64-bit.

Other platforms should not be assumed to have equivalent release support.

### Extension behavior

A type-compatible fallback does not mean that the requested feature is available.

### Debugging

A DAP client does not automatically establish complete compatibility with all debugging adapters.

### Terminal behavior

The existence of terminal integration does not guarantee every shell-specific feature or shell integration behavior.

### Performance

The lightweight architecture is an explicit project goal. Actual performance should be evaluated using repeatable startup, memory, CPU, and responsiveness benchmarks.

### Production readiness

Vrutti should be treated as an early-release development environment rather than a fully verified replacement for established production IDEs.

---

# 28. 🗺️ Roadmap

Vrutti's long-term objective is to develop into a complete, lightweight, native-powered development environment.

The following roadmap represents proposed development priorities, not a claim that every item is already implemented or scheduled for a particular release.

## Phase 1 — Native foundation

- Strengthen native backend services.
- Improve filesystem reliability.
- Improve text-buffer infrastructure.
- Maintain IPC stability.
- Expand automated native testing.
- Improve error handling.

## Phase 2 — Extension compatibility

- Increase upstream API implementation coverage.
- Improve activation-event compatibility.
- Implement missing API handlers.
- Verify extension behavior against real extensions.
- Reduce unnecessary fallback usage.
- Improve marketplace compatibility.

## Phase 3 — Editing experience

- Improve editor responsiveness.
- Expand language support.
- Improve multi-editor workflows.
- Strengthen document lifecycle management.
- Improve diff and navigation functionality.

## Phase 4 — Development tools

- Improve terminal integration.
- Expand task-system functionality.
- Improve DAP implementation.
- Strengthen Git workflows.
- Expand diagnostic and problem-handling functionality.

## Phase 5 — Performance and reliability

- Introduce repeatable performance benchmarks.
- Measure memory consumption.
- Profile CPU usage.
- Optimize startup performance.
- Improve large-workspace behavior.
- Strengthen IPC reliability.

## Phase 6 — Ecosystem and distribution

- Expand supported extension scenarios.
- Improve installation and update workflows.
- Improve documentation.
- Expand contributor participation.
- Evaluate additional operating-system support.

---

# 29. 🤝 Contributing

Contributions are welcome.

Vrutti is an open-source project, and improvements to its native backend, frontend, extension host, architecture, documentation, and tests can all be valuable.

## Contribution workflow

1. Fork the repository.
2. Clone your fork.
3. Create a dedicated feature branch.
4. Understand the relevant architecture.
5. Implement the change.
6. Add or update tests.
7. Run the relevant verification scripts.
8. Update documentation if necessary.
9. Submit a pull request.

## Fork

https://github.com/UnboundSB/Vrutti/fork

## Issues

https://github.com/UnboundSB/Vrutti/issues

## Pull requests

https://github.com/UnboundSB/Vrutti/pulls

## Contribution priorities

The preferred implementation sequence is:

**Native backend → IPC contract → Frontend integration.**

This helps preserve the project's architecture and prevents application logic from becoming unnecessarily coupled to UI components.

## Before submitting a pull request

Run the relevant checks:

```powershell
ctest --test-dir build --output-on-failure

python scripts/audit_exthost_handlers.py

python scripts/generate_error_codes.py --check

python scripts/generate_exthost_fallbacks.py --check

python scripts/generate_structure_docs.py --check
```

Also provide:

- A clear explanation of the change.
- The problem being addressed.
- Implementation details.
- Tests performed.
- Any known limitations.
- Screenshots for relevant UI changes.

---

# 30. 📚 Documentation

Vrutti maintains separate documentation for its architecture, compatibility, verification, and development processes.

| Document | Purpose |
|---|---|
| [Official Website](https://unboundsb.github.io/Vrutti/) | Project overview and presentation |
| [`repor.md`](repor.md) | Repository and architectural tier manifest |
| [`SYSTEM_ARCHITECTURE.md`](SYSTEM_ARCHITECTURE.md) | System architecture, boundaries, and protocols |
| [`architecture.md`](architecture.md) | Upstream reference architecture |
| [`docs/EXTENSION_COMPATIBILITY.md`](docs/EXTENSION_COMPATIBILITY.md) | Extension compatibility contract |
| [`docs/BACKEND_HARDENING.md`](docs/BACKEND_HARDENING.md) | Backend hardening priorities |
| [`docs/DOCKER.md`](docs/DOCKER.md) | Container execution and limitations |
| [`docs/VERIFICATION.md`](docs/VERIFICATION.md) | Testing and verification |
| [`docs/component-model.md`](docs/component-model.md) | Component model and design decisions |
| [`docs/HANDOFF.md`](docs/HANDOFF.md) | Development handoff |
| [`problem.md`](problem.md) | Problem catalogue and resolution tracking |
| [`errcode.md`](errcode.md) | Application error-code registry |
| [`tasks.md`](tasks.md) | Release roadmap |
| [`task.md`](task.md) | Current task and development status |

---

# 31. 📄 License

Vrutti IDE is released under the MIT License.

This means the project can be used, modified, distributed, and incorporated into other projects under the conditions of the license.

See [`LICENSE`](LICENSE) for complete terms.

## Third-party notices

Vrutti incorporates third-party software components.

Their respective licenses and notices must remain preserved.

The project distributes:

- `THIRD_PARTY_NOTICES.md`

This document contains third-party attribution information.

---

# 32. 🌱 The Vision

Vrutti is built around a simple idea:

**A modern code editor should not need an unnecessarily heavy runtime to deliver a powerful development experience.**

It should be possible to combine:

- The efficiency of native application services.
- The flexibility of modern web technologies.
- The extensibility of a real Node.js runtime.
- The familiarity of an established editor API.
- The maintainability of modular software architecture.

Vrutti is an attempt to bring these ideas together in one development environment.

The project is still evolving. Extension compatibility, native infrastructure, performance verification, and developer experience remain important areas of work.

We welcome developers who want to contribute to building a different kind of code editor.

---

<div align="center">

## Vrutti IDE

### Fast. Light. Native.

**Built for developers who want a modern coding environment without the Electron overhead.**

[Download](https://github.com/UnboundSB/Vrutti/releases) · [Documentation](https://unboundsb.github.io/Vrutti/) · [Issues](https://github.com/UnboundSB/Vrutti/issues) · [Contribute](https://github.com/UnboundSB/Vrutti/pulls)

**Open Source. MIT Licensed.**

</div>
