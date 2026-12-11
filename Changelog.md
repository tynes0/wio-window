# WioWindow changelog

## 0.4.0-rc.2 — executable qualification and lifecycle hardening

- Added a non-owning EventPump system without replacing standalone window loops.
- GetCursorMode returns Result<CursorMode>; numeric consumers must use .Value().
- Rejected undefined transparent-framebuffer/whole-window-opacity combinations
  before calling GLFW. Added a native regression proving no mutation occurs.
- Validated icon batch sizes before copying and encoded them with a reserved
  StringBuilder instead of repeated concatenation.
- Added VM-first hidden-window contracts, application ordering, and a real
  OpenGL shared-texture test. Native final acceptance is a separate explicit gate.
- Added CMake/CTest mock and dependency-tool gates; old entry filenames delegate
  to the canonical tests. Native headers no longer depend on Wio intrinsics.
- Replaced unverified dependency downloads with pinned archive/member hashes,
  preserving locally modified dependencies. PowerShell wrappers remain compatible.
- Qualification exposed upstream prefix-unwrap, Result wrapper cleanup and
  Windows trailing-separator quoting bugs; the required fixes are on Wio's
  releases/0.20.30 branch. The compiler patch is not claimed published here.

### Qualification status

Windows MinGW installed-toolchain check, four real VM/native desktop acceptance
suites and both static library outputs pass. Raw application outputs match
across backends. Portable mocks and dependency tools pass Windows/Linux/macOS CI;
Linux/macOS desktop and physical-input/fullscreen/hotplug matrices remain open.
Stable publication awaits the required upstream compiler patch and the remaining
manual/platform qualification decisions; this branch is still a release candidate.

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
