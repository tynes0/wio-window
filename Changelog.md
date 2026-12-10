# WioWindow changelog

## 0.4.0-rc.1 — API-freeze candidate

- PascalCase source modules, private native header, scripts and tests. Public import is `use WioWindow;`; the root manifest points directly to `wio/WioWindow.wio`. Remove old lowercase modules instead of overlaying a duplicate source tree.
- Standalone static library; no Entry, host or Application/System dependency in the library. The desktop consumer keeps its own Entry.
- Window modes: explicit borderless, exclusive fullscreen, restoration, centering, monitor intersection, combined DPI/framebuffer metrics, more state flags.
- OpenGL context profile, framebuffer preferences, DPI hints, shared contexts, context metadata, extension query, current-window identity and private C++ procedure resolution hook.
- Platform capability query and initialization selection; global clipboard, multi-resolution icons; mouse convenience and input-mode queries.
- Monitors and video-mode lists; gamepad frame edges, mapped names; frame numbers, owned event/path snapshots and typed decoders; worker-safe event-loop wake.
- Existing per-window frame input, joystick, Unicode, drag/drop, cursor, close flags and deferred destruction remain available.

### Release gate

- [x] Native C++ mock input-frame contract (GCC/Clang, strict warnings + sanitizers).
- [x] Native C++ mock extended window contract (GCC/Clang, strict warnings + sanitizers).
- [x] Local import-path and manifest checks; all 111 native declarations compile against their C++ signatures; all 98 referenced GLFW functions are present in the bundled archive.
- [ ] `wio project check` with the actual compiler.
- [ ] `wio project build --backend native` and `--backend vm` for the static library.
- [ ] Desktop consumer smoke on both backends, then manual real GLFW window, DPI, fullscreen, monitor, cursor, clipboard, input and GL shared-context validation.

Freeze the Window API once these remaining gates pass. WioGraphics owns graphics loaders, GPU resources, rendering and future Vulkan/D3D interop; WioGUI owns widgets, focus navigation, layout and text editing. Do not add these to WioWindow. IME composition and haptics require separate platform/device integrations if needed. Stable monitor identities, binary image transport and cross-platform qualification are explicit later work.
