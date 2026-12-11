# WioWindow code style

Apply these rules to both Wio and native C++ code.

- Use four spaces for indentation. Use PascalCase for project-owned file names, Wio realms and native
  namespaces. Imports must match the exact spelling of the target filename.
  Keep tool-required filenames (wio.makewio, CMakeLists.txt) and vendored GLFW
  headers/binaries unchanged. The public realm is `WioWindow`; private bindings use
  `WioWindow::Internal`, and native C++ symbols use `WioWindow::Native`.
- Separate consecutive functions, methods, constructors and destructors with
  one blank line. Always expand function bodies, even a single return.
- Use braces for conditional bodies except a simple early return. Use braces
  for loops and for conditional state changes. Do not put several statements
  on one line.
- Use blank lines to separate logically distinct phases of a function, such as
  setup, validation, work and result construction. Keep closely related
  statements together.
- Prefer descriptive names and short explanatory comments for non-obvious
  behavior, ownership invariants and deliberately repeated test actions.
- Preserve the actual Wio toolchain's std realm spelling until the v1 migration.
- Keep native adapters small and implement public policy in Wio when possible.

Use `wio project check` in the root library, then run a backend smoke test from
`examples/desktop` during routine development (default VM). Test both backends for release qualification or suspected ABI /
parity regressions. Preserve the same public behavior across backends.

The optional EventPump system is non-owning. Application.Start initializes the
runtime and creates windows; Application.Close releases graphics resources,
closes windows, and shuts down the runtime. Do not initialize or terminate GLFW
from EventPump: system teardown runs before application teardown.
