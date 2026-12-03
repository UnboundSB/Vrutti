---
layout: doc
title: The component model
description: The decision about the component model of the editor.
---

# Vrutti IDE — the decision about the component model

**Status:** Architectural Decision Record (ADR)
**Scope:** `vrutti_ide/` only. The parent `vrutti/` is never touched.

## The question

Should we build a React-like dynamic component framework with C++ compatibility — a light component injection, a set of helpers — or should we add the injection mechanism to the stack that is already there?

## The decision: do **not** build a React-like C++ framework

**Add the injection mechanism to the existing stack.** No new UI framework in C++.

### Why not

| Concern | Reality |
|---|---|
| **C++ has no DOM** | The virtual DOM, the reconciliation, the hooks and the suspense are concepts of the DOM. Building them in C++ means building the rendering layer of a browser engine — months of work for a small gain. |
| **The contradiction of "light"** | A full framework — a virtual DOM, a scheduler, a renderer, a bridge of javascript — is the opposite of light. Lit is a few kilobytes and is already in production. |
| **The cost of keeping it** | The bugs of the framework, its performance, its leaks and its onboarding would be ours. The reference editor does not do this: it has a container of services, parts of a workbench, and an extension host. |
| **The complexity of the bridge** | Making a React-like component "compatible with C++" means marshaling objects, managing lifetimes across the boundary of the process, and serializing trees of components. It is complex and it is easy to get wrong. |
| **The wrong level** | C++ owns the state, the documents, the terminal and the files. The page owns the drawing. Mixing them in one model blurs the boundary and couples the two tightly. |

### What is already there, and is used

```
[ the page: Lit + Vite ]  <-- the bridge of the page -->  [ the core: C++20, the plugins ]  <-- the bridge of the host -->  [ the extension host: Node.js ]
```

| Layer | Technology | Role |
|---|---|---|
| The drawing | Lit + Vite | All the presentation, the DOM, the styles |
| The composition | `src/ui/frontend/src/core/Registry.ts` | The activity bar, the views, the panels, the menus, the commands, the keybindings |
| The services of the core | C++ behind `IPlugin` | The documents, the files, the terminal, the settings, the themes |
| The contract of the transport | newline-delimited JSON over a private pipe — the *VruttiJSONBridge* format | The boundary between the layers |
| The extension host | Node.js, the upstream host, never patched | The extensions, the language server, the debug adapter |
| The native overlays | ImGui, vendored | The overlays of the debug, and the native interface if it is ever needed |

> The wire format is **not** JSON-RPC 2.0. There is no `jsonrpc`, no `method`/`params` envelope and no `id` field. A frame is one JSON object on one line with a `type` of its own. The shape of every frame is written down in `src/core/ipc/IPCClient.h`.

---

## The injection of a component, as it is done

**On the page (Lit):**

* `Registry.ts` holds the contributions: the activity bar, the views, the panels, the status bar, the menus, the commands, the keybindings, the configurations, the editors, the quick pick.
* The extensions register their contributions when the core tells the page what is installed (`extensions/installed`).
* A view is rendered by the name of its component: `<vrutti-webview>`, `<vrutti-tree-view>`.

**In the core:**

* `IPlugin::executeCommand(command, payload)` is the way a plugin is asked to do something.
* The commands live in the registry of `src/core/commands/`.
* The page asks for a command with `command/execute` over the bridge of the page.

---

## What was added, and what is still missing

| Piece | State |
|---|---|
| **The registry of the contributions** | done — `src/ui/frontend/src/core/Registry.ts`, with the contributions of the core in `core-contributions.ts` |
| **The container of the services of the core** | **open** — `src/core/di/` is empty. The core has a dozen services that are given what they need by hand, and that works. A container is worth its keep only when the web of the dependencies is there; see `src/core/di/TODO.md`. |
| **The parts of the layout** | **open** — the folder `src/ui/frontend/src/components/layout/` holds nothing but its `TODO.md`: the components of the page are flat, next to each other in `src/ui/frontend/src/components/`. The layout is one editor and one panel at the bottom; there are no editor groups that can be dragged apart. |
| **The shell of the workbench** | **open** — the folder `src/ui/frontend/src/components/workbench/` holds nothing but its `TODO.md`. The shell is composed in `main.ts` and in `vrutti-editor-layout.ts`. |
| **The services of the page** | **open** — the page talks to the core through `(window as any).vrutti…`, which is neither typed nor checked. The plan is in `src/ui/frontend/src/services/TODO.md`. |

---

## The summary

| Approach | Verdict | Why |
|---|---|---|
| A React-like component framework in C++ | rejected | too much, C++ has no DOM, the cost is ours, the boundary is blurred |
| Lit + the plugins of the core + a private pipe | **adopted** | it is already there, it is light, and it keeps the boundary clear |
| A container of services, the parts of the layout, the services of the page | to be added | they fill the gaps without building a framework of their own |

---

## The immediate next steps

1. **Do not write any React-like C++ framework code.**
2. The backend comes first: a shape of the protocol, then the service that does the work, then the component of the page.
3. The layout parts and the services of the page are worth doing when the shapes that fill them exist — not before.
4. Every contribution goes through `Registry.ts` and `IPlugin::executeCommand`.

## Related

- `repor.md` — the manifest of the tiers
- `docs/BACKEND_HARDENING.md` — the plan of the backend
- `src/core/di/TODO.md` — the container of the services
- `src/ui/frontend/src/services/TODO.md` — the services of the page
- `src/ui/frontend/src/core/TODO.md` — the registry and the dialogs
- `src/ui/frontend/src/TODO.md` — the root of the page
