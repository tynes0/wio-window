# WioWindow — 0.4.0-rc.2 / standalone library

Source-package manifests/examples require **Wio 0.20.34 or newer**. Consumers
declare `[dependencies.WioWindow]` with a local `path`; they no longer copy this
package's source/include/link directories into their own manifests. Author-side
short imports remain unchanged. The manifest explicitly restricts the supplied
GLFW binary to Windows x64 MinGW/GCC. Package imports do not initialize GLFW.

Wio-first desktop window and input library using private GLFW 3.4 bindings.
Qualification compiler: the Wio `releases/0.20.30` development branch, including
the Result temporary cleanup and Windows native-path quoting fixes. Published
0.20.29 is sufficient for the original smoke, but not all new regression gates.
The root project is a static library, with
`wio/WioWindow.wio` as its import closure root and **no Entry function**. No C++ host
or Application/System adapter is required. The library can be consumed as Wio
source through `use WioWindow;`. The standalone demo is now a separate project
in `examples/desktop`. This is a Windows x64 MinGW API-freeze candidate, not a
qualified cross-platform release or a prebuilt SDK module.

## Setup

Extract the archive into a **fresh directory** (or remove the old project-owned Wio sources before overlaying it). The PascalCase migration includes case-only renames and removal of the old `module.wio`; do not retain duplicate lowercase modules.

The Git checkout does not contain third-party headers or binaries. Restore the
official GLFW 3.4 headers and Windows x64 MinGW library from the project root:

```powershell
python scripts/SetupGlfw.py
python scripts/SetupGlfw.py --check
wio project describe
wio project check
wio project build --backend vm

# The library cannot run by itself. Run its separate consumer:
Push-Location examples/desktop
wio project run --backend vm -- --smoke
Pop-Location
```

A real smoke run needs a desktop session, even for hidden windows. The setup
script pins SHA-256 for the official archive and every installed member. Existing
modified files are preserved; `--replace` requires an explicit reviewed override.
Use the matching compiler and architecture. Do not use the bundled MinGW archive
with MSVC or Linux/macOS.

Routine development uses VM. The VM compiles the native bridge once per native
ABI/dependency change, then reuses it for Wio-only edits. Final acceptance is
explicitly native:

```sh
python scripts/Validate.py --wio /path/to/wio --wio-root /path/to/toolchain --backend vm --library
# Final build and behavioral acceptance, after VM development is green:
python scripts/Validate.py --wio /path/to/wio --wio-root /path/to/toolchain --backend native --config Release --library
```

The runner records selected commands, output and exit status under ignored
`build/validation/`; it does not mistake skipped hardware checks for passes.

## Use from another Wio project

Copy or vendor this directory, for example as `vendor/WioWindow`, and add its
paths to your own `wio.makewio` (merge these into your existing `[wio]` section;
do not replace your own executable entry or target):

```toml
sourceRoots = ["wio", "vendor/WioWindow/wio"]
usePaths = ["wio", "vendor/WioWindow/wio"]
includeDirs = ["vendor/WioWindow/native/include"]
linkDirs = ["vendor/WioWindow/native/lib"]
linkLibraries = ["glfw3", "gdi32", "user32", "shell32"]
```

This is source integration: the consumer compiles the Wio import closure with
its own native or VM backend. Do not also link a separately built WioWindow
archive into the same consumer merely to resolve its Wio names. A `static`
target is the compiler's library output mode, not an automatic binary package
resolver or a C SDK export contract. No `[Export]` SDK surface is promised here.
See the upstream [project contract](https://github.com/tynes0/wio/blob/main/docs/en/projects.md),
[manifest parser](https://github.com/tynes0/wio/blob/main/cli/project_manifest.wio)
and [static library example](https://github.com/tynes0/wio/blob/main/examples/static_cmake_consumer/wio.makewio).
`wio.entry` selects the compilation root even for a library. It is not the
language-level `Entry` function. The supported manifest targets are `exe`,
`static` and `shared`, not `library`.

## Direct use

```wio
use WioWindow;
use std::result;

fn Run() -> std::UnitResult {
    mut config = WioWindow::WindowConfig();
    config.title = "My game";
    config.width = 1280;
    config.height = 720;
    let window = WioWindow::CreateWindow?(ref config);
    let input = window.GetInput();

    while (not window.ShouldClose?()) {
        WioWindow::PollEvents?();
        if (input.IsKeyPressed?(WioWindow::Key::Escape)) {
            window.RequestClose?();
        }
        // Update and render here. Poll exactly once per frame.
    }

    window.Close?();
    return std::OkUnit();
}

fn Entry(args: string[]) -> i32 {
    if (WioWindow::Initialize().IsError()) return 1;
    let result = Run();
    let stopped = WioWindow::Shutdown();
    if (result.IsError()) return 2;
    if (stopped.IsError()) return 3;
    return 0;
}
```

Use `WaitEvents?(0.05)` instead of `PollEvents?()` for idle tools; do not call both
in the same logical frame. The example consumer waits for events. Space prints a message,
Escape requests close. Neither the library nor the demo assumes a System scheduler.

## API reference

All fallible public operations use `std::Result<T>` / `std::UnitResult`. `?()`
propagates the error; `!()` is the caller's explicit unwrap policy. The public
realm is `WioWindow`.

See [ApiReference.md](ApiReference.md) for the complete source-level method and function signatures.

| Module | API |
|---|---|
| `WioWindow` | Public import facade (all public realm modules) |
| `Core` | Initialize, platform selection, Shutdown, PollEvents, WaitEvents, PostEmptyEvent, frame and window count, context identity |
| `Window` | Lifecycle, geometry, display modes, DPI, state, cursor, clipboard, events, OpenGL context |
| `Types` | WindowConfig, typed modes, graphics/context options, monitor and window metrics, snapshots and device data |
| `Input`, `InputTypes` | Per-window keyboard, mouse, pointer, modifiers and Unicode |
| `Platform` | Monitors and modes, global clipboard, platform capabilities, joystick and gamepad live/frame queries, device events |
| `Events` | Kind checks and checked typed event decoding |
| `Systems` | Optional non-owning `EventPump` application system |
| `Internal/Native` | Internal declarations; no GLFW handles in the Wio API |

### Window configuration and operations

- Creation: width/height, title, resizable, visible, decorated, floating,
  maximized, focused, focusOnShow, transparentFramebuffer, clientApi, contextMajor,
  contextMinor, debugContext, samples, contextProfile, forwardCompatible, srgb,
  doubleBuffer, RGBA/depth/stencil bit preferences, scaleToMonitor,
  scaleFramebuffer and shareContext. Default is windowed, no graphics API.
- Close/RequestClose/CancelClose/ShouldClose/IsAlive. Closing destroys the native
  resource, requesting close only sets a flag and records an event on false-to-true.
- GetTitle/SetTitle, GetSize/SetSize, GetPosition/SetPosition, GetFramebufferSize,
  GetContentScale, GetFrameExtents, GetState.
- Show, Hide, Focus, Minimize, Maximize, Restore, RequestAttention.
- SetResizable, SetDecorated, SetFloating, SetAutoIconify, SetFocusOnShow,
  SetMousePassthrough, SetOpacity/GetOpacity, SetSizeLimits, SetAspectRatio.
  Size-limit and aspect-ratio `-1` values mean unconstrained. Opacity is 0..1;
  whole-window opacity rejects a transparent framebuffer with Unsupported (-7).
- SetFullscreen(monitorIndex = -1, width = 0, height = 0, refreshRate = -1):
  zero width and height select the current monitor mode. Positive dimensions
  request exclusive fullscreen; the backend/OS chooses the closest supported mode.
  RestoreWindowed returns to saved windowed bounds; SetWindowed sets explicit bounds.
  `SetBorderless(monitorIndex = -1, workArea = false)` uses an undecorated
  window over a monitor without changing the video mode; `workArea = true`
  leaves taskbar space. Exclusive and borderless transitions preserve the first
  captured windowed bounds and decoration preference. `RestoreWindowed` restores
  those bounds; `SetWindowed` supplies new explicit bounds. Mode changes are
  not OS transactions: a failure may partially change the window; the saved
  state is retained so the caller can attempt restoration. Window managers can
  adjust geometry; the pre-maximize normal rectangle is not tracked separately.
  `GetMode()` returns a typed `WindowMode`. `CenterOnMonitor()` centers the
  content rectangle in the work area. `GetMonitorIndex()` finds the attached
  exclusive monitor or the monitor of greatest intersection (primary breaks ties).
  `GetMetrics()` reads logical size, framebuffer pixels and content scale together.
- Monitor index `-1` selects primary; nonnegative index refers to the current
  enumeration. Indices are not stable across hotplug. Video mode index `-1`
  selects current mode. Work area and window coordinates are logical desktop
  coordinates; physical size is millimeters; GLFW video mode dimensions are in screen coordinates.
  `GetMonitors()` and `GetVideoModes()` return owned lists; `GetMonitorInfo()`
  aggregates the current monitor properties. Indices must be re-enumerated after hotplug.
- GetClipboard/SetClipboard copy UTF-8 text. No clipboard text is an error, an
  empty string is valid if the backend provides it. Embedded NUL rejected for setters.
  `WioWindow::GetClipboardText()` / `SetClipboardText()` also work without an
  owned window after initialization, subject to the selected platform.
- SetCursorMode (Normal/Hidden/Disabled/Captured), SetCursorShape (standard OS
  shapes or Default), SetCursorPosition, SetRawMouseMotion. Enable raw motion
  only in Disabled mode and when RawMouseMotionSupported returns true. Changing
  out of Disabled mode turns off raw motion. Standard cursor objects are owned by
  the window and freed on replacement/close/shutdown.

```wio
let metrics = window.GetMetrics!();
let mode = WioWindow::GetVideoMode!();
window.CenterOnMonitor!();
window.SetBorderless!();
window.SetFullscreen!();
window.RestoreWindowed!();
window.SetCursorShape!(WioWindow::CursorShape::Crosshair);
window.SetCursorMode!(WioWindow::CursorMode::Disabled);
if (WioWindow::RawMouseMotionSupported!()) {
    window.SetRawMouseMotion!(true);
}
```

### Custom window icon and cursor

```wio
// One RGBA8 pixel: red, green, blue, alpha.
window.SetIcon!(1, 1, "ff4400ff");
window.SetCustomCursor!(1, 1, "ffffffff", 0, 0);
window.SetCursorShape!(WioWindow::CursorShape::Default);
window.ResetIcon!();
let cursorMode = window.GetCursorMode!();
// cursorMode is CursorMode, not i32. Use .Value() only when a number is needed.
```

Image input is tightly packed row-major RGBA8, top-left origin, exactly eight
ASCII hex digits per pixel (no prefixes, whitespace or separators). Width and
height are each limited to 1..1024; the hotspot must be inside the cursor image.
GLFW copies the pixels during the call. Invalid input and cursor creation errors
do not replace the previous cursor; successful replacement frees the old object.
Use the existing string ABI instead of relying on unqualified `u8[]` native
marshaling. The hex carrier doubles pixel byte count, so use it for small UI
assets, not textures or per-frame uploads. `SetIcons(images)` accepts 1–16
`WindowIcon` values for multi-resolution icons; validates the full batch before
one OS call. The encoded set is capped at 16 MiB. `ResetIcon()` returns to the
platform default. OS support varies (e.g. GLFW window icons on macOS/Wayland may be unsupported).

### Input frames and gamepads

Every successful pump publishes the pending input and event data for all live
windows. Reads are non-consuming. Held keys/buttons persist; edge flags,
cursor/scroll deltas and Unicode character arrays reset at the next publication.
Press+release within one pump preserves both edges. Unknown physical keys are
ignored by the key snapshot but represented in the event stream. Up to 256
Unicode scalars per frame; invalid scalars ignored and overflow counted.
GLFW coordinates are logical window coordinates, not framebuffer pixels.

```wio
let input = window.GetInput();
let space = input.GetKey!(WioWindow::Key::Space);
let pointer = input.GetPointer!();
let characters = input.GetCharacters!();
let pad = WioWindow::GetGamepad!(0);
if (pad.connected and (pad.buttons & (1 << WioWindow::GamepadButton::A.Value())) != 0) {
    // A is held.
}
```

Gamepad index 0..15 is the current GLFW joystick slot, not a persistent device
ID. `GetGamepad()` is a live mapped-gamepad sample. `GetGamepadFrame()` is the
sample published at the last poll/wait, with held, pressed and released masks.
The first connected sample marks currently held buttons pressed; disconnect
releases formerly held buttons. Transitions between samples can be missed.
`IsGamepadButtonDown/Pressed/Released(frame, button)` decode these masks.
`GetGamepadName()` returns the mapped name. Disconnected slots have zero sticks,
zero held buttons and -1 triggers. Stick axes
and trigger axes follow GLFW ranges [-1, 1]; disconnected state is false with
zero sticks/buttons and -1 triggers. Unmapped joysticks are not exposed as gamepads but are accessible through the
raw joystick API. The returned device counts and samples are live, not atomic
snapshots; a device may disconnect between calls. Query `GetJoystickInfo(slot)`
first, then the zero-based axis/button/hat indices. Hat direction bits combine
Up=1, Right=2, Down=4 and Left=8. GUID describes a device mapping identity, not
a unique physical device serial number.

```wio
let joystick = WioWindow::GetJoystickInfo!(0);
if (joystick.connected and joystick.axes > 0) {
    let axis = WioWindow::GetJoystickAxis!(0, 0);
}
let keyName = WioWindow::GetKeyName!(WioWindow::Key::A);
let scan = WioWindow::GetKeyScancode!(WioWindow::Key::A);
```

`GetJoystickName`, `GetJoystickGuid`, `GetJoystickButton`, `GetJoystickHat`
and `UpdateGamepadMappings` complement the existing mapped gamepad API. Mappings
are GLFW-compatible mapping text, not a file path. Non-printable keys may have
an empty localized name; `GetScancodeName` looks up a platform scancode.

### Global device events

After each `PollEvents` or `WaitEvents`, query `GetDeviceEventInfo()` and
`GetDeviceEvent(index)`. The process-wide FIFO is independent of window count;
up to 128 hotplug events are published per pump, and `dropped` counts overflow.
Device event `kind` is `DeviceEventKind.Value()`; joystick slot is 0..15, monitor
slot is -1 because disconnected GLFW monitor handles are not safe to retain.
Re-enumerate monitors after monitor changes or overflow. Existing devices are
not guaranteed to emit initial connect events; enumerate them after startup.
There is no user callback, and no new allocation is made by hotplug callbacks.

### Event stream

No Wio callbacks run from native callbacks. Each Window exposes a published FIFO
snapshot via GetEventInfo, GetEvent(index) and GetDropPath(index). Index starts
at 0. Consume after pump and before the next pump. The snapshot contains up to
512 events plus 64 copied file paths / 16 KiB UTF-8 path bytes per window/frame.
`dropped` and `droppedPaths` report saturation. No partial path is returned.
Events may be produced synchronously by setters and are published at the next pump.
Window close flag and held input remain separately queryable even during overflow.
The enum values are stable library tags; `WindowEvent.kind` is i32 so native
bindings use primitive refs. Compare with `WindowEventKind::X.Value()` or use
`IsEvent`. `GetEventSnapshot()` returns an owned copy of the event list and
all retained paths, with frame number and overflow counters. It remains usable
across later pumps and window destruction. `GetDeviceEventSnapshot()` does the
same for global device events. Frame numbers start at zero after initialization
and increment once per published frame; they are not timestamps.
Checked decoders in `Events.wio` return named key/button/size/move/pointer/scale/
character/file-drop/state payloads or Result errors for mismatched kinds.

| Event | Payload |
|---|---|
| Moved | a=x, b=y (desktop coordinates) |
| Resized | a=width, b=height (logical) |
| FramebufferResized | a=width, b=height (pixels) |
| CloseRequested / Refreshed | none |
| FocusChanged / Minimized / Maximized / CursorEntered | a=0/1 |
| ScaleChanged | x=xscale, y=yscale |
| KeyChanged | a=key (-1 unknown), b=scancode, c=InputAction value, d=modifier bits |
| MouseButtonChanged | a=button, b=InputAction value, c=modifier bits |
| CursorMoved / Scrolled | x, y (position or scroll offset) |
| Character | a=Unicode scalar |
| FilesDropped | a=first path index, b=retained count, c=original count |

```wio
let info = window.GetEventInfo!();
for (mut index = 0; index < info.count; index += 1) {
    let event = window.GetEvent!(index);
    if (event.kind == WioWindow::WindowEventKind::FilesDropped.Value()) {
        for (mut i = 0; i < event.b; i += 1) {
            let path = window.GetDropPath!(event.a + i);
            // Use the copied path.
        }
    }
}
```

Modifier bits: Shift=1, Control=2, Alt=4, Super=8, CapsLock=16, NumLock=32.
Event order is per-window callback order, not a globally merged queue. A pump
failure may have side effects or publish a partial frame; report the error and
use the close flag/current state if recovering. Input and event storage is fixed;
no allocations in callbacks, Wio reads copy data on demand.

### Graphics

Create with `config.clientApi = ClientApi::OpenGL` for the optional GLFW-owned
OpenGL context (4.5 core forward-compatible by default). Set context version,
`contextProfile`, `forwardCompatible`, `debugContext`, `samples`, `srgb`,
`doubleBuffer`, RGBA, depth and stencil bit preferences before creation. These
are requests, not a guarantee of the actual framebuffer format. Core and
compatibility profiles require OpenGL 3.2+; compatibility requires
`forwardCompatible = false`. Use `shareContext = first.GetId()` to share with
another live OpenGL window. A stale or context-less source is rejected.
`GetClientApi`, `GetContextInfo`, `IsContextCurrent` and
`GetCurrentContextWindowId` query context state; `IsExtensionSupported` requires
the window context to be current. `MakeContextCurrent`, `SetSwapInterval`,
`SwapBuffers`, `ReleaseContext` run on the owner thread. `None` is for a window
without a context. For OpenGL procedure resolution, `ResolveOpenGLProc` is an
internal C++ hook for WioGraphics in the **same native producer/cohort**; it is
not a Wio binding and is not a public pointer API. Do not retain a resolved
procedure beyond the renderer's context lifetime. GL rendering and Vulkan/D3D
surface interop belong to WioGraphics, not this library. `GetId()` is opaque
identity, not a pointer or reusable constructor token.

```wio
mut config = WioWindow::WindowConfig();
config.clientApi = WioWindow::ClientApi::OpenGL;
config.contextMajor = 4;
config.contextMinor = 5;
config.srgb = true;
config.samples = 4;
let primary = WioWindow::CreateWindow!(ref config);
config.shareContext = primary.GetId();
let shared = WioWindow::CreateWindow!(ref config);
primary.MakeContextCurrent!();
let actual = primary.GetContextInfo!();
primary.SetSwapInterval!(1);
```

## Platform selection

`Initialize()` selects GLFW's default platform. `IsPlatformSupported(kind)`
checks whether a concrete platform is compiled in; it does not promise that a
real display or context is available. `InitializeForPlatform(kind)` requests a
specific platform and `GetPlatform()` reports the active one. `Unknown` is the
automatic selector for initialization only. Switching platforms requires a
full shutdown. `Headless` selects GLFW's null platform if available; it is not
an emulated real desktop. The bundled Windows static library does not qualify
Linux/macOS support. Wayland may reject/ignore positioning and window-manager
operations, and icons/clipboard may be unavailable on some platforms.

## Ownership and threading

Initialize on the process main thread; this bridge records the first initializing
thread and cannot prove it is the process main thread. All platform operations
run there. Use one explicit runtime owner and pair Initialize with Shutdown.
Repeated Initialize on the same thread is idempotent, not reference-counted.
Window copies share object identity. InputState does not own its Window; its
queries fail when the window is closed. Explicit Close is idempotent for stale
IDs. IDs are monotonic across runtime restarts. Finalizers may run on a worker;
Abandon only marks the native record for main-thread cleanup at poll/wait/shutdown.
The mutex serializes owner-thread calls and registry changes. `WaitEvents`
(0 < seconds <= 1) releases the lock while GLFW waits; only the owner may mutate
registry structure, while workers may call `PostEmptyEvent()` or mark an
abandonment. The owner drains pending destruction after waking. `PostEmptyEvent`
is the explicit worker-safe wake operation, not a Wio callback dispatcher;
`IsInitialized`, `IsAlive` and `IsPlatformSupported` are also safe to query from
workers. Callbacks never reenter Wio or lock the registry mutex. `SwapBuffers`
may block. Do not mix direct GLFW operations or external glfwInit/glfwTerminate.

## Current limitations and validation

This is a Windows x64 MinGW release candidate, not a cross-platform production
qualification. See the current evidence and remaining gates in
[tests/ValidationResults.md](tests/ValidationResults.md).

- `EventPump` is optional and non-owning; manual event loops remain supported.
- Native C++ mock contract tests compile against the bundled real GLFW 3.4 header;
  they do not link a real desktop GLFW runtime or prove OS behavior.
- VM desktop smoke, application scheduling, lifecycle/validation and real
  OpenGL sharing have automated tests. Full physical input, hotplug, DPI and
  fullscreen matrices require manual qualification; mocks do not establish it.
- IME composition, joystick rumble, binary image array marshaling, persistent
  monitor identities, OpenGL ES, Vulkan/D3D surface creation, independent window
  platform adapters and qualified non-Windows builds are not included.
  GLFW key/action codes and positive backend error codes remain compatible with
  the previous API. OS operations may fail or be unsupported.
- Native error codes: -1 NotInitialized, -2 WrongThread, -3 InvalidWindow,
  -4 InvalidArgument, -5 NoContext, -6 UnknownFailure, -7 Unsupported,
  -8 OutOfMemory. Positive codes preserve GLFW diagnostics.

See [tests/README.md](tests/README.md) and [ApiReference.md](ApiReference.md) for
qualification commands and the API catalog. See [Changelog.md](Changelog.md)
for migration details and the release gate.
