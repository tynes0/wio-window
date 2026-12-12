# 0.4.0-rc.2 qualification — 2026-12-11

Platform: Windows x64 MinGW, actual desktop session. Compiler: local Wio
releases/0.20.30 candidate, compiler fix commit 4f292d0f (metadata still 0.20.29), not an unmodified published
package. Required fixes: KI-038, KI-039, KI-040. No full Wio compiler suite was
run for this library task.

| Check | Result |
|---|---|
| GCC C++20 strict warnings InputFrameMock | PASS, local Windows run |
| GCC C++20 strict warnings WindowContractMock | PASS, includes opacity rejection without mutation |
| Linux/macOS ASan + UBSan mocks | PASS, GitHub Actions on b8fed82; not a real desktop qualification |
| Compile-only C++ signature contract for 111 native declarations | PASS |
| Dependency installer safety | PASS, 8 Python unit tests; archive/member hashes checked |
| Wio library and all four consumer frontend checks | PASS |
| VM real hidden desktop smoke | PASS |
| VM input/window/lifecycle contracts | PASS, factory last-reference destruction and restart IDs |
| VM application/EventPump | PASS, same-frame input ordering and non-owning close contract |
| VM OpenGL | PASS, real sharing, shared texture, release/wrong-current rejection and deletion |
| VM static library from installed runtime | PASS, isolated MinGW Release build |
| Native Release final acceptance/static library | PASS, all four application suites and static library; built last |
| Native/VM application parity | PASS, raw stdout/stderr and exit code match in all four suites |
| Portable mock/tool CI | PASS, Windows, Linux, macOS on b8fed82, run 48706495501 |
| Physical input, fullscreen/DPI, hotplug/gamepads | Manual qualification still required |
| Linux/macOS desktop | Not qualified; portable mock CI is not desktop support |

The original smoke also passes using published Wio 0.20.29. Full new acceptance
requires the candidate fixes above. Evidence JSON stays outside Git under
build/validation; reports include command, output, exit code and timing. New
reports include compiler SHA-256 and source revision/dirty state. The private
C++ renderer hook remains same-cohort, not a public Wio pointer API.

The smoke uses PrintLine and both backends produce the existing CR-CR-LF suffix
(upstream KI-037 remains open). The parity comparison preserves those bytes;
it does not silently normalize away the known newline problem. The other three
programs print exact markers without line endings.

Local installed-toolchain reports (ignored, not shipped as source):
VM 20261211T032257.213712Z-49916.json;
native 20261211T032431.093443Z-18296.json. Compiler SHA-256 is recorded in both.
The native run completed 2026-12-11 03:38:48 UTC. Code was qualified with the
working changes from 4a6ba02; later changes only canonicalized Python fixtures
and updated documentation. The eight Python tests were rerun separately.

CI: https://github.com/tynes0/wio-window/actions/runs/48706495501
