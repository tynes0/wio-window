# WioWindow API reference

Public source facade: `use WioWindow;`. All declarations below belong to realm `WioWindow`. Results must be handled (`?` propagation, `!` unwrap, or explicit error handling). See tests/ValidationResults.md for the qualified compiler and test scope.

## Core

```wio
fn IsInitialized() -> bool
fn Initialize() -> std::UnitResult
fn InitializeForPlatform(platform: PlatformKind) -> std::UnitResult
fn IsPlatformSupported(platform: PlatformKind) -> std::Result<bool>
fn GetCurrentContextWindowId() -> std::Result<u64>
fn Shutdown() -> std::UnitResult
fn PollEvents() -> std::UnitResult
fn WaitEvents(seconds: f64 = 0.05) -> std::UnitResult
fn PostEmptyEvent() -> std::UnitResult
fn GetWindowCount() -> std::Result<i32>
fn GetFrameNumber() -> std::Result<u64>
```

## Window

```wio
fn Window.GetInput() -> InputState
fn Window.IsAlive() -> bool
fn Window.Close() -> std::UnitResult
fn Window.RequestClose() -> std::UnitResult
fn Window.ShouldClose() -> std::Result<bool>
fn Window.SetTitle(title: string) -> std::UnitResult
fn Window.SetSize(width: i32, height: i32) -> std::UnitResult
fn Window.GetSize() -> std::Result<WindowSize>
fn Window.GetFramebufferSize() -> std::Result<WindowSize>
fn Window.SetPosition(x: i32, y: i32) -> std::UnitResult
fn Window.GetPosition() -> std::Result<WindowPosition>
fn Window.GetContentScale() -> std::Result<ContentScale>
fn Window.MakeContextCurrent() -> std::UnitResult
fn Window.SwapBuffers() -> std::UnitResult
fn Window.SetSwapInterval(interval: i32) -> std::UnitResult
fn Window.Show() -> std::UnitResult
fn Window.Hide() -> std::UnitResult
fn Window.Focus() -> std::UnitResult
fn Window.Minimize() -> std::UnitResult
fn Window.Maximize() -> std::UnitResult
fn Window.Restore() -> std::UnitResult
fn Window.RequestAttention() -> std::UnitResult
fn Window.CancelClose() -> std::UnitResult
fn Window.GetState() -> std::Result<WindowState>
fn Window.SetResizable(value: bool) -> std::UnitResult
fn Window.SetDecorated(value: bool) -> std::UnitResult
fn Window.SetFloating(value: bool) -> std::UnitResult
fn Window.SetAutoIconify(value: bool) -> std::UnitResult
fn Window.SetFocusOnShow(value: bool) -> std::UnitResult
fn Window.SetMousePassthrough(value: bool) -> std::UnitResult
fn Window.SetOpacity(opacity: f32) -> std::UnitResult
fn Window.GetOpacity() -> std::Result<f32>
fn Window.GetFrameExtents() -> std::Result<FrameExtents>
fn Window.SetSizeLimits(minWidth: i32 = -1, minHeight: i32 = -1, maxWidth: i32 = -1, maxHeight: i32 = -1) -> std::UnitResult
fn Window.SetAspectRatio(width: i32 = -1, height: i32 = -1) -> std::UnitResult
fn Window.GetTitle() -> std::Result<string>
fn Window.GetClipboard() -> std::Result<string>
fn Window.SetClipboard(text: string) -> std::UnitResult
fn Window.SetCursorMode(mode: CursorMode) -> std::UnitResult
fn Window.SetCursorShape(shape: CursorShape) -> std::UnitResult
fn Window.GetId() -> u64
fn Window.SetIcon(width: i32, height: i32, rgbaHex: string) -> std::UnitResult
fn Window.ResetIcon() -> std::UnitResult
fn Window.SetCustomCursor(width: i32, height: i32, rgbaHex: string, hotX: i32 = 0, hotY: i32 = 0) -> std::UnitResult
fn Window.GetCursorMode() -> std::Result<CursorMode>
fn Window.IsContextCurrent() -> std::Result<bool>
fn Window.SetCursorPosition(x: f64, y: f64) -> std::UnitResult
fn Window.SetRawMouseMotion(enabled: bool) -> std::UnitResult
fn Window.SetFullscreen(monitorIndex: i32 = -1, width: i32 = 0, height: i32 = 0, refreshRate: i32 = -1) -> std::UnitResult
fn Window.SetWindowed(x: i32, y: i32, width: i32, height: i32) -> std::UnitResult
fn Window.RestoreWindowed() -> std::UnitResult
fn Window.ReleaseContext() -> std::UnitResult
fn Window.GetEventInfo() -> std::Result<EventInfo>
fn Window.GetEvent(index: i32) -> std::Result<WindowEvent>
fn Window.GetDropPath(index: i32) -> std::Result<string>
fn Window.GetClientApi() -> std::Result<ClientApi>
fn Window.GetMetrics() -> std::Result<WindowMetrics>
fn Window.SetIcons(images: view WindowIcon[]) -> std::UnitResult
fn Window.SetBorderless(monitorIndex: i32 = -1, workArea: bool = false) -> std::UnitResult
fn Window.GetMode() -> std::Result<WindowMode>
fn Window.CenterOnMonitor(monitorIndex: i32 = -1) -> std::UnitResult
fn Window.GetMonitorIndex() -> std::Result<i32>
fn Window.GetContextInfo() -> std::Result<ContextInfo>
fn Window.IsExtensionSupported(name: string) -> std::Result<bool>
fn Window.GetInputModes() -> std::Result<InputModeState>
fn Window.SetLockKeyModifiers(enabled: bool) -> std::UnitResult
fn Window.GetEventSnapshot() -> std::Result<EventSnapshot>
fn CreateWindow(config: view WindowConfig) -> std::Result<Window>
```

## Input

```wio
fn InputState.GetKey(key: Key) -> std::Result<ButtonState>
fn InputState.GetMouseButton(button: MouseButton) -> std::Result<ButtonState>
fn InputState.IsKeyDown(key: Key) -> std::Result<bool>
fn InputState.IsKeyUp(key: Key) -> std::Result<bool>
fn InputState.IsKeyPressed(key: Key) -> std::Result<bool>
fn InputState.IsKeyReleased(key: Key) -> std::Result<bool>
fn InputState.IsKeyRepeated(key: Key) -> std::Result<bool>
fn InputState.IsMouseButtonDown(button: MouseButton) -> std::Result<bool>
fn InputState.IsMouseButtonUp(button: MouseButton) -> std::Result<bool>
fn InputState.IsMouseButtonPressed(button: MouseButton) -> std::Result<bool>
fn InputState.IsMouseButtonReleased(button: MouseButton) -> std::Result<bool>
fn InputState.GetModifiers() -> std::Result<Modifiers>
fn InputState.GetPointer() -> std::Result<PointerState>
fn InputState.GetCharacters() -> std::Result<CharacterInput>
```

## Platform

```wio
fn RawMouseMotionSupported() -> std::Result<bool>
fn GetMonitorCount() -> std::Result<i32>
fn GetMonitorName(index: i32 = -1) -> std::Result<string>
fn GetMonitorWorkArea(index: i32 = -1) -> std::Result<MonitorWorkArea>
fn GetMonitorPosition(index: i32 = -1) -> std::Result<WindowPosition>
fn GetMonitorPhysicalSize(index: i32 = -1) -> std::Result<WindowSize>
fn GetMonitorScale(index: i32 = -1) -> std::Result<ContentScale>
fn GetVideoModeCount(index: i32 = -1) -> std::Result<i32>
fn GetVideoMode(index: i32 = -1, modeIndex: i32 = -1) -> std::Result<VideoMode>
fn GetGamepad(index: i32 = 0) -> std::Result<GamepadState>
fn GetDeviceEventInfo() -> std::Result<DeviceEventInfo>
fn GetDeviceEvent(index: i32) -> std::Result<DeviceEvent>
fn GetJoystickInfo(slot: i32) -> std::Result<JoystickInfo>
fn GetJoystickName(slot: i32) -> std::Result<string>
fn GetJoystickGuid(slot: i32) -> std::Result<string>
fn UpdateGamepadMappings(mappings: string) -> std::UnitResult
fn GetKeyName(key: Key) -> std::Result<string>
fn GetScancodeName(scancode: i32) -> std::Result<string>
fn GetJoystickAxis(slot: i32, index: i32) -> std::Result<f32>
fn GetJoystickButton(slot: i32, index: i32) -> std::Result<bool>
fn GetJoystickHat(slot: i32, index: i32) -> std::Result<i32>
fn GetKeyScancode(key: Key) -> std::Result<i32>
fn GetPlatform() -> std::Result<PlatformKind>
fn GetClipboardText() -> std::Result<string>
fn SetClipboardText(text: string) -> std::UnitResult
fn GetGamepadName(index: i32 = 0) -> std::Result<string>
fn GetGamepadFrame(index: i32 = 0) -> std::Result<GamepadFrame>
fn IsGamepadButtonDown(frame: view GamepadFrame, button: GamepadButton) -> bool
fn IsGamepadButtonPressed(frame: view GamepadFrame, button: GamepadButton) -> bool
fn IsGamepadButtonReleased(frame: view GamepadFrame, button: GamepadButton) -> bool
fn GetDeviceEventSnapshot() -> std::Result<DeviceEventSnapshot>
fn GetMonitorInfo(index: i32 = -1) -> std::Result<MonitorInfo>
fn GetMonitors() -> std::Result<MonitorInfo[]>
fn GetVideoModes(index: i32 = -1) -> std::Result<VideoMode[]>
```

## Events

```wio
fn IsEvent(event: view WindowEvent, kind: WindowEventKind) -> bool
fn DecodeKeyEvent(event: view WindowEvent) -> std::Result<KeyEventData>
fn DecodeMouseButtonEvent(event: view WindowEvent) -> std::Result<MouseButtonEventData>
fn DecodeSizeEvent(event: view WindowEvent) -> std::Result<WindowSize>
fn DecodeMoveEvent(event: view WindowEvent) -> std::Result<WindowPosition>
fn DecodePointerEvent(event: view WindowEvent) -> std::Result<PointerEventData>
fn DecodeScaleEvent(event: view WindowEvent) -> std::Result<ContentScale>
fn DecodeCharacterEvent(event: view WindowEvent) -> std::Result<u32>
fn DecodeFileDropEvent(event: view WindowEvent) -> std::Result<FileDropEventData>
fn DecodeStateEvent(event: view WindowEvent) -> std::Result<bool>
```

## Types and configuration

See [Types.wio](wio/Types.wio), [InputTypes.wio](wio/InputTypes.wio) and [Events.wio](wio/Events.wio) for enum values and component field definitions. `WindowConfig` uses defaults and can be modified before `CreateWindow`. Native methods are not public contracts. The root library has no executable Entry.

## Optional application system

`EventPump` publishes input before application Update. Set `waitSeconds` to zero
for polling, or `(0, 1]` for a bounded idle wait. It does not initialize or shut
down the runtime, own windows, or render. Its public `Pump() -> std::UnitResult`
also permits explicit error handling outside automatic Update, which unwraps
errors. Do not also pump manually in the same frame.

The application's `[Start]` must call `Initialize` before creating windows.
`[Close]` must release GPU resources while their context is current, then close
windows and call `Shutdown`. System Start follows application Start; system
teardown precedes application Close, so the pump must remain non-owning.
See [the runnable application fixture](tests/application/Application.wio).
