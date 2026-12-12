#pragma once

// Keep this header private to WioWindow. GLFW never crosses the public Wio API.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <charconv>
#include <string_view>
#include <new>
#include <cmath>
#include <cstdint>
#include <limits>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace WioWindow::Native {
    using Id = std::uint64_t;
    using Code = std::int32_t;

    inline constexpr Code NotInitialized = -1;
    inline constexpr Code WrongThread = -2;
    inline constexpr Code InvalidWindow = -3;
    inline constexpr Code InvalidArgument = -4;
    inline constexpr Code NoContext = -5;
    inline constexpr Code UnknownFailure = -6;
    inline constexpr Code Unsupported = -7;
    inline constexpr Code OutOfMemory = -8;

    inline constexpr std::int32_t Down = 1;
    inline constexpr std::int32_t Pressed = 2;
    inline constexpr std::int32_t Released = 4;
    inline constexpr std::int32_t Repeated = 8;
    inline constexpr std::size_t CharacterCapacity = 256;

    struct InputFrame {
        std::array<std::int32_t, GLFW_KEY_LAST + 1> keys{};
        std::array<std::int32_t, GLFW_MOUSE_BUTTON_LAST + 1> buttons{};
        std::array<std::uint32_t, CharacterCapacity> characters{};
        std::size_t characterCount = 0;
        std::uint32_t droppedCharacters = 0;
        std::int32_t modifiers = 0;
        double deltaX = 0;
        double deltaY = 0;
        double scrollX = 0;
        double scrollY = 0;
    };

    // Stable public event tags; independent of GLFW callback constants.
    enum EventKind : std::int32_t {
        Moved = 1, Resized, FramebufferResized, CloseRequested, Refreshed,
        FocusChanged, Minimized, Maximized, ScaleChanged, CursorEntered,
        KeyChanged, MouseButtonChanged, CursorMoved, Scrolled, Character, FilesDropped
    };

    struct Event {
        std::int32_t kind = 0, a = 0, b = 0, c = 0, d = 0;
        double x = 0, y = 0;
    };

    inline constexpr std::size_t EventCapacity = 512;
    inline constexpr std::size_t DropPathCapacity = 64;
    inline constexpr std::size_t DropByteCapacity = 16384;

    struct EventFrame {
        std::array<Event, EventCapacity> events{};
        std::array<char, DropByteCapacity> pathBytes{};
        std::array<std::size_t, DropPathCapacity> pathOffsets{};
        std::size_t count = 0, pathCount = 0, bytesUsed = 0;
        std::uint32_t dropped = 0, droppedPaths = 0;
    };

    inline void CountDrop(std::uint32_t& value) {
        if (value != std::numeric_limits<std::uint32_t>::max()) ++value;
    }

    inline bool PushEvent(EventFrame& frame, Event event) {
        if (frame.count == EventCapacity) {
            CountDrop(frame.dropped);
            return false;
        }

        frame.events[frame.count++] = event;
        return true;
    }

    struct WindowRecord {
        GLFWwindow* window;
        bool openGL;
        bool abandoned = false;
        InputFrame pending{};
        InputFrame frame{};
        double cursorX = 0;
        double cursorY = 0;
        double frameX = 0;
        double frameY = 0;
        EventFrame pendingEvents{};
        EventFrame events{};
        GLFWcursor* cursor = nullptr;
        int restoreX = 0, restoreY = 0, restoreWidth = 0, restoreHeight = 0;
        bool hasRestore = false;
        bool borderless = false;
        bool restoreDecorated = true;
    };

    // Global hotplug notifications are separate from per-window input.
    struct DeviceEvent {
        std::int32_t kind = 0, slot = -1;
    };

    struct DeviceFrame {
        std::array<DeviceEvent, 128> events{};
        std::size_t count = 0;
        std::uint32_t dropped = 0;
    };

    struct GamepadFrame {
        bool connected = false;
        std::int32_t buttons = 0, pressed = 0, released = 0;
        float lx = 0, ly = 0, rx = 0, ry = 0, lt = -1, rt = -1;
    };

    struct State {
        std::mutex mutex;
        bool initialized = false;
        std::thread::id owner;
        Id next = 1; // Never reset on shutdown: old Wio wrappers cannot alias new windows.
        std::unordered_map<Id, WindowRecord> windows;
        DeviceFrame pendingDevices{}, devices{};
        std::uint64_t frameNumber = 0;
        std::array<GamepadFrame, 16> gamepads{};
    };

    inline State state;
    inline thread_local Code errorCode = 0;
    inline thread_local std::string errorText;

    inline Code Fail(Code code, const char* message) {
        errorCode = code;
        try {
            errorText = message;
        } catch (...) {
            errorText.clear();
        }

        return code;
    }

    inline Code LastCode() {
        return errorCode;
    }

    inline std::string LastMessage() {
        return errorText;
    }

    inline void BeginCall() {
        errorCode = 0;
        errorText = "";

        (void)glfwGetError(nullptr);
    }

    inline Code FinishCall() {
        const char* message = nullptr;
        const int code = glfwGetError(&message);

        return code ? Fail(code, message ? message : "GLFW error") : 0;
    }

    inline Code CheckOwner() {
        if (!state.initialized) return Fail(NotInitialized, "WioWindow is not initialized");
        if (state.owner != std::this_thread::get_id()) {
            return Fail(WrongThread, "Window operation must run on the initialization thread");
        }

        return 0;
    }

    inline WindowRecord* Find(Id id) {
        auto it = state.windows.find(id);

        return it == state.windows.end() || it->second.abandoned ? nullptr : &it->second;
    }

    inline void Destroy(GLFWwindow* window, GLFWcursor* cursor = nullptr) {
        if (glfwGetCurrentContext() == window) {
            glfwMakeContextCurrent(nullptr);
        }

        glfwDestroyWindow(window);
        if (cursor) {
            glfwDestroyCursor(cursor);
        }
    }

    inline void DrainAbandoned() {
        for (auto it = state.windows.begin(); it != state.windows.end();) {
            if (it->second.abandoned) {
                Destroy(it->second.window, it->second.cursor);
                it = state.windows.erase(it);
            } else {
                ++it;
            }
        }
    }

    // GLFW invokes these callbacks on the owner thread during GLFW calls.
    // The caller already holds state.mutex. Never lock or call Wio here.
    inline WindowRecord* CallbackRecord(GLFWwindow* window) {
        return static_cast<WindowRecord*>(glfwGetWindowUserPointer(window));
    }

    inline void Emit(GLFWwindow* window, Event event) {
        if (auto* record = CallbackRecord(window)) {
            PushEvent(record->pendingEvents, event);
        }
    }

    inline void OnMove(GLFWwindow* w, int x, int y) {
        Emit(w, {Moved, x, y});
    }
    inline void OnResize(GLFWwindow* w, int x, int y) {
        Emit(w, {Resized, x, y});
    }
    inline void OnFramebuffer(GLFWwindow* w, int x, int y) {
        Emit(w, {FramebufferResized, x, y});
    }
    inline void OnClose(GLFWwindow* w) {
        Emit(w, {CloseRequested});
    }
    inline void OnRefresh(GLFWwindow* w) {
        Emit(w, {Refreshed});
    }
    inline void OnFocus(GLFWwindow* w, int value) {
        Emit(w, {FocusChanged, value});
    }
    inline void OnMinimize(GLFWwindow* w, int value) {
        Emit(w, {Minimized, value});
    }
    inline void OnMaximize(GLFWwindow* w, int value) {
        Emit(w, {Maximized, value});
    }
    inline void OnScale(GLFWwindow* w, float x, float y) {
        Emit(w, {ScaleChanged, 0, 0, 0, 0, x, y});
    }
    inline void OnCursorEnter(GLFWwindow* w, int value) {
        Emit(w, {CursorEntered, value});
    }

    inline void OnDrop(GLFWwindow* w, int count, const char** paths) {
        auto* record = CallbackRecord(w);
        if (!record || count <= 0 || !paths) return;

        auto& frame = record->pendingEvents;
        const auto start = frame.pathCount;
        if (frame.count == EventCapacity) {
            CountDrop(frame.dropped);
            for (int i = 0; i < count; ++i) { CountDrop(frame.droppedPaths); }
            return;
        }

        for (int i = 0; i < count; ++i) {
            if (!paths[i] || frame.pathCount == DropPathCapacity) {
                CountDrop(frame.droppedPaths);
                continue;
            }

            const auto len = std::strlen(paths[i]) + 1;
            if (len > DropByteCapacity - frame.bytesUsed) {
                CountDrop(frame.droppedPaths);
                continue;
            }

            frame.pathOffsets[frame.pathCount++] = frame.bytesUsed;
            std::memcpy(frame.pathBytes.data() + frame.bytesUsed, paths[i], len);
            frame.bytesUsed += len;
        }

        PushEvent(frame, {FilesDropped, static_cast<int>(start),
            static_cast<int>(frame.pathCount - start), count});
    }

    inline void RecordAction(std::int32_t& bits, int action) {
        if (action == GLFW_PRESS) {
            bits |= Down | Pressed;
        } else if (action == GLFW_RELEASE) {
            bits = (bits & ~Down) | Released;
        } else if (action == GLFW_REPEAT) {
            bits |= Down | Repeated;
        }
    }

    inline void OnKey(GLFWwindow* window, int key, int scancode, int action, int modifiers) {
        auto* record = CallbackRecord(window);

        if (!record) return;

        record->pending.modifiers = modifiers;
        PushEvent(record->pendingEvents, {KeyChanged, key, scancode, action, modifiers});

        if (key < 0 || key > GLFW_KEY_LAST) return;

        RecordAction(record->pending.keys[static_cast<std::size_t>(key)], action);
    }

    inline void OnMouseButton(GLFWwindow* window, int button, int action, int modifiers) {
        auto* record = CallbackRecord(window);

        if (!record) return;

        record->pending.modifiers = modifiers;
        PushEvent(record->pendingEvents, {MouseButtonChanged, button, action, modifiers});

        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return;

        RecordAction(record->pending.buttons[static_cast<std::size_t>(button)], action);
    }

    inline void OnCursor(GLFWwindow* window, double x, double y) {
        auto* record = CallbackRecord(window);

        if (!record) return;

        PushEvent(record->pendingEvents, {CursorMoved, 0, 0, 0, 0, x, y});
        record->pending.deltaX += x - record->cursorX;
        record->pending.deltaY += y - record->cursorY;
        record->cursorX = x;
        record->cursorY = y;
    }

    inline void OnScroll(GLFWwindow* window, double x, double y) {
        auto* record = CallbackRecord(window);

        if (!record) return;

        PushEvent(record->pendingEvents, {Scrolled, 0, 0, 0, 0, x, y});
        record->pending.scrollX += x;
        record->pending.scrollY += y;
    }

    inline void OnCharacter(GLFWwindow* window, unsigned int scalar) {
        auto* record = CallbackRecord(window);

        if (!record) return;

        if (scalar > 0x10ffffu || (scalar >= 0xd800u && scalar <= 0xdfffu)) return;
        PushEvent(record->pendingEvents, {Character, static_cast<std::int32_t>(scalar)});
        auto& input = record->pending;

        if (input.characterCount == CharacterCapacity) {
            if (input.droppedCharacters != std::numeric_limits<std::uint32_t>::max()) {
                ++input.droppedCharacters;
            }

            return;
        }

        input.characters[input.characterCount++] = scalar;
    }

    inline void AttachInput(WindowRecord& record) {
        auto* window = record.window;
        glfwGetCursorPos(window, &record.cursorX, &record.cursorY);
        record.frameX = record.cursorX;
        record.frameY = record.cursorY;

        glfwSetWindowUserPointer(window, &record);
        glfwSetInputMode(window, GLFW_LOCK_KEY_MODS, GLFW_TRUE);
        glfwSetKeyCallback(window, OnKey);
        glfwSetMouseButtonCallback(window, OnMouseButton);
        glfwSetCursorPosCallback(window, OnCursor);
        glfwSetScrollCallback(window, OnScroll);
        glfwSetCharCallback(window, OnCharacter);
        glfwSetWindowPosCallback(window, OnMove);
        glfwSetWindowSizeCallback(window, OnResize);
        glfwSetFramebufferSizeCallback(window, OnFramebuffer);
        glfwSetWindowCloseCallback(window, OnClose);
        glfwSetWindowRefreshCallback(window, OnRefresh);
        glfwSetWindowFocusCallback(window, OnFocus);
        glfwSetWindowIconifyCallback(window, OnMinimize);
        glfwSetWindowMaximizeCallback(window, OnMaximize);
        glfwSetWindowContentScaleCallback(window, OnScale);
        glfwSetCursorEnterCallback(window, OnCursorEnter);
        glfwSetDropCallback(window, OnDrop);
    }

    inline void PublishInput(WindowRecord& record) {
        auto& pending = record.pending;
        record.frame = pending;
        auto& queue = record.pendingEvents;
        auto& published = record.events;
        for (std::size_t i = 0; i < queue.count; ++i) {
            published.events[i] = queue.events[i];
        }
        for (std::size_t i = 0; i < queue.pathCount; ++i) {
            published.pathOffsets[i] = queue.pathOffsets[i];
        }
        std::memcpy(published.pathBytes.data(), queue.pathBytes.data(), queue.bytesUsed);
        published.count = queue.count;
        published.pathCount = queue.pathCount;
        published.bytesUsed = queue.bytesUsed;
        published.dropped = queue.dropped;
        published.droppedPaths = queue.droppedPaths;
        queue.count = queue.pathCount = queue.bytesUsed = 0;
        queue.dropped = queue.droppedPaths = 0;
        record.frameX = record.cursorX;
        record.frameY = record.cursorY;

        for (auto& key : pending.keys) {
            key &= Down;
        }

        for (auto& button : pending.buttons) {
            button &= Down;
        }

        pending.characterCount = 0;
        pending.droppedCharacters = 0;
        pending.deltaX = 0;
        pending.deltaY = 0;
        pending.scrollX = 0;
        pending.scrollY = 0;
    }

    inline void PushDevice(std::int32_t kind, std::int32_t slot) {
        auto& frame = state.pendingDevices;
        if (frame.count == frame.events.size()) {
            CountDrop(frame.dropped);
            return;
        }
        frame.events[frame.count++] = {kind, slot};
    }

    inline void OnJoystick(int jid, int event) {
        PushDevice(event == GLFW_CONNECTED ? 1 : 2, jid - GLFW_JOYSTICK_1);
    }

    inline void OnMonitor(GLFWmonitor*, int event) {
        // An unplugged monitor pointer cannot be kept. Re-enumerate monitors.
        PushDevice(event == GLFW_CONNECTED ? 3 : 4, -1);
    }

    inline void PublishGamepads() {
        for (int slot = 0; slot < 16; ++slot) {
            auto& previous = state.gamepads[static_cast<std::size_t>(slot)];
            GamepadFrame next{};
            GLFWgamepadstate pad{};
            next.connected = glfwGetGamepadState(GLFW_JOYSTICK_1 + slot, &pad) != 0;
            if (next.connected) {
                for (int i = 0; i <= GLFW_GAMEPAD_BUTTON_LAST; ++i) {
                    if (pad.buttons[i] == GLFW_PRESS) next.buttons |= 1 << i;
                }
                next.lx = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
                next.ly = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
                next.rx = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_X];
                next.ry = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
                next.lt = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER];
                next.rt = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER];
            }
            next.pressed = next.buttons & ~previous.buttons;
            next.released = previous.buttons & ~next.buttons;
            previous = next;
        }
    }

    inline void PublishAllInput() {
        PublishGamepads();
        if (state.frameNumber != std::numeric_limits<std::uint64_t>::max()) ++state.frameNumber;
        state.devices = state.pendingDevices;
        state.pendingDevices = {};
        for (auto& [id, record] : state.windows) {
            PublishInput(record);
        }
    }

    inline bool IsInitialized() {
        std::lock_guard lock(state.mutex);

        return state.initialized;
    }

    inline int PlatformConstant(int platform) {
        constexpr int platforms[] = {GLFW_ANY_PLATFORM, GLFW_PLATFORM_WIN32, GLFW_PLATFORM_COCOA,
            GLFW_PLATFORM_X11, GLFW_PLATFORM_WAYLAND, GLFW_PLATFORM_NULL};
        return platform >= 0 && platform < 6 ? platforms[platform] : -1;
    }

    inline Code IsPlatformSupported(std::int32_t platform, bool& supported) {
        const int native = PlatformConstant(platform);
        if (native < 0 || platform == 0) return Fail(InvalidArgument, "Select a concrete platform");
        std::lock_guard lock(state.mutex);
        BeginCall();
        supported = glfwPlatformSupported(native) != 0;
        return FinishCall();
    }

    inline Code InitializeForPlatform(std::int32_t platform) {
        std::lock_guard lock(state.mutex);

        BeginCall();

        const int native = PlatformConstant(platform);
        if (native < 0) return Fail(InvalidArgument, "Invalid platform");
        if (state.initialized) {
            if (auto code = CheckOwner()) return code;
            if (platform != 0 && glfwGetPlatform() != native) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Cannot change platform while initialized");
            }
            return FinishCall();
        }
        if (platform != 0 && !glfwPlatformSupported(native)) {
            if (auto code = FinishCall()) return code;
            return Fail(Unsupported, "GLFW platform not compiled in");
        }
        glfwInitHint(GLFW_PLATFORM, native);
        if (auto code = FinishCall()) return code;

        if (!glfwInit()) {
            auto code = FinishCall();
            return code ? code : Fail(UnknownFailure, "glfwInit failed");
        }

        state.pendingDevices = {};
        state.devices = {};
        glfwSetJoystickCallback(OnJoystick);
        glfwSetMonitorCallback(OnMonitor);
        if (auto code = FinishCall()) {
            glfwTerminate();
            return code;
        }
        state.frameNumber = 0;
        state.gamepads = {};
        state.owner = std::this_thread::get_id();
        state.initialized = true;

        return 0;
    }

    inline Code Initialize() {
        return InitializeForPlatform(0);
    }

    inline Code Shutdown() {
        std::lock_guard lock(state.mutex);

        BeginCall();

        if (!state.initialized) return 0;
        if (auto code = CheckOwner()) return code;

        for (auto& [id, record] : state.windows) {
            Destroy(record.window, record.cursor);
        }

        state.windows.clear();
        glfwSetJoystickCallback(nullptr);
        glfwSetMonitorCallback(nullptr);
        glfwTerminate();
        state.devices = {};
        state.pendingDevices = {};

        state.initialized = false;
        state.gamepads = {};
        state.owner = {};

        return FinishCall();
    }

    inline Id CreateWindow(
        std::int32_t width, std::int32_t height, const std::string& title,
        bool resizable, bool visible, bool openGL,
        std::int32_t major, std::int32_t minor, bool debugContext,
        bool decorated = true, bool floating = false, bool maximized = false,
        bool focused = true, bool transparent = false, bool focusOnShow = true,
        std::int32_t samples = 0, std::int32_t profile = 1,
        bool forwardCompatible = true, bool srgb = false, bool doubleBuffer = true,
        std::int32_t redBits = 8, std::int32_t greenBits = 8, std::int32_t blueBits = 8,
        std::int32_t alphaBits = 8, std::int32_t depthBits = 24, std::int32_t stencilBits = 8,
        bool scaleToMonitor = false, bool scaleFramebuffer = true, Id shareContext = 0) {
        std::lock_guard lock(state.mutex);

        if (CheckOwner()) return 0;

        const auto validBits = [](int bits) { return bits >= -1; };
        if (width <= 0 || height <= 0 || samples < 0 || title.find('\0') != std::string::npos ||
            (openGL && (major < 1 || minor < 0 || profile < 0 || profile > 2 ||
                (profile != 0 && (major < 3 || (major == 3 && minor < 2))) ||
                (forwardCompatible && major < 3) || (forwardCompatible && profile == 2) ||
                !validBits(redBits) || !validBits(greenBits) || !validBits(blueBits) ||
                !validBits(alphaBits) || !validBits(depthBits) || !validBits(stencilBits)))) {
            Fail(InvalidArgument, "Invalid window dimensions or OpenGL version");
            return 0;
        }

        if (state.next == std::numeric_limits<Id>::max()) {
            Fail(UnknownFailure, "Window ID space exhausted");
            return 0;
        }

        GLFWwindow* share = nullptr;
        if (shareContext != 0) {
            auto* record = Find(shareContext);
            if (!record) { Fail(InvalidWindow, "Shared context window is invalid"); return 0; }
            if (!openGL || !record->openGL) { Fail(NoContext, "Context sharing requires two OpenGL windows"); return 0; }
            share = record->window;
        }

        BeginCall();

        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_RESIZABLE, resizable ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_CLIENT_API, openGL ? GLFW_OPENGL_API : GLFW_NO_API);
        glfwWindowHint(GLFW_DECORATED, decorated ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_FLOATING, floating ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_MAXIMIZED, maximized ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUSED, focused ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, transparent ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUS_ON_SHOW, focusOnShow ? GLFW_TRUE : GLFW_FALSE);

        glfwWindowHint(GLFW_SCALE_TO_MONITOR, scaleToMonitor ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_SCALE_FRAMEBUFFER, scaleFramebuffer ? GLFW_TRUE : GLFW_FALSE);

        if (openGL) {
            glfwWindowHint(GLFW_RED_BITS, redBits);
            glfwWindowHint(GLFW_GREEN_BITS, greenBits);
            glfwWindowHint(GLFW_BLUE_BITS, blueBits);
            glfwWindowHint(GLFW_ALPHA_BITS, alphaBits);
            glfwWindowHint(GLFW_DEPTH_BITS, depthBits);
            glfwWindowHint(GLFW_STENCIL_BITS, stencilBits);
            glfwWindowHint(GLFW_SRGB_CAPABLE, srgb ? GLFW_TRUE : GLFW_FALSE);
            glfwWindowHint(GLFW_DOUBLEBUFFER, doubleBuffer ? GLFW_TRUE : GLFW_FALSE);
            glfwWindowHint(GLFW_SAMPLES, samples);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, major);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, minor);
            constexpr int profiles[] = {GLFW_OPENGL_ANY_PROFILE, GLFW_OPENGL_CORE_PROFILE, GLFW_OPENGL_COMPAT_PROFILE};
            glfwWindowHint(GLFW_OPENGL_PROFILE, profiles[profile]);
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, forwardCompatible ? GLFW_TRUE : GLFW_FALSE);
            glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, debugContext ? GLFW_TRUE : GLFW_FALSE);
        }

        if (FinishCall()) return 0;
        auto* window = glfwCreateWindow(width, height, title.c_str(), nullptr, share);
        auto code = FinishCall();

        if (!window || code) {
            if (window) {
                Destroy(window);
            }

            if (!code) {
                Fail(UnknownFailure, "glfwCreateWindow failed");
            }

            return 0;
        }

        const auto id = state.next++;

        try {
            auto [it, inserted] = state.windows.emplace(id, WindowRecord{window, openGL});
            AttachInput(it->second);

            if (FinishCall()) {
                Destroy(window);
                state.windows.erase(it);

                return 0;
            }
        } catch (const std::bad_alloc&) {
            Destroy(window);
            state.windows.erase(id);
            Fail(OutOfMemory, "Window allocation failed");
            return 0;
        } catch (...) {
            Destroy(window);
            state.windows.erase(id);
            Fail(UnknownFailure, "Window registration failed");
            return 0;
        }

        return id;
    }

    inline bool IsAlive(Id id) {
        std::lock_guard lock(state.mutex);

        return state.initialized && Find(id) != nullptr;
    }

    // Explicit close is checked, owner-thread-only and idempotent for stale IDs.
    inline Code Close(Id id) {
        std::lock_guard lock(state.mutex);
        auto it = state.windows.find(id);

        BeginCall();

        if (it == state.windows.end()) return 0;
        if (auto code = CheckOwner()) return code;

        Destroy(it->second.window, it->second.cursor);
        state.windows.erase(it);

        return FinishCall();
    }

    // RC may release the last wrapper on another thread. Never call GLFW there.
    // Always defer to the owner, including when released from the owner itself.
    inline void Abandon(Id id) {
        std::lock_guard lock(state.mutex);
        auto it = state.windows.find(id);

        if (it != state.windows.end()) {
            it->second.abandoned = true;
        }
    }

    inline Code PollEvents() {
        std::lock_guard lock(state.mutex);

        if (auto code = CheckOwner()) return code;

        BeginCall();

        DrainAbandoned();
        if (auto code = FinishCall()) return code;
        glfwPollEvents();
        const auto pollCode = FinishCall();
        PublishAllInput();
        if (pollCode) { (void)glfwGetError(nullptr); return pollCode; }
        return FinishCall();
    }

    inline Code WaitEvents(double seconds) {
        if (!std::isfinite(seconds) || seconds <= 0.0 || seconds > 1.0) {
            return Fail(InvalidArgument, "WaitEvents requires seconds in (0, 1]");
        }
        std::unique_lock lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        DrainAbandoned();
        if (auto code = FinishCall()) return code;
        // Only the owner can mutate registry structure or dispatch GLFW callbacks.
        // Workers can mark abandoned records or post an empty event during wait.
        lock.unlock();
        glfwWaitEventsTimeout(seconds);
        lock.lock();
        const auto waitCode = FinishCall();
        DrainAbandoned();
        // Consume cleanup errors before sampling devices, preserve the first failure.
        if (waitCode) {
            (void)glfwGetError(nullptr);
            PublishAllInput();
            (void)glfwGetError(nullptr);
            return waitCode;
        }
        const auto cleanupCode = FinishCall();
        PublishAllInput();
        if (cleanupCode) { (void)glfwGetError(nullptr); return cleanupCode; }
        return FinishCall();
    }

    inline Code PostEmptyEvent() {
        std::lock_guard lock(state.mutex);
        if (!state.initialized) return Fail(NotInitialized, "WioWindow is not initialized");
        BeginCall();
        glfwPostEmptyEvent();
        return FinishCall();
    }

    inline Code GetWindowCount(std::int32_t& count) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        std::size_t live = 0;
        for (const auto& [id, record] : state.windows) { if (!record.abandoned) ++live; }
        if (live > static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()))
            return Fail(UnknownFailure, "Window count exceeds i32");
        count = static_cast<std::int32_t>(live);
        return FinishCall();
    }

    inline Code GetFrameNumber(std::uint64_t& number) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        number = state.frameNumber;
        return FinishCall();
    }

    // User callbacks must be dispatched outside this native lock boundary.
    template<class F>
    inline Code WithWindow(Id id, F&& function) {
        std::lock_guard lock(state.mutex);

        if (auto code = CheckOwner()) return code;

        auto* record = Find(id);
        if (!record) return Fail(InvalidWindow, "Window is closed or invalid");

        BeginCall();

        if (auto code = function(*record)) return code;

        return FinishCall();
    }

    inline Code GetKeyBits(Id id, std::int32_t key, std::int32_t& bits) {
        if (key < 0 || key > GLFW_KEY_LAST) return Fail(InvalidArgument, "Invalid key code");

        return WithWindow(id, [&](auto& record) -> Code {
            bits = record.frame.keys[static_cast<std::size_t>(key)];

            return 0;
        });
    }

    inline Code GetMouseBits(Id id, std::int32_t button, std::int32_t& bits) {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return Fail(InvalidArgument, "Invalid mouse button");

        return WithWindow(id, [&](auto& record) -> Code {
            bits = record.frame.buttons[static_cast<std::size_t>(button)];

            return 0;
        });
    }

    inline Code GetModifiers(Id id, std::int32_t& bits) {
        return WithWindow(id, [&](auto& record) -> Code {
            bits = record.frame.modifiers;

            return 0;
        });
    }

    inline Code GetPointer(Id id, double& x, double& y, double& dx, double& dy, double& sx, double& sy) {
        return WithWindow(id, [&](auto& record) -> Code {
            x = record.frameX;
            y = record.frameY;
            dx = record.frame.deltaX;
            dy = record.frame.deltaY;
            sx = record.frame.scrollX;
            sy = record.frame.scrollY;

            return 0;
        });
    }

    inline Code GetCharacterCount(Id id, std::int32_t& count, std::uint32_t& dropped) {
        return WithWindow(id, [&](auto& record) -> Code {
            count = static_cast<std::int32_t>(record.frame.characterCount);
            dropped = record.frame.droppedCharacters;

            return 0;
        });
    }

    inline Code GetCharacter(Id id, std::int32_t index, std::uint32_t& scalar) {
        return WithWindow(id, [&](auto& record) -> Code {
            if (index < 0 || static_cast<std::size_t>(index) >= record.frame.characterCount) {
                return Fail(InvalidArgument, "Character index out of range");
            }

            scalar = record.frame.characters[static_cast<std::size_t>(index)];

            return 0;
        });
    }

    inline Code ShouldClose(Id id, bool& result) {
        return WithWindow(id, [&](auto& r) -> Code {
            result = glfwWindowShouldClose(r.window) != 0;

            return 0;
        });
    }

    inline Code RequestClose(Id id) {
        return WithWindow(id, [](auto& r) -> Code {
            if (!glfwWindowShouldClose(r.window)) {
                glfwSetWindowShouldClose(r.window, GLFW_TRUE);
                PushEvent(r.pendingEvents, {CloseRequested});
            }

            return 0;
        });
    }

    inline Code SetTitle(Id id, const std::string& title) {
        if (title.find('\0') != std::string::npos) return Fail(InvalidArgument, "Title contains NUL");

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowTitle(r.window, title.c_str());

            return 0;
        });
    }

    inline Code GetSize(Id id, std::int32_t& width, std::int32_t& height) {
        return WithWindow(id, [&](auto& r) -> Code {
            int w = 0, h = 0;
            glfwGetWindowSize(r.window, &w, &h);

            width = w;
            height = h;

            return 0;
        });
    }

    inline Code GetFramebufferSize(Id id, std::int32_t& width, std::int32_t& height) {
        return WithWindow(id, [&](auto& r) -> Code {
            int w = 0, h = 0;
            glfwGetFramebufferSize(r.window, &w, &h);

            width = w;
            height = h;

            return 0;
        });
    }

    inline Code SetSize(Id id, std::int32_t width, std::int32_t height) {
        if (width <= 0 || height <= 0) return Fail(InvalidArgument, "Window size must be positive");

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowSize(r.window, width, height);

            return 0;
        });
    }

    inline Code GetPosition(Id id, std::int32_t& x, std::int32_t& y) {
        return WithWindow(id, [&](auto& r) -> Code {
            int a = 0, b = 0;
            glfwGetWindowPos(r.window, &a, &b);

            x = a;
            y = b;

            return 0;
        });
    }

    inline Code SetPosition(Id id, std::int32_t x, std::int32_t y) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowPos(r.window, x, y);

            return 0;
        });
    }

    inline Code GetContentScale(Id id, float& x, float& y) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwGetWindowContentScale(r.window, &x, &y);

            return 0;
        });
    }

    inline Code MakeContextCurrent(Id id) {
        return WithWindow(id, [](auto& r) -> Code {
            if (!r.openGL) return Fail(NoContext, "Window has no OpenGL context");

            glfwMakeContextCurrent(r.window);

            return 0;
        });
    }

    inline Code SwapBuffers(Id id) {
        return WithWindow(id, [](auto& r) -> Code {
            if (!r.openGL || glfwGetCurrentContext() != r.window) {
                return Fail(NoContext, "Window OpenGL context is not current");
            }

            glfwSwapBuffers(r.window);

            return 0;
        });
    }

    inline Code SetSwapInterval(Id id, std::int32_t interval) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.openGL || glfwGetCurrentContext() != r.window) {
                return Fail(NoContext, "Window OpenGL context is not current");
            }

            glfwSwapInterval(interval);

            return 0;
        });
    }

    inline Code Show(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwShowWindow(r.window);
            return 0;
        });
    }

    inline Code Hide(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwHideWindow(r.window);
            return 0;
        });
    }

    inline Code Focus(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwFocusWindow(r.window);
            return 0;
        });
    }

    inline Code Minimize(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwIconifyWindow(r.window);
            return 0;
        });
    }

    inline Code Maximize(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwMaximizeWindow(r.window);
            return 0;
        });
    }

    inline Code Restore(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwRestoreWindow(r.window);
            return 0;
        });
    }

    inline Code RequestAttention(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwRequestWindowAttention(r.window);
            return 0;
        });
    }

    inline Code CancelClose(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowShouldClose(r.window, GLFW_FALSE);
            return 0;
        });
    }

    inline Code GetWindowFlags(Id id, std::int32_t& bits) {
        return WithWindow(id, [&](auto& r) -> Code {
            bits = 0;
            if (glfwGetWindowAttrib(r.window, GLFW_VISIBLE)) bits |= 1;
            if (glfwGetWindowAttrib(r.window, GLFW_FOCUSED)) bits |= 2;
            if (glfwGetWindowAttrib(r.window, GLFW_ICONIFIED)) bits |= 4;
            if (glfwGetWindowAttrib(r.window, GLFW_MAXIMIZED)) bits |= 8;
            if (glfwGetWindowAttrib(r.window, GLFW_RESIZABLE)) bits |= 16;
            if (glfwGetWindowAttrib(r.window, GLFW_DECORATED)) bits |= 32;
            if (glfwGetWindowAttrib(r.window, GLFW_FLOATING)) bits |= 64;
            if (glfwGetWindowAttrib(r.window, GLFW_HOVERED)) bits |= 128;
            if (glfwGetWindowMonitor(r.window)) bits |= 256;
            if (glfwGetWindowAttrib(r.window, GLFW_TRANSPARENT_FRAMEBUFFER)) bits |= 512;
            if (glfwGetWindowAttrib(r.window, GLFW_AUTO_ICONIFY)) bits |= 1024;
            if (glfwGetWindowAttrib(r.window, GLFW_FOCUS_ON_SHOW)) bits |= 2048;
            if (glfwGetWindowAttrib(r.window, GLFW_MOUSE_PASSTHROUGH)) bits |= 4096;
            return 0;
        });
    }

    inline Code SetResizable(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAttrib(r.window, GLFW_RESIZABLE, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetDecorated(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (r.borderless) return Fail(InvalidArgument, "Restore windowed mode before changing decorations");
            glfwSetWindowAttrib(r.window, GLFW_DECORATED, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetFloating(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAttrib(r.window, GLFW_FLOATING, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetAutoIconify(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAttrib(r.window, GLFW_AUTO_ICONIFY, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetFocusOnShow(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAttrib(r.window, GLFW_FOCUS_ON_SHOW, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetMousePassthrough(Id id, bool value) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAttrib(r.window, GLFW_MOUSE_PASSTHROUGH, value ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code SetOpacity(Id id, float opacity) {
        if (!std::isfinite(opacity) || opacity < 0 || opacity > 1) return Fail(InvalidArgument, "Opacity must be in [0, 1]");

        return WithWindow(id, [&](auto& r) -> Code {
            if (glfwGetWindowAttrib(r.window, GLFW_TRANSPARENT_FRAMEBUFFER)) {
                return Fail(Unsupported, "Whole-window opacity cannot be combined with framebuffer transparency");
            }
            glfwSetWindowOpacity(r.window, opacity);
            return 0;
        });
    }

    inline Code GetOpacity(Id id, float& opacity) {
        return WithWindow(id, [&](auto& r) -> Code {
            opacity = glfwGetWindowOpacity(r.window);
            return 0;
        });
    }

    inline Code GetFrameExtents(Id id, std::int32_t& left, std::int32_t& top, std::int32_t& right, std::int32_t& bottom) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwGetWindowFrameSize(r.window, &left, &top, &right, &bottom);
            return 0;
        });
    }

    inline Code SetSizeLimits(Id id, std::int32_t minW, std::int32_t minH, std::int32_t maxW, std::int32_t maxH) {
        const auto valid = [](int v) { return v == -1 || v > 0; };
        if (!valid(minW) || !valid(minH) || !valid(maxW) || !valid(maxH) ||
            (minW != -1 && maxW != -1 && minW > maxW) ||
            (minH != -1 && maxH != -1 && minH > maxH)) {
            return Fail(InvalidArgument, "Invalid size limits");
        }

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowSizeLimits(r.window, minW, minH, maxW, maxH);
            return 0;
        });
    }

    inline Code SetAspectRatio(Id id, std::int32_t width, std::int32_t height) {
        if (!((width == -1 && height == -1) || (width > 0 && height > 0))) return Fail(InvalidArgument, "Invalid aspect ratio");

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowAspectRatio(r.window, width, height);
            return 0;
        });
    }

    inline std::string GetTitle(Id id) {
        std::string value;
        WithWindow(id, [&](auto& r) -> Code {
            const char* text = glfwGetWindowTitle(r.window);
            if (text) {
                try { value = text; } catch (...) { return Fail(OutOfMemory, "String allocation failed"); }
            } else {
                if (auto code = FinishCall()) return code;
                return Fail(UnknownFailure, "No text available");
            }
            return 0;
        });

        return value;
    }

    inline std::string GetClipboard(Id id) {
        std::string value;
        WithWindow(id, [&](auto& r) -> Code {
            const char* text = glfwGetClipboardString(r.window);
            if (text) {
                try { value = text; } catch (...) { return Fail(OutOfMemory, "String allocation failed"); }
            } else {
                if (auto code = FinishCall()) return code;
                return Fail(UnknownFailure, "No text available");
            }
            return 0;
        });

        return value;
    }

    inline Code SetClipboard(Id id, const std::string& text) {
        if (text.find('\0') != std::string::npos) return Fail(InvalidArgument, "Clipboard text contains NUL");

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetClipboardString(r.window, text.c_str());
            return 0;
        });
    }

    inline Code SetCursorMode(Id id, std::int32_t mode) {
        constexpr int modes[] = {GLFW_CURSOR_NORMAL, GLFW_CURSOR_HIDDEN, GLFW_CURSOR_DISABLED, GLFW_CURSOR_CAPTURED};
        if (mode < 0 || mode >= 4) return Fail(InvalidArgument, "Invalid cursor mode");

        return WithWindow(id, [&](auto& r) -> Code {
            if (mode != 2 && glfwGetInputMode(r.window, GLFW_RAW_MOUSE_MOTION)) {
                glfwSetInputMode(r.window, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
                if (auto code = FinishCall()) return code;
            }
            glfwSetInputMode(r.window, GLFW_CURSOR, modes[mode]);
            return 0;
        });
    }

    inline Code SetCursorShape(Id id, std::int32_t shape) {
        constexpr int shapes[] = {0, GLFW_ARROW_CURSOR, GLFW_IBEAM_CURSOR, GLFW_CROSSHAIR_CURSOR,
            GLFW_POINTING_HAND_CURSOR, GLFW_RESIZE_EW_CURSOR, GLFW_RESIZE_NS_CURSOR,
            GLFW_RESIZE_NWSE_CURSOR, GLFW_RESIZE_NESW_CURSOR, GLFW_RESIZE_ALL_CURSOR, GLFW_NOT_ALLOWED_CURSOR};
        if (shape < 0 || shape >= 11) return Fail(InvalidArgument, "Invalid cursor shape");

        return WithWindow(id, [&](auto& r) -> Code {
            GLFWcursor* next = shape == 0 ? nullptr : glfwCreateStandardCursor(shapes[shape]);
            if (auto code = FinishCall()) {
                if (next) glfwDestroyCursor(next);
                return code;
            }
            if (shape != 0 && !next) return Fail(UnknownFailure, "Cursor creation failed");
            glfwSetCursor(r.window, next);
            if (auto code = FinishCall()) {
                if (next) glfwDestroyCursor(next);
                return code;
            }
            if (r.cursor) glfwDestroyCursor(r.cursor);
            r.cursor = next;
            return 0;
        });
    }

    // RGBA8, tightly packed, row-major (top-left origin), 8 hex digits per pixel.
    // A text carrier uses the already existing string binding, not unqualified array ABI.
    inline Code DecodeImage(int width, int height, std::string_view hex,
                            std::vector<unsigned char>& pixels) {
        if (width <= 0 || height <= 0 || width > 1024 || height > 1024) {
            return Fail(InvalidArgument, "Image dimensions must be in [1, 1024]");
        }
        const auto bytes = static_cast<std::size_t>(width) * height * 4;
        if (hex.size() != bytes * 2) return Fail(InvalidArgument, "RGBA hex length mismatch");
        const auto nibble = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        try { pixels.resize(bytes); }
        catch (...) { return Fail(OutOfMemory, "Image allocation failed"); }
        for (std::size_t i = 0; i < bytes; ++i) {
            const int hi = nibble(hex[i * 2]);
            const int lo = nibble(hex[i * 2 + 1]);
            if (hi < 0 || lo < 0) return Fail(InvalidArgument, "Invalid RGBA hex digit");
            pixels[i] = static_cast<unsigned char>((hi << 4) | lo);
        }
        return 0;
    }

    inline Code SetIcon(Id id, std::int32_t width, std::int32_t height, const std::string& rgbaHex) {
        return WithWindow(id, [&](auto& r) -> Code {
            std::vector<unsigned char> pixels;
            if (auto code = DecodeImage(width, height, rgbaHex, pixels)) return code;
            GLFWimage image{width, height, pixels.data()};
            glfwSetWindowIcon(r.window, 1, &image);
            return 0;
        });
    }

    // Validates every image before changing the OS icon. Format: widthxheight:RGBAhex;...
    // Semicolon-separated entries; bounded total allocation and image count.
    inline Code SetIcons(Id id, const std::string& encoded, std::int32_t expectedCount = 0) {
        if (expectedCount < 0 || expectedCount > 16 || encoded.empty() || encoded.size() > 16 * 1024 * 1024)
            return Fail(InvalidArgument, "Icon set is empty or exceeds 16 MiB");
        return WithWindow(id, [&](auto& r) -> Code {
            std::array<std::vector<unsigned char>, 16> storage;
            std::array<GLFWimage, 16> images{};
            std::size_t count = 0;
            std::string_view rest(encoded);
            while (!rest.empty()) {
                if (count == images.size()) return Fail(InvalidArgument, "At most 16 icons are allowed");
                const auto end = rest.find(';');
                const auto entry = rest.substr(0, end);
                const auto x = entry.find('x');
                const auto colon = entry.find(':');
                if (x == std::string_view::npos || colon == std::string_view::npos || x == 0 || colon <= x + 1)
                    return Fail(InvalidArgument, "Malformed icon descriptor");
                int width = 0, height = 0;
                const auto* data = entry.data();
                const auto pw = std::from_chars(data, data + x, width);
                const auto ph = std::from_chars(data + x + 1, data + colon, height);
                if (pw.ec != std::errc{} || pw.ptr != data + x || ph.ec != std::errc{} || ph.ptr != data + colon)
                    return Fail(InvalidArgument, "Malformed icon dimensions");
                if (auto code = DecodeImage(width, height, entry.substr(colon + 1), storage[count])) return code;
                images[count] = GLFWimage{width, height, storage[count].data()};
                ++count;
                if (end == std::string_view::npos) break;
                rest.remove_prefix(end + 1);
                if (rest.empty()) return Fail(InvalidArgument, "Trailing icon delimiter");
            }
            if (expectedCount != 0 && count != static_cast<std::size_t>(expectedCount))
                return Fail(InvalidArgument, "Icon count mismatch");
            glfwSetWindowIcon(r.window, static_cast<int>(count), images.data());
            return 0;
        });
    }

    inline Code ResetIcon(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetWindowIcon(r.window, 0, nullptr);
            return 0;
        });
    }

    inline Code SetCustomCursor(Id id, std::int32_t width, std::int32_t height,
                                const std::string& rgbaHex, std::int32_t hotX, std::int32_t hotY) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (hotX < 0 || hotY < 0 || hotX >= width || hotY >= height) {
                return Fail(InvalidArgument, "Cursor hotspot outside image");
            }
            std::vector<unsigned char> pixels;
            if (auto code = DecodeImage(width, height, rgbaHex, pixels)) return code;
            GLFWimage image{width, height, pixels.data()};
            auto* next = glfwCreateCursor(&image, hotX, hotY);
            if (auto code = FinishCall()) {
                if (next) glfwDestroyCursor(next);
                return code;
            }
            if (!next) return Fail(UnknownFailure, "Cursor creation failed");
            glfwSetCursor(r.window, next);
            if (auto code = FinishCall()) {
                glfwDestroyCursor(next);
                return code;
            }
            if (r.cursor) glfwDestroyCursor(r.cursor);
            r.cursor = next;
            return 0;
        });
    }

    inline Code GetCursorMode(Id id, std::int32_t& mode) {
        return WithWindow(id, [&](auto& r) -> Code {
            switch (glfwGetInputMode(r.window, GLFW_CURSOR)) {
                case GLFW_CURSOR_NORMAL: mode = 0; break;
                case GLFW_CURSOR_HIDDEN: mode = 1; break;
                case GLFW_CURSOR_DISABLED: mode = 2; break;
                case GLFW_CURSOR_CAPTURED: mode = 3; break;
                default:
                    if (auto code = FinishCall()) return code;
                    return Fail(UnknownFailure, "Unknown cursor mode");
            }
            return 0;
        });
    }

    inline Code IsContextCurrent(Id id, bool& value) {
        return WithWindow(id, [&](auto& r) -> Code {
            value = r.openGL && glfwGetCurrentContext() == r.window;
            return 0;
        });
    }

    inline Code SetCursorPosition(Id id, double x, double y) {
        if (!std::isfinite(x) || !std::isfinite(y)) return Fail(InvalidArgument, "Invalid cursor position");

        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetCursorPos(r.window, x, y);
            return 0;
        });
    }

    inline Code SetRawMouseMotion(Id id, bool enabled) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (!glfwRawMouseMotionSupported()) return Fail(Unsupported, "Raw mouse motion unavailable");
            if (enabled && glfwGetInputMode(r.window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
                return Fail(InvalidArgument, "Raw motion requires disabled cursor mode");
            }
            glfwSetInputMode(r.window, GLFW_RAW_MOUSE_MOTION, enabled ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code RawMouseMotionSupported(bool& value) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        value = glfwRawMouseMotionSupported() != 0;
        return FinishCall();
    }

    // Called only while owner-thread registry lock is held. Index is an enumeration snapshot, not an identity.
    inline GLFWmonitor* SelectMonitor(int index) {
        if (index == -1) return glfwGetPrimaryMonitor();
        int count = 0;
        auto** monitors = glfwGetMonitors(&count);
        if (index < 0 || index >= count || !monitors) return nullptr;
        return monitors[index];
    }

    template<class F>
    inline Code WithMonitor(int index, F&& function) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        auto* monitor = SelectMonitor(index);
        if (!monitor) {
            if (auto code = FinishCall()) return code;
            return Fail(InvalidArgument, "Monitor is unavailable");
        }
        if (auto code = function(monitor)) return code;
        return FinishCall();
    }

    inline Code GetMonitorCount(std::int32_t& count) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        int size = 0;
        (void)glfwGetMonitors(&size);
        count = size;
        return FinishCall();
    }

    inline std::string GetMonitorName(std::int32_t index) {
        std::string value;
        WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            const char* name = glfwGetMonitorName(m);
            if (!name) {
                if (auto code = FinishCall()) return code;
                return Fail(UnknownFailure, "Monitor has no name");
            }
            try { value = name; } catch (...) { return Fail(OutOfMemory, "Monitor name allocation failed"); }
            return 0;
        });
        return value;
    }

    inline Code GetMonitorWorkArea(std::int32_t index, std::int32_t& x, std::int32_t& y, std::int32_t& width, std::int32_t& height) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            glfwGetMonitorWorkarea(m, &x, &y, &width, &height);
            return 0;
        });
    }

    inline Code GetMonitorPosition(std::int32_t index, std::int32_t& x, std::int32_t& y) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            glfwGetMonitorPos(m, &x, &y);
            return 0;
        });
    }

    inline Code GetMonitorPhysicalSize(std::int32_t index, std::int32_t& width, std::int32_t& height) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            glfwGetMonitorPhysicalSize(m, &width, &height);
            return 0;
        });
    }

    inline Code GetMonitorScale(std::int32_t index, float& x, float& y) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            glfwGetMonitorContentScale(m, &x, &y);
            return 0;
        });
    }

    inline Code GetVideoModeCount(std::int32_t index, std::int32_t& count) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            int size = 0;
            (void)glfwGetVideoModes(m, &size);
            count = size;
            return 0;
        });
    }

    inline Code GetVideoMode(std::int32_t index, std::int32_t modeIndex, std::int32_t& width, std::int32_t& height, std::int32_t& redBits, std::int32_t& greenBits, std::int32_t& blueBits, std::int32_t& refreshRate) {
        return WithMonitor(index, [&](GLFWmonitor* m) -> Code {
            const GLFWvidmode* mode = nullptr;
            if (modeIndex == -1) {
                mode = glfwGetVideoMode(m);
            } else {
                int count = 0;
                const auto* modes = glfwGetVideoModes(m, &count);
                if (modes && modeIndex >= 0 && modeIndex < count) mode = &modes[modeIndex];
            }
            if (!mode) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Video mode unavailable");
            }
            width = mode->width;
            height = mode->height;
            redBits = mode->redBits;
            greenBits = mode->greenBits;
            blueBits = mode->blueBits;
            refreshRate = mode->refreshRate;
            return 0;
        });
    }

    inline Code SaveWindowedBounds(WindowRecord& r) {
        if (r.hasRestore) return 0;
        glfwGetWindowPos(r.window, &r.restoreX, &r.restoreY);
        glfwGetWindowSize(r.window, &r.restoreWidth, &r.restoreHeight);
        r.restoreDecorated = glfwGetWindowAttrib(r.window, GLFW_DECORATED) != 0;
        if (auto code = FinishCall()) return code;
        if (r.restoreWidth <= 0 || r.restoreHeight <= 0)
            return Fail(InvalidArgument, "Windowed bounds are unavailable");
        r.hasRestore = true;
        return 0;
    }

    inline Code GetWindowMode(Id id, std::int32_t& mode) {
        return WithWindow(id, [&](auto& r) -> Code {
            mode = glfwGetWindowMonitor(r.window) ? 2 : (r.borderless ? 1 : 0);
            return 0;
        });
    }

    inline Code SetFullscreen(Id id, std::int32_t monitorIndex, std::int32_t width, std::int32_t height, std::int32_t refresh) {
        if (!((width == 0 && height == 0) || (width > 0 && height > 0)) || (refresh != -1 && refresh <= 0)) {
            return Fail(InvalidArgument, "Invalid fullscreen mode");
        }
        return WithWindow(id, [&](auto& r) -> Code {
            auto* monitor = SelectMonitor(monitorIndex);
            if (!monitor) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Monitor unavailable");
            }
            if (width == 0) {
                const auto* mode = glfwGetVideoMode(monitor);
                if (!mode) {
                    if (auto code = FinishCall()) return code;
                    return Fail(UnknownFailure, "No monitor video mode");
                }
                width = mode->width;
                height = mode->height;
                if (refresh == -1) refresh = mode->refreshRate;
            }
            if (auto code = FinishCall()) return code;
            if (auto code = SaveWindowedBounds(r)) return code;
            glfwSetWindowMonitor(r.window, monitor, 0, 0, width, height, refresh);
            return 0;
        });
    }

    inline Code SetBorderless(Id id, std::int32_t monitorIndex, bool workArea) {
        return WithWindow(id, [&](auto& r) -> Code {
            auto* monitor = SelectMonitor(monitorIndex);
            if (!monitor) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Monitor unavailable");
            }
            int x = 0, y = 0, width = 0, height = 0;
            if (workArea) {
                glfwGetMonitorWorkarea(monitor, &x, &y, &width, &height);
            } else {
                glfwGetMonitorPos(monitor, &x, &y);
                const auto* mode = glfwGetVideoMode(monitor);
                if (mode) { width = mode->width; height = mode->height; }
            }
            if (auto code = FinishCall()) return code;
            if (width <= 0 || height <= 0) return Fail(Unsupported, "Monitor bounds unavailable");
            if (auto code = SaveWindowedBounds(r)) return code;
            // Leave exclusive mode first, then apply decorations and geometry.
            if (glfwGetWindowMonitor(r.window)) {
                glfwSetWindowMonitor(r.window, nullptr, x, y, width, height, GLFW_DONT_CARE);
                if (auto code = FinishCall()) return code;
            }
            glfwSetWindowAttrib(r.window, GLFW_DECORATED, GLFW_FALSE);
            if (auto code = FinishCall()) return code;
            r.borderless = true;
            glfwSetWindowMonitor(r.window, nullptr, x, y, width, height, GLFW_DONT_CARE);
            return 0;
        });
    }

    inline Code SetWindowedBounds(WindowRecord& r, int x, int y, int width, int height) {
        glfwSetWindowMonitor(r.window, nullptr, x, y, width, height, GLFW_DONT_CARE);
        if (auto code = FinishCall()) return code;
        if (r.borderless) {
            glfwSetWindowAttrib(r.window, GLFW_DECORATED, r.restoreDecorated ? GLFW_TRUE : GLFW_FALSE);
            if (auto code = FinishCall()) return code;
        }
        r.borderless = false;
        r.hasRestore = false;
        return 0;
    }

    inline Code SetWindowed(Id id, std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height) {
        if (width <= 0 || height <= 0) return Fail(InvalidArgument, "Invalid windowed size");
        return WithWindow(id, [&](auto& r) -> Code { return SetWindowedBounds(r, x, y, width, height); });
    }

    inline Code RestoreWindowed(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.hasRestore) {
                if (glfwGetWindowMonitor(r.window) || r.borderless)
                    return Fail(InvalidArgument, "No saved windowed bounds");
                return 0;
            }
            return SetWindowedBounds(r, r.restoreX, r.restoreY, r.restoreWidth, r.restoreHeight);
        });
    }

    inline Code CenterOnMonitor(Id id, std::int32_t monitorIndex) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (r.borderless || glfwGetWindowMonitor(r.window)) return Fail(InvalidArgument, "Center requires windowed mode");
            auto* monitor = SelectMonitor(monitorIndex);
            if (!monitor) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Monitor unavailable");
            }
            int x = 0, y = 0, width = 0, height = 0, w = 0, h = 0;
            glfwGetMonitorWorkarea(monitor, &x, &y, &width, &height);
            glfwGetWindowSize(r.window, &w, &h);
            if (auto code = FinishCall()) return code;
            if (width <= 0 || height <= 0) return Fail(Unsupported, "Monitor work area unavailable");
            const auto cx = static_cast<std::int64_t>(x) + (static_cast<std::int64_t>(width) - w) / 2;
            const auto cy = static_cast<std::int64_t>(y) + (static_cast<std::int64_t>(height) - h) / 2;
            if (cx < INT32_MIN || cx > INT32_MAX || cy < INT32_MIN || cy > INT32_MAX)
                return Fail(InvalidArgument, "Centered coordinates overflow");
            glfwSetWindowPos(r.window, static_cast<int>(cx), static_cast<int>(cy));
            return 0;
        });
    }

    inline Code GetWindowMonitorIndex(Id id, std::int32_t& index) {
        return WithWindow(id, [&](auto& r) -> Code {
            int count = 0;
            auto** monitors = glfwGetMonitors(&count);
            auto* exclusive = glfwGetWindowMonitor(r.window);
            auto* primary = glfwGetPrimaryMonitor();
            int x = 0, y = 0, w = 0, h = 0;
            if (!exclusive) {
                glfwGetWindowPos(r.window, &x, &y);
                glfwGetWindowSize(r.window, &w, &h);
            }
            if (auto code = FinishCall()) return code;
            index = -1;
            std::int64_t best = -1;
            for (int i = 0; monitors && i < count; ++i) {
                if (exclusive) { if (monitors[i] == exclusive) { index = i; break; } continue; }
                int mx = 0, my = 0;
                glfwGetMonitorPos(monitors[i], &mx, &my);
                const auto* mode = glfwGetVideoMode(monitors[i]);
                if (auto code = FinishCall()) return code;
                if (!mode) continue;
                const auto overlap = [](int a, int aw, int b, int bw) -> std::int64_t {
                    return std::max<std::int64_t>(0, (std::min)(static_cast<std::int64_t>(a) + aw, static_cast<std::int64_t>(b) + bw) - (std::max)(a, b));
                };
                const auto area = overlap(x, w, mx, mode->width) * overlap(y, h, my, mode->height);
                if (area > best || (area == best && monitors[i] == primary)) { best = area; index = i; }
            }
            if (index < 0) return Fail(Unsupported, "Window monitor unavailable");
            return 0;
        });
    }

    inline Code GetClientApi(Id id, std::int32_t& api) {
        return WithWindow(id, [&](auto& r) -> Code {
            api = r.openGL ? 1 : 0;
            return 0;
        });
    }

    inline Code GetCurrentContextWindowId(Id& id) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        id = 0;
        auto* current = glfwGetCurrentContext();
        if (current) {
            for (const auto& [candidate, record] : state.windows) {
                if (!record.abandoned && record.window == current) { id = candidate; break; }
            }
        }
        return FinishCall();
    }

    inline Code GetWindowMetrics(Id id, std::int32_t& width, std::int32_t& height,
                                 std::int32_t& fbWidth, std::int32_t& fbHeight,
                                 float& scaleX, float& scaleY) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwGetWindowSize(r.window, &width, &height);
            glfwGetFramebufferSize(r.window, &fbWidth, &fbHeight);
            glfwGetWindowContentScale(r.window, &scaleX, &scaleY);
            return 0;
        });
    }

    inline Code GetContextInfo(Id id, std::int32_t& major, std::int32_t& minor, std::int32_t& revision,
                               std::int32_t& profile, bool& debug, bool& forward) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.openGL) return Fail(NoContext, "Window has no OpenGL context");
            major = glfwGetWindowAttrib(r.window, GLFW_CONTEXT_VERSION_MAJOR);
            minor = glfwGetWindowAttrib(r.window, GLFW_CONTEXT_VERSION_MINOR);
            revision = glfwGetWindowAttrib(r.window, GLFW_CONTEXT_REVISION);
            const int p = glfwGetWindowAttrib(r.window, GLFW_OPENGL_PROFILE);
            profile = p == GLFW_OPENGL_CORE_PROFILE ? 1 : (p == GLFW_OPENGL_COMPAT_PROFILE ? 2 : 0);
            debug = glfwGetWindowAttrib(r.window, GLFW_OPENGL_DEBUG_CONTEXT) != 0;
            forward = glfwGetWindowAttrib(r.window, GLFW_OPENGL_FORWARD_COMPAT) != 0;
            return 0;
        });
    }

    inline Code IsExtensionSupported(Id id, const std::string& name, bool& supported) {
        if (name.empty() || name.find('\0') != std::string::npos) return Fail(InvalidArgument, "Invalid extension name");
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.openGL || glfwGetCurrentContext() != r.window) return Fail(NoContext, "Window context is not current");
            supported = glfwExtensionSupported(name.c_str()) != 0;
            return 0;
        });
    }

    // Private C++ integration point for the future renderer, never a Wio binding.
    // Must be used in the same native producer/cohort as the owning Window.
    inline Code ResolveOpenGLProc(Id id, const std::string& name, GLFWglproc& proc) {
        proc = nullptr;
        if (name.empty() || name.find('\0') != std::string::npos) return Fail(InvalidArgument, "Invalid procedure name");
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.openGL || glfwGetCurrentContext() != r.window) return Fail(NoContext, "Window context is not current");
            proc = glfwGetProcAddress(name.c_str());
            if (auto code = FinishCall()) { proc = nullptr; return code; }
            if (!proc) return Fail(Unsupported, "OpenGL procedure unavailable");
            return 0;
        });
    }

    inline Code GetInputModeFlags(Id id, std::int32_t& bits) {
        return WithWindow(id, [&](auto& r) -> Code {
            bits = 0;
            if (glfwGetInputMode(r.window, GLFW_RAW_MOUSE_MOTION)) bits |= 1;
            if (glfwGetInputMode(r.window, GLFW_LOCK_KEY_MODS)) bits |= 2;
            return 0;
        });
    }

    inline Code SetLockKeyModifiers(Id id, bool enabled) {
        return WithWindow(id, [&](auto& r) -> Code {
            glfwSetInputMode(r.window, GLFW_LOCK_KEY_MODS, enabled ? GLFW_TRUE : GLFW_FALSE);
            return 0;
        });
    }

    inline Code ReleaseContext(Id id) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (!r.openGL || glfwGetCurrentContext() != r.window) return Fail(NoContext, "Window context is not current");
            glfwMakeContextCurrent(nullptr);
            return 0;
        });
    }

    inline Code GetEventCount(Id id, std::int32_t& count, std::uint32_t& dropped, std::uint32_t& droppedPaths) {
        return WithWindow(id, [&](auto& r) -> Code {
            count = static_cast<std::int32_t>(r.events.count);
            dropped = r.events.dropped;
            droppedPaths = r.events.droppedPaths;
            return 0;
        });
    }

    inline Code GetDropPathCount(Id id, std::int32_t& count) {
        return WithWindow(id, [&](auto& r) -> Code {
            count = static_cast<std::int32_t>(r.events.pathCount);
            return 0;
        });
    }

    inline Code GetEvent(Id id, std::int32_t index, std::int32_t& kind, std::int32_t& a, std::int32_t& b, std::int32_t& c, std::int32_t& d, double& x, double& y) {
        return WithWindow(id, [&](auto& r) -> Code {
            if (index < 0 || static_cast<std::size_t>(index) >= r.events.count) return Fail(InvalidArgument, "Event index out of range");
            const auto& event = r.events.events[static_cast<std::size_t>(index)];
            kind = event.kind;
            a = event.a;
            b = event.b;
            c = event.c;
            d = event.d;
            x = event.x;
            y = event.y;
            return 0;
        });
    }

    inline std::string GetDropPath(Id id, std::int32_t index) {
        std::string value;
        WithWindow(id, [&](auto& r) -> Code {
            if (index < 0 || static_cast<std::size_t>(index) >= r.events.pathCount) return Fail(InvalidArgument, "Drop path index out of range");
            try { value = r.events.pathBytes.data() + r.events.pathOffsets[static_cast<std::size_t>(index)]; }
            catch (...) { return Fail(OutOfMemory, "Drop path allocation failed"); }
            return 0;
        });
        return value;
    }

    template<class F>
    inline Code WithPlatform(F&& function) {
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        if (auto code = function()) return code;
        return FinishCall();
    }

    inline Code GetPlatform(std::int32_t& platform) {
        return WithPlatform([&]() -> Code {
            switch (glfwGetPlatform()) {
                case GLFW_PLATFORM_WIN32: platform = 1; break;
                case GLFW_PLATFORM_COCOA: platform = 2; break;
                case GLFW_PLATFORM_X11: platform = 3; break;
                case GLFW_PLATFORM_WAYLAND: platform = 4; break;
                case GLFW_PLATFORM_NULL: platform = 5; break;
                default: platform = 0; break;
            }
            return 0;
        });
    }

    inline std::string GetClipboardText() {
        std::string value;
        WithPlatform([&]() -> Code {
            const auto* text = glfwGetClipboardString(nullptr);
            if (!text) {
                if (auto code = FinishCall()) return code;
                return Fail(UnknownFailure, "No text available");
            }
            try { value = text; } catch (...) { return Fail(OutOfMemory, "Clipboard allocation failed"); }
            return 0;
        });
        return value;
    }

    inline Code SetClipboardText(const std::string& text) {
        if (text.find('\0') != std::string::npos) return Fail(InvalidArgument, "Clipboard text contains NUL");
        return WithPlatform([&]() -> Code { glfwSetClipboardString(nullptr, text.c_str()); return 0; });
    }

    inline std::string GetGamepadName(std::int32_t index) {
        std::string value;
        if (index < 0 || index > 15) { Fail(InvalidArgument, "Invalid gamepad slot"); return value; }
        WithPlatform([&]() -> Code {
            const auto* name = glfwGetGamepadName(GLFW_JOYSTICK_1 + index);
            if (!name) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Mapped gamepad unavailable");
            }
            try { value = name; } catch (...) { return Fail(OutOfMemory, "Gamepad name allocation failed"); }
            return 0;
        });
        return value;
    }

    inline Code GetDeviceEventCount(std::int32_t& count, std::uint32_t& dropped) {
        return WithPlatform([&]() -> Code {
            count = static_cast<std::int32_t>(state.devices.count);
            dropped = state.devices.dropped;
            return 0;
        });
    }

    inline Code GetDeviceEvent(std::int32_t index, std::int32_t& kind, std::int32_t& slot) {
        return WithPlatform([&]() -> Code {
            if (index < 0 || static_cast<std::size_t>(index) >= state.devices.count) {
                return Fail(InvalidArgument, "Device event index out of range");
            }
            const auto& event = state.devices.events[static_cast<std::size_t>(index)];
            kind = event.kind;
            slot = event.slot;
            return 0;
        });
    }

    inline bool ValidJoystick(int slot) {
        return slot >= 0 && slot <= GLFW_JOYSTICK_LAST - GLFW_JOYSTICK_1;
    }

    inline Code GetJoystickInfo(std::int32_t slot, bool& connected, bool& mapped,
                                std::int32_t& axes, std::int32_t& buttons, std::int32_t& hats) {
        if (!ValidJoystick(slot)) return Fail(InvalidArgument, "Invalid joystick slot");
        return WithPlatform([&]() -> Code {
            const int jid = GLFW_JOYSTICK_1 + slot;
            connected = glfwJoystickPresent(jid) != 0;
            mapped = false;
            axes = buttons = hats = 0;
            if (connected) {
                mapped = glfwJoystickIsGamepad(jid) != 0;
                glfwGetJoystickAxes(jid, &axes);
                glfwGetJoystickButtons(jid, &buttons);
                glfwGetJoystickHats(jid, &hats);
            }
            return 0;
        });
    }

    inline std::string GetJoystickName(std::int32_t slot, bool guid) {
        std::string value;
        if (!ValidJoystick(slot)) {
            Fail(InvalidArgument, "Invalid joystick slot");
            return value;
        }
        WithPlatform([&]() -> Code {
            const int jid = GLFW_JOYSTICK_1 + slot;
            if (!glfwJoystickPresent(jid)) return Fail(InvalidArgument, "Joystick disconnected");
            const auto* name = guid ? glfwGetJoystickGUID(jid) : glfwGetJoystickName(jid);
            if (!name) {
                if (auto code = FinishCall()) return code;
                return Fail(UnknownFailure, "Joystick name unavailable");
            }
            try { value = name; }
            catch (...) { return Fail(OutOfMemory, "Joystick name allocation failed"); }
            return 0;
        });
        return value;
    }

    inline Code GetJoystickAxis(std::int32_t slot, std::int32_t index, float& value) {
        if (!ValidJoystick(slot) || index < 0) return Fail(InvalidArgument, "Invalid joystick axis");
        return WithPlatform([&]() -> Code {
            int count = 0;
            const auto* axes = glfwGetJoystickAxes(GLFW_JOYSTICK_1 + slot, &count);
            if (auto code = FinishCall()) return code;
            if (!axes || index >= count) return Fail(InvalidArgument, "Joystick axis unavailable");
            value = axes[index];
            return 0;
        });
    }

    inline Code GetJoystickButton(std::int32_t slot, std::int32_t index, bool& value) {
        if (!ValidJoystick(slot) || index < 0) return Fail(InvalidArgument, "Invalid joystick button");
        return WithPlatform([&]() -> Code {
            int count = 0;
            const auto* buttons = glfwGetJoystickButtons(GLFW_JOYSTICK_1 + slot, &count);
            if (auto code = FinishCall()) return code;
            if (!buttons || index >= count) return Fail(InvalidArgument, "Joystick button unavailable");
            value = buttons[index] == GLFW_PRESS;
            return 0;
        });
    }

    inline Code GetJoystickHat(std::int32_t slot, std::int32_t index, std::int32_t& bits) {
        if (!ValidJoystick(slot) || index < 0) return Fail(InvalidArgument, "Invalid joystick hat");
        return WithPlatform([&]() -> Code {
            int count = 0;
            const auto* hats = glfwGetJoystickHats(GLFW_JOYSTICK_1 + slot, &count);
            if (auto code = FinishCall()) return code;
            if (!hats || index >= count) return Fail(InvalidArgument, "Joystick hat unavailable");
            bits = hats[index];
            return 0;
        });
    }

    inline Code UpdateGamepadMappings(const std::string& mappings) {
        if (mappings.empty() || mappings.find('\0') != std::string::npos) {
            return Fail(InvalidArgument, "Invalid gamepad mappings");
        }
        return WithPlatform([&]() -> Code {
            if (!glfwUpdateGamepadMappings(mappings.c_str())) {
                if (auto code = FinishCall()) return code;
                return Fail(InvalidArgument, "Gamepad mappings rejected");
            }
            return 0;
        });
    }

    inline Code GetKeyScancode(std::int32_t key, std::int32_t& scancode) {
        if (key < GLFW_KEY_SPACE || key > GLFW_KEY_LAST) return Fail(InvalidArgument, "Invalid key");
        return WithPlatform([&]() -> Code {
            scancode = glfwGetKeyScancode(key);
            if (auto code = FinishCall()) return code;
            if (scancode < 0) return Fail(Unsupported, "Key has no platform scancode");
            return 0;
        });
    }

    inline std::string GetKeyName(std::int32_t key, std::int32_t scancode) {
        std::string value;
        if (key != GLFW_KEY_UNKNOWN && (key < GLFW_KEY_SPACE || key > GLFW_KEY_LAST)) {
            Fail(InvalidArgument, "Invalid key");
            return value;
        }
        if (key == GLFW_KEY_UNKNOWN && scancode < 0) {
            Fail(InvalidArgument, "Invalid scancode");
            return value;
        }
        WithPlatform([&]() -> Code {
            const auto* name = glfwGetKeyName(key, scancode);
            if (auto code = FinishCall()) return code;
            // Non-printable keys legitimately have no localized name.
            try { if (name) value = name; }
            catch (...) { return Fail(OutOfMemory, "Key name allocation failed"); }
            return 0;
        });
        return value;
    }

    inline Code GetGamepadFrame(std::int32_t index, bool& connected, std::int32_t& buttons,
                                std::int32_t& pressed, std::int32_t& released,
                                float& lx, float& ly, float& rx, float& ry, float& lt, float& rt) {
        if (index < 0 || index > 15) return Fail(InvalidArgument, "Gamepad index must be in [0, 15]");
        return WithPlatform([&]() -> Code {
            const auto& pad = state.gamepads[static_cast<std::size_t>(index)];
            connected = pad.connected;
            buttons = pad.buttons;
            pressed = pad.pressed;
            released = pad.released;
            lx = pad.lx; ly = pad.ly; rx = pad.rx; ry = pad.ry; lt = pad.lt; rt = pad.rt;
            return 0;
        });
    }

    inline Code GetGamepad(std::int32_t index, bool& connected, std::int32_t& buttons, float& lx, float& ly, float& rx, float& ry, float& lt, float& rt) {
        if (index < 0 || index > 15) return Fail(InvalidArgument, "Gamepad index must be in [0, 15]");
        std::lock_guard lock(state.mutex);
        if (auto code = CheckOwner()) return code;
        BeginCall();
        GLFWgamepadstate pad{};
        connected = glfwGetGamepadState(GLFW_JOYSTICK_1 + index, &pad) != 0;
        buttons = 0;
        lx = ly = rx = ry = 0;
        lt = rt = -1;
        if (connected) {
            for (int i = 0; i <= GLFW_GAMEPAD_BUTTON_LAST; ++i) {
                if (pad.buttons[i] == GLFW_PRESS) buttons |= (1 << i);
            }
            lx = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
            ly = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
            rx = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_X];
            ry = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
            lt = pad.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER];
            rt = pad.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER];
        }
        return FinishCall();
    }
} // namespace WioWindow::Native
