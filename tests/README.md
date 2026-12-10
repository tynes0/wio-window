# Regression and desktop qualification

From the project root with a C++20 compiler (Linux/macOS shell shown):

```sh
g++ -std=c++20 -pthread -Itests/mock -Inative/include -fsyntax-only tests/NativeBindingContract.cpp
g++ -std=c++20 -pthread -Itests/mock -Inative/include tests/InputFrameMock.cpp -o /tmp/wiowindow-input
/tmp/wiowindow-input
g++ -std=c++20 -pthread -Itests/mock -Inative/include tests/WindowContractMock.cpp -o /tmp/wiowindow-contract
/tmp/wiowindow-contract
```

`tests/mock/intrinsics.h` is a placeholder. Both tests use the actual bundled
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

## Windows real desktop tests (not yet run)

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

Both C++ mock executables passed GCC with `-std=c++20 -pthread -Wall -Wextra -Werror -fsanitize=undefined` and Clang with AddressSanitizer + UndefinedBehaviorSanitizer (leak detection enabled). The compile-only binding contract checks all 111 Wio native declarations against their C++ callable signatures; it does not validate Wio marshaling. Both manifest import closures resolved with exact path spelling, and all 98 referenced GLFW functions were found in the bundled static archive. Wio compiler and real GLFW desktop runtime were not available; static library output and consumer import resolution have not been compiled/tested with Wio.
