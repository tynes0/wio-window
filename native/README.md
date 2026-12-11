Native implementation is header-only for now. This matches the Wio native binding
example pattern (scoped cpp::header). No Wio runtime header is required by the
bridge itself. See the project README
for versioned GLFW installation and ownership contract. No C++ main is required. The native header is `include/WioWindowNative.h`; `ResolveOpenGLProc` is a private same-producer renderer hook, not a Wio binding.
