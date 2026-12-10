#include <cassert>
#include <string>
#include <thread>
#include "wiowindow_native.h"

struct GLFWwindow {
    void* user = nullptr;
    GLFWmonitor* monitor = nullptr;
    std::string title;
    int x = 30, y = 40, width = 800, height = 600;
    int close = 0;
};
struct GLFWmonitor {};
struct GLFWcursor {};
static GLFWmonitor monitor;
static GLFWmonitor* monitors[] = {&monitor};
static GLFWvidmode videoMode{1920, 1080, 8, 8, 8, 60};
static GLFWwindow* current = nullptr;
static int created = 0, destroyed = 0, cursors = 0, cursorDestroyed = 0;
static bool failCreate = false;
static int error = 0;
static GLFWjoystickfun joystickCallback = nullptr;
static GLFWmonitorfun monitorCallback = nullptr;
static bool joystickPresent = true;
static bool failCursor = false;
static int iconCalls = 0;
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
int glfwGetInputMode(GLFWwindow*, int mode) { return mode == GLFW_CURSOR ? cursorMode : 0; }
void glfwSetWindowIcon(GLFWwindow*, int count, const GLFWimage* image) {
    ++iconCalls;
    if (count) { assert(count == 1 && image->width == 1 && image->height == 1); assert(image->pixels[0] == 0x12 && image->pixels[1] == 0x34 && image->pixels[2] == 0x56 && image->pixels[3] == 0xff); }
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
void glfwDefaultWindowHints() {}
void glfwWindowHint(int, int) {}
GLFWwindow* glfwCreateWindow(int w, int h, const char* title, GLFWmonitor*, GLFWwindow*) {
    if (failCreate) { error = GLFW_PLATFORM_ERROR; return nullptr; }
    ++created; auto* window = new GLFWwindow; window->width = w; window->height = h; window->title = title; return window;
}
void glfwDestroyWindow(GLFWwindow* window) { ++destroyed; delete window; }
GLFWwindow* glfwGetCurrentContext() { return current; }
void glfwMakeContextCurrent(GLFWwindow* window) { current = window; }
void glfwSetWindowUserPointer(GLFWwindow* w, void* user) { w->user = user; }
void* glfwGetWindowUserPointer(GLFWwindow* w) { return w->user; }
void glfwGetCursorPos(GLFWwindow*, double* x, double* y) { *x = 0; *y = 0; }
void glfwSetInputMode(GLFWwindow*, int, int) {}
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
void glfwWaitEventsTimeout(double) {}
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
    w->monitor = m; w->x = x; w->y = y; w->width = width; w->height = height;
}
GLFWcursor* glfwCreateStandardCursor(int) { ++cursors; return new GLFWcursor; }
void glfwSetCursor(GLFWwindow*, GLFWcursor*) {}
void glfwDestroyCursor(GLFWcursor* c) { ++cursorDestroyed; delete c; }
void glfwSwapBuffers(GLFWwindow*) {}
void glfwSwapInterval(int) {}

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
}
