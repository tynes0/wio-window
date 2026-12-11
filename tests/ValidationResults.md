# 0.4.0-rc.2 qualification — 2026-12-11

Platform: Windows x64 MinGW, actual desktop session. Compiler: local Wio
releases/0.20.30 candidate (metadata still 0.20.29), not an unmodified published
package. Required fixes: KI-038, KI-039, KI-040. No full Wio compiler suite was
run for this library task.

| Check | Result |
|---|---|
| GCC C++20 strict warnings InputFrameMock | PASS, local Windows run |
| GCC C++20 strict warnings WindowContractMock | PASS, includes opacity rejection without mutation |
| ASan/UBSan | Historical rc.1 evidence only; not rerun locally in this pass |
| Compile-only C++ signature contract for 111 native declarations | PASS |
| Dependency installer safety | PASS, 8 Python unit tests; archive/member hashes checked |
| Wio library and all four consumer frontend checks | PASS |
| VM real hidden desktop smoke | PASS |
| VM input/window/lifecycle contracts | PASS, factory last-reference destruction and restart IDs |
| VM application/EventPump | PASS, same-frame input ordering and non-owning close contract |
| VM OpenGL | PASS, real sharing, shared texture, release/wrong-current rejection and deletion |
| VM static library from installed runtime | PASS, isolated MinGW Release build |
| Native Release final acceptance/static library | PENDING, intentionally last |
| Physical input, fullscreen/DPI, hotplug/gamepads | Manual qualification still required |
| Linux/macOS desktop | Not qualified; portable mock CI is not desktop support |

The original smoke also passes using published Wio 0.20.29. Full new acceptance
requires the candidate fixes above. Evidence JSON stays outside Git under
build/validation; reports include command, output, exit code and timing. New
reports include compiler SHA-256 and source revision/dirty state. The private
C++ renderer hook remains same-cohort, not a public Wio pointer API.
