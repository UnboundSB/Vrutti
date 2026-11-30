# Vrutti IDE — src/ui/vendor/imgui/ TODO

**Scope:** `vrutti_ide/src/ui/vendor/imgui/` only. Parent `vrutti/` never
touched.

## Purpose
The immediate-mode interface library: the library for programs that draw
their own window.

## Files
| File | What it does | State |
|------|--------------|-------|
| `imgui.cpp`, `imgui.h` | The library | Third party |
| `imgui_draw.cpp`, `imgui_tables.cpp`, `imgui_widgets.cpp` | The parts of it | Third party |
| `imgui_internal.h` | The inside of it | Third party |
| `imconfig.h` | The build of it | Third party |
| `imstb_*.h` | The small libraries it holds | Third party |
| `backends/` | The backends for GLFW and OpenGL | Third party |

## What works
Nothing that the editor does today goes through this library. The editor
holds its page in a WebView2 window, and the page is drawn by the browser.

## Tasks (Priority Order)

- [ ] **IMG1.** Decide whether this library stays. If nothing draws with
      it, it is five megabytes of source that is compiled and never used.
- [ ] **IMG2.** If it stays, say which version it is, where it came from
      and under what licence.
- [ ] **IMG3.** If it stays, take it out of the build when it is not used.
- [ ] **IMG4.** Do not edit any of the files in this folder. They belong to
      the people who wrote them.

## Related
- `src/ui/vendor/TODO.md` — the libraries of other people
- `src/ui/vendor/imgui/backends/TODO.md` — the backends
