# Vrutti IDE — src/ui/vendor/ TODO

**Scope:** `vrutti_ide/src/ui/vendor/` only. Parent `vrutti/` never touched.

## Purpose
The libraries of other people that the editor uses.

## Files
| File or folder | What it does | State |
|----------------|--------------|-------|
| `webview.h` | The header of the WebView2 library | Third party |
| `imgui/` | The immediate-mode interface library | Third party |

## Tasks (Priority Order)

- [ ] **VEN1.** Write down the version of each library and where it came
      from. Nothing in the folder says which version of `webview.h` this is
      or which version of ImGui.
- [ ] **VEN2.** Write down the licence of each library and put a notice
      file next to each one.
- [ ] **VEN3.** Say what uses `webview.h`. The editor holds the page with
      WebView2; if the header is not the one that is used, it is a copy
      that nobody maintains.
- [ ] **VEN4.** Say what uses ImGui. The editor is a WebView2 page; ImGui
      is a library for programs that draw their own window. If nothing
      draws with it, it is five megabytes of a library that is not used.

## Related
- `src/ui/vendor/imgui/TODO.md` — the immediate-mode library
- `src/ui/vendor/imgui/backends/TODO.md` — its backends
- `src/ui/compositor/TODO.md` — the window that holds the page
