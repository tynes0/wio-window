# 0.4.0-rc.1 validation results

| Check | Result |
|---|---|
| GCC C++20 strict warnings / UBSan InputFrameMock | PASS |
| GCC C++20 strict warnings / UBSan WindowContractMock | PASS |
| Clang C++20 strict warnings / ASan + UBSan InputFrameMock, leak detection | PASS |
| Clang C++20 strict warnings / ASan + UBSan WindowContractMock, leak detection | PASS |
| Compile-only C++ signature contract for 111 native declarations | PASS |
| Case-sensitive project import closure: static library, 9 files | PASS (source inspection) |
| Case-sensitive example import closure: executable, 10 files | PASS (source inspection) |
| All 98 referenced GLFW API symbols present in bundled Win64 MinGW archive | PASS (symbol inspection, not actual link) |
| Wio project check / native static build / VM static build | NOT RUN — Wio compiler unavailable |
| Desktop example, native and VM | NOT RUN — Wio compiler unavailable |
| Real GLFW and OS-specific behavior | NOT RUN — only mock implementations tested |

The results above do not establish compiler ABI compatibility or OS/backend support. See README for qualification instructions. The private C++ renderer hook is not a Wio binding.
