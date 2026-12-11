# Regression and desktop qualification

From the project root with a C++20 compiler (Linux/macOS shell shown):

```sh
python scripts/SetupGlfw.py --headers-only
cmake -S . -B build/contracts -DWIOWINDOW_ENABLE_WIO=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build/contracts --parallel 2
ctest --test-dir build/contracts --output-on-failure
```

Do not add the legacy tests/mock include directory: it can shadow real GLFW.
The native bridge no longer needs intrinsics.h. Both tests use pinned official
GLFW 3.4 declarations and test-local implementation stubs; they never link real
GLFW. The first tests input publication, Unicode overflow and isolation. The
second tests lifecycle, stale IDs, owner-thread rejection/deferred destruction,
error cleanup, FIFO publication, drag-drop path lifetime, overflow, close
cancellation, monitor selection, fullscreen restore, context rules and cursors.
It additionally checks RGBA image validation and cursor rollback, device hotplug
publication/overflow/reset, raw joystick queries and disconnects, key names,
scancodes and mapping updates. The extended contract exercises platform
selection, mode transitions and failed-transition recovery, combined metrics,
monitor selection, shared contexts and framebuffer hints, context/procedure
queries, multi-icon validation before OS mutation, clipboard, frame number,
gamepad edges/disconnect, input mode flags, owned path count, worker wake and
deferred cleanup during wait.

## Automated Windows real desktop tests

Routine development uses `python scripts/Validate.py --backend vm --library`.
Pass `--wio` and `--wio-root` to select a toolchain explicitly. Only after VM
development is green, use `--backend native --config Release --library` for final
acceptance. Four suites cover desktop smoke, input/lifecycle contracts, optional
EventPump ordering and actual OpenGL texture sharing between hidden contexts.
The runner records evidence under ignored build/validation and preserves old
copied CMake caches by using isolated library build paths. The root manifest
explicitly selects MinGW to match this Windows distribution's native runtime.

The following physical-input/display matrix still requires manual qualification:

```powershell
wio project check
wio project build --backend native
wio project build --backend vm
Push-Location examples/desktop
wio project check
wio project run --backend native -- --smoke
wio project run --backend vm -- --smoke
wio project run --backend native
wio project run --backend vm
Pop-Location
```

Expected smoke output: `WioWindow smoke: OK`. Run the following matrix on both
backends; log failures separately as Wio analysis, native import/VM, or OS/GLFW.

| Check | Expected |
|---|---|
| Hidden two-window smoke | Title roundtrip, hidden state, alias close, invalid input, monitor queries, close event |
| Window controls | Show/hide, minimize/maximize/restore, resize, DPI and decorations |
| Monitor + fullscreen | Borderless/exclusive switching, work area, secondary monitor, restore saved bounds/decorations, invalid index rejected |
| Metrics | Logical size, framebuffer pixels, DPI, monitor center and intersection |
| Platform | Auto/explicit init, actual platform and unsupported platform |
| Cursor | Standard shapes, disabled/captured/hidden, raw support checked, no stale cursor |
| Clipboard | Unicode roundtrip, empty text versus error |
| Events | Resize, focus, key/button, Unicode, scroll, file drop; no callback reentry |
| Gamepad | Connect/disconnect, mapped buttons and axes, live sample vs pressed/released frame, invalid index |
| OpenGL | NoContext for None, context current before swap, release, shared context, hints/actual version/extension query |
| Device hotplug | Connect/disconnect joystick or monitor, FIFO notification, re-enumeration |
| Raw joystick | Axes/buttons/hats, name/GUID and disconnect handling |
| Custom images | Single/multiple RGBA icons, cursor hotspot, reset, invalid length rejection |
| Event copies | Snapshot survives next pump and close; typed decode and file path indexing |
| Wake | Worker posts an empty event while owner waits; abandoned window is drained on owner |
| Keyboard layout | Localized key name and platform scancode |
| Lifecycle | Repeat initialize/shutdown, close aliases, worker last-reference abandonment |

Manual checks require real input and display support. A skipped test is not a
pass. The Wio compiler is required to validate all Wio source and ABI marshaling.

## Validation on this release candidate

See ValidationResults.md for current compiler/backend evidence. Earlier rc.1
sanitizer reports are historical, not new runs. The signature-only contract does
not establish Wio marshaling; real desktop tests do exercise it. Neither mocked
input nor hidden windows qualify physical hotplug, keyboard layouts, fullscreen
policy, every window manager, or Linux/macOS desktop support.
