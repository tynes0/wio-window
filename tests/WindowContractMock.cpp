#include <cassert>
#include <string>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <map>
#include "WioWindowNative.h"

struct GLFWwindow {
    void* user = nullptr;
    GLFWmonitor* monitor = nullptr;
    std::string title;
    int x = 30, y = 40, width = 800, height = 600;
    int close = 0;
    std::map<int, int> attribs;
    std::map<int, int> modes;
};
struct GLFWmonitor {};
struct GLFWcursor {};
static GLFWmonitor monitor;
static GLFWmonitor* monitors[] = {&monitor};
static GLFWvidmode videoMode{1920, 1080, 8, 8, 8, 60};
static GLFWwindow* current = nullptr;
static int created = 0, destroyed = 0, cursors = 0, cursorDestroyed = 0;
static bool failCreate = false;
static thread_local int error = 0;
static std::map<int,int> hints;
static int initPlatform = GLFW_ANY_PLATFORM;
static GLFWwindow* lastShared = nullptr;
static bool failWindowMode = false;
static std::string clipboard;
static int iconImageCount = 0;
static bool gamepadPressed = true;
static std::mutex waitMutex;
static std::condition_variable waitCondition;
static bool waiting = false, awakened = false;
static GLFWjoystickfun joystickCallback = nullptr;
static GLFWmonitorfun monitorCallback = nullptr;
static bool joystickPresent = true;
static bool failCursor = false;
static int iconCalls = 0;
static int opacityCalls = 0;
static int cursorMode = GLFW_CURSOR_NORMAL;
static float axes[] = {0.25f, -0.5f};
static unsigned char buttons[] = {GLFW_PRESS, GLFW_RELEASE};
static unsigned char hats[] = {GLFW_HAT_RIGHT_UP};
GLFWjoystickfun glfwSetJoystickCallback(GLFWjoystickfun callback) {
    auto previous = joystickCallback; joystickCallback = callback; return previous;
}
GLFWmonitorfun glfwSetMonitorCallback(GLFWmonitorfun callback) {
    auto previous = monitorCallback; monitorCallback = callback; return previous;
}
int glfwJoystickPresent(int jid) { return joystickPresent && jid == GLFW_JOYSTICK_1; }
int glfwJoystickIsGamepad(int jid) { return glfwJoystickPresent(jid); }
const float* glfwGetJoystickAxes(int jid, int* count) { *count = glfwJoystickPresent(jid) ? 2 : 0; return *count ? axes : nullptr; }
const unsigned char* glfwGetJoystickButtons(int jid, int* count) { *count = glfwJoystickPresent(jid) ? 2 : 0; return *count ? buttons : nullptr; }
const unsigned char* glfwGetJoystickHats(int jid, int* count) { *count = glfwJoystickPresent(jid) ? 1 : 0; return *count ? hats : nullptr; }
const char* glfwGetJoystickName(int jid) { return glfwJoystickPresent(jid) ? "Mock Controller" : nullptr; }
const char* glfwGetJoystickGUID(int jid) { return glfwJoystickPresent(jid) ? "mock-guid" : nullptr; }
int glfwUpdateGamepadMappings(const char* mappings) { return std::string(mappings) == "mapping"; }
int glfwGetKeyScancode(int key) { return key == GLFW_KEY_A ? 30 : -1; }
const char* glfwGetKeyName(int key, int scancode) { return key == GLFW_KEY_A || (key == GLFW_KEY_UNKNOWN && scancode == 30) ? "a" : nullptr; }
int glfwGetInputMode(GLFWwindow* w, int mode) { return mode == GLFW_CURSOR ? cursorMode : w->modes[mode]; }
int glfwGetPlatform() { return initPlatform == GLFW_ANY_PLATFORM ? GLFW_PLATFORM_WIN32 : initPlatform; }
int glfwPlatformSupported(int platform) { return platform == GLFW_PLATFORM_WIN32 || platform == GLFW_PLATFORM_NULL; }
void glfwInitHint(int key, int value) { if (key == GLFW_PLATFORM) initPlatform = value; }
const char* glfwGetGamepadName(int jid) { return glfwJoystickPresent(jid) ? "Mock Gamepad" : nullptr; }
int glfwGetGamepadState(int jid, GLFWgamepadstate* pad) {
    if (!glfwJoystickPresent(jid)) return GLFW_FALSE;
    *pad = {};
    pad->buttons[GLFW_GAMEPAD_BUTTON_A] = gamepadPressed ? GLFW_PRESS : GLFW_RELEASE;
    pad->axes[GLFW_GAMEPAD_AXIS_LEFT_X] = 0.25f;
    pad->axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] = -1;
    pad->axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] = -1;
    return GLFW_TRUE;
}
const char* glfwGetClipboardString(GLFWwindow*) { return clipboard.c_str(); }
void glfwSetClipboardString(GLFWwindow*, const char* text) { clipboard = text; }
int glfwGetWindowAttrib(GLFWwindow* w, int attrib) {
    const auto it = w->attribs.find(attrib);
    return it == w->attribs.end() ? 0 : it->second;
}
void glfwSetWindowAttrib(GLFWwindow* w, int attrib, int value) { w->attribs[attrib] = value; }
void glfwGetFramebufferSize(GLFWwindow* w, int* width, int* height) { *width = w->width * 2; *height = w->height * 2; }
void glfwGetWindowContentScale(GLFWwindow*, float* x, float* y) { *x = *y = 2.0f; }
void glfwGetMonitorPos(GLFWmonitor*, int* x, int* y) { *x = 0; *y = 0; }
void glfwGetMonitorWorkarea(GLFWmonitor*, int* x, int* y, int* width, int* height) { *x = 10; *y = 20; *width = 1900; *height = 1040; }
void glfwSetWindowPos(GLFWwindow* w, int x, int y) { w->x = x; w->y = y; }
int glfwExtensionSupported(const char* name) { return std::string(name) == "GL_mock"; }
static void MockProc() {}
GLFWglproc glfwGetProcAddress(const char* name) { return std::string(name) == "glMock" ? MockProc : nullptr; }
void glfwSetWindowIcon(GLFWwindow*, int count, const GLFWimage* image) {
    ++iconCalls;
    iconImageCount = count;
    if (count) { assert(image->width == 1 && image->height == 1); assert(image->pixels[0] == 0x12 && image->pixels[1] == 0x34 && image->pixels[2] == 0x56 && image->pixels[3] == 0xff); }

    else { assert(!image); }
}
GLFWcursor* glfwCreateCursor(const GLFWimage* image, int x, int y) {
    assert(image->width == 1 && image->height == 1 && x == 0 && y == 0);
    assert(image->pixels[0] == 0x12 && image->pixels[3] == 0xff);
    if (failCursor) { error = GLFW_PLATFORM_ERROR; return nullptr; }
    ++cursors; return new GLFWcursor;
}


int glfwGetError(const char** text) { if (text) *text = "mock error"; const int code = error; error = 0; return code; }
int glfwInit() { return GLFW_TRUE; }
void glfwTerminate() {}
void glfwDefaultWindowHints() { hints.clear(); }
void glfwWindowHint(int key, int value) { hints[key] = value; }
GLFWwindow* glfwCreateWindow(int w, int h, const char* title, GLFWmonitor*, GLFWwindow* shared) {
    if (failCreate) { error = GLFW_PLATFORM_ERROR; return nullptr; }
    ++created; lastShared = shared; auto* window = new GLFWwindow; window->width = w; window->height = h; window->title = title; window->attribs = hints; return window;
}
void glfwDestroyWindow(GLFWwindow* window) { ++destroyed; delete window; }
GLFWwindow* glfwGetCurrentContext() { return current; }
void glfwMakeContextCurrent(GLFWwindow* window) { current = window; }
void glfwSetWindowUserPointer(GLFWwindow* w, void* user) { w->user = user; }
void* glfwGetWindowUserPointer(GLFWwindow* w) { return w->user; }
void glfwGetCursorPos(GLFWwindow*, double* x, double* y) { *x = 0; *y = 0; }
void glfwSetInputMode(GLFWwindow* w, int mode, int value) { w->modes[mode] = value; }
#define CALLBACK_STUB(name, type) type name(GLFWwindow*, type) { return nullptr; }
CALLBACK_STUB(glfwSetKeyCallback, GLFWkeyfun)
CALLBACK_STUB(glfwSetMouseButtonCallback, GLFWmousebuttonfun)
CALLBACK_STUB(glfwSetCursorPosCallback, GLFWcursorposfun)
CALLBACK_STUB(glfwSetScrollCallback, GLFWscrollfun)
CALLBACK_STUB(glfwSetCharCallback, GLFWcharfun)
CALLBACK_STUB(glfwSetWindowPosCallback, GLFWwindowposfun)
CALLBACK_STUB(glfwSetWindowSizeCallback, GLFWwindowsizefun)
CALLBACK_STUB(glfwSetFramebufferSizeCallback, GLFWframebuffersizefun)
CALLBACK_STUB(glfwSetWindowCloseCallback, GLFWwindowclosefun)
CALLBACK_STUB(glfwSetWindowRefreshCallback, GLFWwindowrefreshfun)
CALLBACK_STUB(glfwSetWindowFocusCallback, GLFWwindowfocusfun)
CALLBACK_STUB(glfwSetWindowIconifyCallback, GLFWwindowiconifyfun)
CALLBACK_STUB(glfwSetWindowMaximizeCallback, GLFWwindowmaximizefun)
CALLBACK_STUB(glfwSetWindowContentScaleCallback, GLFWwindowcontentscalefun)
CALLBACK_STUB(glfwSetCursorEnterCallback, GLFWcursorenterfun)
CALLBACK_STUB(glfwSetDropCallback, GLFWdropfun)
#undef CALLBACK_STUB
void glfwPollEvents() {}
void glfwWaitEventsTimeout(double) {
    std::unique_lock lock(waitMutex);
    waiting = true;
    waitCondition.notify_all();
    assert(waitCondition.wait_for(lock, std::chrono::seconds(2), []{ return awakened; }));
    waiting = awakened = false;
}
void glfwPostEmptyEvent() {
    std::lock_guard lock(waitMutex);
    awakened = true;
    waitCondition.notify_all();
}
int glfwWindowShouldClose(GLFWwindow* w) { return w->close; }
void glfwSetWindowShouldClose(GLFWwindow* w, int value) { w->close = value; }
const char* glfwGetWindowTitle(GLFWwindow* w) { return w->title.c_str(); }
void glfwGetWindowPos(GLFWwindow* w, int* x, int* y) { *x = w->x; *y = w->y; }
void glfwGetWindowSize(GLFWwindow* w, int* x, int* y) { *x = w->width; *y = w->height; }
GLFWmonitor* glfwGetPrimaryMonitor() { return &monitor; }
GLFWmonitor** glfwGetMonitors(int* count) { *count = 1; return monitors; }
const GLFWvidmode* glfwGetVideoMode(GLFWmonitor*) { return &videoMode; }
const GLFWvidmode* glfwGetVideoModes(GLFWmonitor*, int* count) { *count = 1; return &videoMode; }
GLFWmonitor* glfwGetWindowMonitor(GLFWwindow* w) { return w->monitor; }
void glfwSetWindowMonitor(GLFWwindow* w, GLFWmonitor* m, int x, int y, int width, int height, int) {
    if (failWindowMode) { error = GLFW_PLATFORM_ERROR; return; }
    w->monitor = m; w->x = x; w->y = y; w->width = width; w->height = height;
}
GLFWcursor* glfwCreateStandardCursor(int) { ++cursors; return new GLFWcursor; }
void glfwSetCursor(GLFWwindow*, GLFWcursor*) {}
void glfwDestroyCursor(GLFWcursor* c) { ++cursorDestroyed; delete c; }
void glfwSwapBuffers(GLFWwindow*) {}
void glfwSwapInterval(int) {}

void glfwSetWindowOpacity(GLFWwindow*, float) {
    ++opacityCalls;
}

float glfwGetWindowOpacity(GLFWwindow*) {
    return 1.0f;
}

int main() {
    using namespace WioWindow::Native;
    assert(PollEvents() == NotInitialized);
    assert(Initialize() == 0 && LastCode() == 0);
    assert(CreateWindow(0, 480, "invalid", true, false, false, 4, 5, false) == 0);
    assert(LastCode() == InvalidArgument);
    failCreate = true;
    assert(CreateWindow(800, 600, "fail", true, false, false, 4, 5, false) == 0);
    assert(LastCode() == GLFW_PLATFORM_ERROR);
    failCreate = false;
    const auto a = CreateWindow(800, 600, "first", true, false, false, 4, 5, false);
    const auto b = CreateWindow(640, 480, "second", true, false, true, 4, 5, false);
    assert(a && b && a != b && IsAlive(a) && IsAlive(b));
    assert(GetTitle(a) == "first" && LastCode() == 0);
    assert(GetTitle(0).empty() && LastCode() == InvalidWindow);
    assert(GetTitle(a) == "first" && LastCode() == 0);
    assert(MakeContextCurrent(a) == NoContext);
    assert(SwapBuffers(b) == NoContext);
    assert(MakeContextCurrent(b) == 0 && SwapBuffers(b) == 0);
    assert(ReleaseContext(b) == 0 && SwapBuffers(b) == NoContext);
    auto* first = Find(a)->window;
    assert(SetOpacity(a, 0.5f) == 0 && opacityCalls == 1);
    first->attribs[GLFW_TRANSPARENT_FRAMEBUFFER] = GLFW_TRUE;
    assert(SetOpacity(a, 0.5f) == Unsupported && opacityCalls == 1);
    first->attribs[GLFW_TRANSPARENT_FRAMEBUFFER] = GLFW_FALSE;
    OnResize(first, 1280, 720);
    OnFocus(first, GLFW_TRUE);
    const char* paths[] = {"one.txt", "two.txt"};
    OnDrop(first, 2, paths);
    std::int32_t count = 0, kind = 0, v1 = 0, v2 = 0, v3 = 0, v4 = 0;
    std::uint32_t dropped = 0, droppedPaths = 0;
    double x = 0, y = 0;
    assert(GetEventCount(a, count, dropped, droppedPaths) == 0 && count == 0);
    assert(PollEvents() == 0);
    assert(GetEventCount(a, count, dropped, droppedPaths) == 0 && count == 3);
    assert(GetEvent(a, 0, kind, v1, v2, v3, v4, x, y) == 0 && kind == Resized && v1 == 1280 && v2 == 720);
    assert(GetEvent(a, 2, kind, v1, v2, v3, v4, x, y) == 0 && kind == FilesDropped && v1 == 0 && v2 == 2 && v3 == 2);
    assert(GetDropPath(a, 1) == "two.txt");
    assert(GetDropPath(a, 2).empty() && LastCode() == InvalidArgument);
    assert(GetEventCount(b, count, dropped, droppedPaths) == 0 && count == 0);
    assert(PollEvents() == 0 && GetEventCount(a, count, dropped, droppedPaths) == 0 && count == 0);
    assert(GetDropPath(a, 0).empty() && LastCode() == InvalidArgument);
    for (std::size_t i = 0; i < EventCapacity + 2; ++i) OnMove(first, 1, 2);
    OnDrop(first, 2, paths);
    assert(PollEvents() == 0 && GetEventCount(a, count, dropped, droppedPaths) == 0);
    assert(count == EventCapacity && dropped == 3 && droppedPaths == 2);
    assert(RequestClose(a) == 0 && RequestClose(a) == 0);
    bool close = false;
    assert(ShouldClose(a, close) == 0 && close);
    assert(CancelClose(a) == 0 && ShouldClose(a, close) == 0 && !close);
    assert(PollEvents() == 0 && GetEventCount(a, count, dropped, droppedPaths) == 0 && count == 1);
    assert(GetMonitorCount(count) == 0 && count == 1);
    int w = 0, h = 0, red = 0, green = 0, blue = 0, hz = 0;
    assert(GetVideoMode(-1, -1, w, h, red, green, blue, hz) == 0 && w == 1920 && hz == 60);
    assert(GetVideoMode(5, -1, w, h, red, green, blue, hz) == InvalidArgument);
    assert(SetFullscreen(a, -1, 0, 0, -1) == 0 && first->monitor == &monitor && first->width == 1920);
    assert(SetFullscreen(a, -1, 1280, 720, 60) == 0);
    assert(RestoreWindowed(a) == 0 && first->monitor == nullptr && first->width == 800 && first->x == 30);
    assert(SetCursorShape(a, 1) == 0 && SetCursorShape(a, 2) == 0 && cursorDestroyed == 1);
    assert(SetCursorShape(a, 0) == 0 && cursorDestroyed == 2);
    assert(joystickCallback && monitorCallback);
    joystickCallback(GLFW_JOYSTICK_1, GLFW_CONNECTED);
    monitorCallback(&monitor, GLFW_DISCONNECTED);
    assert(GetDeviceEventCount(count, dropped) == 0 && count == 0);
    assert(PollEvents() == 0 && GetDeviceEventCount(count, dropped) == 0 && count == 2);
    assert(GetDeviceEvent(0, kind, v1) == 0 && kind == 1 && v1 == 0);
    assert(GetDeviceEvent(1, kind, v1) == 0 && kind == 4 && v1 == -1);
    assert(GetDeviceEvent(2, kind, v1) == InvalidArgument);
    assert(PollEvents() == 0 && GetDeviceEventCount(count, dropped) == 0 && count == 0);
    for (int i = 0; i < 130; ++i) joystickCallback(GLFW_JOYSTICK_1, GLFW_CONNECTED);
    assert(PollEvents() == 0 && GetDeviceEventCount(count, dropped) == 0 && count == 128 && dropped == 2);
    bool connected = false, mapped = false, pressed = false, contextCurrent = false;
    float axis = 0;
    assert(GetJoystickInfo(0, connected, mapped, v1, v2, v3) == 0 && connected && mapped && v1 == 2 && v2 == 2 && v3 == 1);
    assert(GetJoystickName(0, false) == "Mock Controller" && GetJoystickName(0, true) == "mock-guid");
    assert(GetJoystickAxis(0, 1, axis) == 0 && axis == -0.5f);
    assert(GetJoystickAxis(0, 2, axis) == InvalidArgument);
    assert(GetJoystickButton(0, 0, pressed) == 0 && pressed);
    assert(GetJoystickHat(0, 0, v1) == 0 && v1 == (GLFW_HAT_UP | GLFW_HAT_RIGHT));
    assert(UpdateGamepadMappings("mapping") == 0 && UpdateGamepadMappings("bad") == InvalidArgument);
    assert(GetKeyScancode(GLFW_KEY_A, v1) == 0 && v1 == 30);
    assert(GetKeyName(GLFW_KEY_A, 0) == "a" && GetKeyName(GLFW_KEY_UNKNOWN, 30) == "a");
    assert(GetKeyName(GLFW_KEY_ESCAPE, 0).empty() && LastCode() == 0);
    joystickPresent = false;
    assert(GetJoystickInfo(0, connected, mapped, v1, v2, v3) == 0 && !connected && !mapped && v1 == 0);
    assert(GetJoystickName(0, false).empty() && LastCode() == InvalidArgument);
    assert(GetJoystickAxis(0, 0, axis) == InvalidArgument);
    assert(SetIcon(a, 1, 1, "123456ff") == 0 && iconCalls == 1);
    assert(SetIcon(a, 1, 1, "zzzzzzzz") == InvalidArgument && iconCalls == 1);
    assert(SetIcon(a, 0, 1, "") == InvalidArgument);
    assert(SetIcon(a, 1, 1, "1234") == InvalidArgument);
    assert(ResetIcon(a) == 0 && iconCalls == 2);
    assert(SetCustomCursor(a, 1, 1, "123456ff", 1, 0) == InvalidArgument);
    assert(SetCustomCursor(a, 1, 1, "123456ff", 0, 0) == 0 && Find(a)->cursor);
    auto* retainedCursor = Find(a)->cursor;
    failCursor = true;
    assert(SetCustomCursor(a, 1, 1, "123456ff", 0, 0) == GLFW_PLATFORM_ERROR && Find(a)->cursor == retainedCursor);
    failCursor = false;
    assert(SetCursorShape(a, 0) == 0 && cursorDestroyed == 3);
    assert(GetCursorMode(a, v1) == 0 && v1 == 0);
    cursorMode = GLFW_CURSOR_CAPTURED;
    assert(GetCursorMode(a, v1) == 0 && v1 == 3);
    assert(IsContextCurrent(a, contextCurrent) == 0 && !contextCurrent);
    assert(MakeContextCurrent(b) == 0 && IsContextCurrent(b, contextCurrent) == 0 && contextCurrent);
    assert(ReleaseContext(b) == 0);
    Code wrong = 0;
    std::thread worker([&] { wrong = Close(a); Abandon(b); });
    worker.join();
    assert(wrong == WrongThread && IsAlive(a) && !IsAlive(b));
    assert(PollEvents() == 0 && destroyed == 1);
    assert(SetCursorShape(a, 1) == 0 && Close(a) == 0 && cursorDestroyed == 4);
    assert(Close(a) == 0 && LastCode() == 0 && destroyed == 2);
    assert(Shutdown() == 0 && !joystickCallback && !monitorCallback);
    assert(Initialize() == 0 && GetDeviceEventCount(count, dropped) == 0 && count == 0);
    const auto c = CreateWindow(1, 1, "third", false, false, false, 4, 5, false);
    assert(c > b && !IsAlive(a));
    assert(Shutdown() == 0 && created == destroyed && cursors == cursorDestroyed);

    // Extended release-candidate contract.
    assert(PostEmptyEvent() == NotInitialized);
    bool platformSupported = false;
    assert(IsPlatformSupported(1, platformSupported) == 0 && platformSupported);
    assert(IsPlatformSupported(3, platformSupported) == 0 && !platformSupported);
    assert(InitializeForPlatform(3) == Unsupported);
    assert(InitializeForPlatform(1) == 0 && initPlatform == GLFW_PLATFORM_WIN32);
    assert(InitializeForPlatform(5) == InvalidArgument);
    assert(Initialize() == 0);
    std::uint64_t frame = 99;
    assert(GetFrameNumber(frame) == 0 && frame == 0);
    assert(GetWindowCount(count) == 0 && count == 0);
    const auto d = CreateWindow(800, 600, "window", true, false, false, 4, 5, false);
    const auto e = CreateWindow(640, 480, "gl", true, false, true, 4, 5, true);
    assert(d && e);
    assert(GetWindowCount(count) == 0 && count == 2);
    assert(GetPlatform(v1) == 0 && v1 == 1);
    assert(GetWindowMode(d, v1) == 0 && v1 == 0);
    auto* wd = Find(d)->window;
    assert(SetBorderless(d, -1, true) == 0 && wd->width == 1900 && wd->x == 10 && !wd->attribs[GLFW_DECORATED]);
    assert(GetWindowMode(d, v1) == 0 && v1 == 1);
    assert(SetDecorated(d, true) == InvalidArgument);
    assert(SetBorderless(d, -1, false) == 0 && wd->width == 1920);
    assert(SetFullscreen(d, -1, 1280, 720, 60) == 0 && GetWindowMode(d, v1) == 0 && v1 == 2);
    assert(SetBorderless(d, -1, true) == 0 && GetWindowMode(d, v1) == 0 && v1 == 1);
    assert(RestoreWindowed(d) == 0 && wd->width == 800 && wd->height == 600 && wd->x == 30 && wd->y == 40 && wd->attribs[GLFW_DECORATED]);
    failWindowMode = true;
    assert(SetBorderless(d, -1, false) == GLFW_PLATFORM_ERROR && Find(d)->hasRestore);
    failWindowMode = false;
    assert(RestoreWindowed(d) == 0 && wd->attribs[GLFW_DECORATED] && wd->width == 800);
    assert(CenterOnMonitor(d, -1) == 0 && wd->x == 560 && wd->y == 240);
    assert(GetWindowMonitorIndex(d, v1) == 0 && v1 == 0);
    float scaleX = 0, scaleY = 0;
    assert(GetWindowMetrics(d, v1, v2, v3, v4, scaleX, scaleY) == 0 && v1 == 800 && v2 == 600 && v3 == 1600 && v4 == 1200 && scaleX == 2 && scaleY == 2);
    assert(SetWindowed(d, 5, 6, 400, 300) == 0 && wd->width == 400);
    assert(GetContextInfo(d, v1, v2, v3, v4, connected, mapped) == NoContext);
    assert(GetContextInfo(e, v1, v2, v3, v4, connected, mapped) == 0 && v1 == 4 && v2 == 5 && v4 == 1 && connected && mapped);
    assert(IsExtensionSupported(e, "GL_mock", connected) == NoContext);
    assert(GetClientApi(d, v1) == 0 && v1 == 0 && GetClientApi(e, v1) == 0 && v1 == 1);
    Id currentId = 0;
    assert(GetCurrentContextWindowId(currentId) == 0 && currentId == 0);
    assert(MakeContextCurrent(e) == 0 && IsExtensionSupported(e, "GL_mock", connected) == 0 && connected);
    assert(GetCurrentContextWindowId(currentId) == 0 && currentId == e);
    GLFWglproc proc = nullptr;
    assert(ResolveOpenGLProc(e, "glMock", proc) == 0 && proc == MockProc);
    assert(ResolveOpenGLProc(e, "unknown", proc) == Unsupported && proc == nullptr);
    assert(ReleaseContext(e) == 0 && ResolveOpenGLProc(e, "glMock", proc) == NoContext);
    const auto f = CreateWindow(640, 480, "shared", true, false, true, 4, 5, false,
        true, false, false, true, false, true, 4, 1, true, true, false, 10, 10, 10, 2, 32, 0, true, false, e);
    assert(f && lastShared == Find(e)->window && hints[GLFW_SAMPLES] == 4 && hints[GLFW_SRGB_CAPABLE] && !hints[GLFW_DOUBLEBUFFER] && hints[GLFW_DEPTH_BITS] == 32);
    assert(CreateWindow(640, 480, "invalid shared", true, false, true, 4, 5, false,
        true, false, false, true, false, true, 0, 1, true, false, true, 8, 8, 8, 8, 24, 8, false, true, d) == 0 && LastCode() == NoContext);
    assert(SetIcons(d, "1x1:123456ff;1x1:123456ff", 2) == 0 && iconImageCount == 2);
    const auto beforeIcons = iconCalls;
    assert(SetIcons(d, "1x1:123456ff;1x1:123456ff", 1) == InvalidArgument && iconCalls == beforeIcons);
    assert(SetIcons(d, "1x1:123456ff;1x1:bad") == InvalidArgument && iconCalls == beforeIcons);
    assert(SetIcons(d, "1x1:123456ff;") == InvalidArgument && iconCalls == beforeIcons);
    assert(GetInputModeFlags(d, v1) == 0 && (v1 & 2));
    assert(SetLockKeyModifiers(d, false) == 0 && GetInputModeFlags(d, v1) == 0 && !(v1 & 2));
    assert(SetClipboardText("clipboard test") == 0 && GetClipboardText() == "clipboard test");
    assert(SetClipboardText("") == 0 && GetClipboardText().empty() && LastCode() == 0);
    assert(SetClipboardText(std::string("x\0y", 3)) == InvalidArgument);
    joystickPresent = true;
    gamepadPressed = true;
    assert(PollEvents() == 0 && GetFrameNumber(frame) == 0 && frame == 1);
    float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0;
    assert(GetGamepadName(0) == "Mock Gamepad");
    assert(GetGamepadFrame(0, connected, v1, v2, v3, lx, ly, rx, ry, lt, rt) == 0 && connected && v1 == 1 && v2 == 1 && v3 == 0 && lx == 0.25f);
    assert(PollEvents() == 0 && GetGamepadFrame(0, connected, v1, v2, v3, lx, ly, rx, ry, lt, rt) == 0 && v1 == 1 && v2 == 0 && v3 == 0);
    joystickPresent = false;
    assert(PollEvents() == 0 && GetGamepadFrame(0, connected, v1, v2, v3, lx, ly, rx, ry, lt, rt) == 0 && !connected && v1 == 0 && v3 == 1 && lt == -1);
    OnDrop(wd, 2, paths);
    assert(PollEvents() == 0 && GetDropPathCount(d, count) == 0 && count == 2);
    std::thread wakeWorker([&] {
        { std::unique_lock lock(waitMutex); assert(waitCondition.wait_for(lock, std::chrono::seconds(2), [] { return waiting; })); }
        Abandon(f);
        assert(PostEmptyEvent() == 0);
    });
    assert(WaitEvents(1.0) == 0);
    wakeWorker.join();
    assert(!IsAlive(f) && GetWindowCount(count) == 0 && count == 2);
    assert(Shutdown() == 0 && created == destroyed && cursors == cursorDestroyed);
    assert(InitializeForPlatform(5) == 0 && GetPlatform(v1) == 0 && v1 == 5);
    assert(Shutdown() == 0);
    assert(Initialize() == 0 && initPlatform == GLFW_ANY_PLATFORM);
    assert(Shutdown() == 0);
}
