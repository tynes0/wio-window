#include <cassert>
#include "wiowindow_native.h"
struct GLFWwindow {
    void* user = nullptr;
};

void* glfwGetWindowUserPointer(GLFWwindow* window) {
    return window->user;
}

int main() {
    using namespace WioWindow::Native;
    GLFWwindow window, other;
    WindowRecord record{&window, false}, second{&other, false};
    window.user = &record;
    other.user = &second;
    OnKey(&window, 32, 0, GLFW_PRESS, 0);
    OnKey(&window, 32, 0, GLFW_REPEAT, 0);
    OnKey(&window, 32, 0, GLFW_RELEASE, 0);
    OnKey(&window, -1, 0, GLFW_PRESS, 0);
    OnKey(&window, 65, 0, GLFW_PRESS, 1);
    OnMouseButton(&window, 0, GLFW_PRESS, 1);
    OnCursor(&window, 10, 20);
    OnCursor(&window, 15, 25);
    OnScroll(&window, 1, 2);
    OnScroll(&window, -1, 3);

    for (unsigned index = 0; index < 257; ++index) {
        OnCharacter(&window, 0x1f600);
    }


    PublishInput(record);
    PublishInput(second);

    assert(record.frame.keys[32] == (Pressed | Released | Repeated));
    assert(record.frame.keys[65] == (Pressed | Down));
    assert(record.frame.buttons[0] == (Pressed | Down));
    assert(record.frame.modifiers == 1);
    assert(record.frame.deltaX == 15 && record.frame.deltaY == 25);
    assert(record.frame.scrollX == 0 && record.frame.scrollY == 5);
    assert(record.frame.characterCount == 256 && record.frame.droppedCharacters == 1);
    assert(record.frame.characters[0] == 0x1f600);
    assert(second.frame.keys[65] == 0);

    PublishInput(record);
    assert(record.frame.keys[32] == 0 && record.frame.keys[65] == Down);
    assert(record.frame.buttons[0] == Down && record.frame.deltaX == 0);
    assert(record.frame.scrollY == 0 && record.frame.characterCount == 0 && record.frame.droppedCharacters == 0);
    assert(record.frameX == 15 && record.frameY == 25);
    OnKey(&window, 65, 0, GLFW_RELEASE, 0);

    PublishInput(record);
    assert(record.frame.keys[65] == Released);
}
