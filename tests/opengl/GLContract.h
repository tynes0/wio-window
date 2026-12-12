#pragma once

#include "WioWindowNative.h"

#if defined(_WIN32)
#define WIOWINDOW_GL_CALL __stdcall
#else
#define WIOWINDOW_GL_CALL
#endif

// Private qualification fixture, not a public renderer or a VM function pointer
// ABI. All lookups stay in the same native producer as the window's context.
namespace WindowGLContract
{
    using namespace WioWindow::Native;

    template<typename Function>
    inline Code Load(Id window, const char* name, Function& function)
    {
        GLFWglproc address = nullptr;
        const Code code = ResolveOpenGLProc(window, name, address);
        function = reinterpret_cast<Function>(address);
        return code;
    }

    inline Code CreateTexture(Id window, std::uint32_t& texture)
    {
        using Generate = void (WIOWINDOW_GL_CALL *)(int, unsigned*);
        using Bind = void (WIOWINDOW_GL_CALL *)(unsigned, unsigned);
        using Finish = void (WIOWINDOW_GL_CALL *)();
        Generate generate = nullptr;
        Bind bind = nullptr;
        Finish finish = nullptr;
        texture = 0;
        if (const Code code = Load(window, "glGenTextures", generate)) return code;
        if (const Code code = Load(window, "glBindTexture", bind)) return code;
        if (const Code code = Load(window, "glFinish", finish)) return code;
        generate(1, &texture);
        bind(0x0DE1u, texture);
        finish();
        return texture == 0 ? Fail(UnknownFailure, "OpenGL texture allocation failed") : 0;
    }

    inline Code IsTexture(Id window, std::uint32_t texture, bool& exists)
    {
        using Check = unsigned char (WIOWINDOW_GL_CALL *)(unsigned);
        Check check = nullptr;
        exists = false;
        if (const Code code = Load(window, "glIsTexture", check)) return code;
        exists = check(texture) != 0;
        return 0;
    }

    inline Code DeleteTexture(Id window, std::uint32_t texture)
    {
        using Delete = void (WIOWINDOW_GL_CALL *)(int, const unsigned*);
        Delete remove = nullptr;
        if (const Code code = Load(window, "glDeleteTextures", remove)) return code;
        remove(1, &texture);
        return 0;
    }
}

#undef WIOWINDOW_GL_CALL
