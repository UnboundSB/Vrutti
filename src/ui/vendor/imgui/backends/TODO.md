# Vrutti IDE — src/ui/vendor/imgui/backends/ TODO

**Scope:** `vrutti_ide/src/ui/vendor/imgui/backends/` only. Parent `vrutti/`
never touched.

## Purpose
The backends of the immediate-mode library: the part that talks to GLFW and
the part that talks to OpenGL.

## Files
| File | What it does | State |
|------|--------------|-------|
| `imgui_impl_glfw.cpp/.h` | The backend for GLFW | Third party |
| `imgui_impl_opengl3.cpp/.h` | The backend for OpenGL 3 | Third party |
| `imgui_impl_opengl3_loader.h` | The loader of the functions of OpenGL | Third party |

## Tasks (Priority Order)

- [ ] **IMB1.** Decide whether this folder stays. The editor draws nothing
      with OpenGL; the page is drawn by the browser.
- [ ] **IMB2.** If it stays, say which version it is and under what
      licence.
- [ ] **IMB3.** Do not edit any of the files in this folder.

## Related
- `src/ui/vendor/imgui/TODO.md` — the library itself
- `src/ui/vendor/TODO.md` — the libraries of other people
