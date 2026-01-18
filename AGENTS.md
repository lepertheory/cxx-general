# Repository Guidelines

## Project Structure & Module Organization
- Core library code lives at the repo root and in module directories such as `Arb/`, `ArbInt/`, `INIFile/`, `Timestamp/`, `ValReader/`, `get_errorText/`, `tokenize/`, `trim/`, `utilities/`, and `wrapText/`.
- Source files use `.c++` and headers use `.h++` (for example, `Arb/Arb.c++`, `Arb/Arb.h++`).
- Tests live in `Tests/` with their own `Tests/CMakeLists.txt`.
- Version metadata is stored in `config/VER_MAJOR`, `config/VER_MINOR`, and `config/VER_PATCH`.
- Build outputs are typically placed in `build/` (avoid editing generated files like `CMakeCache.txt` or `build.ninja`).

## Build, Test, and Development Commands
- `./generate-build` configures a Ninja build in `build/` using Homebrew LLVM (`clang`, `clang++`).
- `cmake -S . -B build -GNinja` configures the build directory manually.
- `cmake --build build` builds the shared library and module objects.
- `ctest --test-dir build` runs the CTest suite (note: `longDiv_test` is disabled in CMake because it is extremely slow).

## Coding Style & Naming Conventions
- C++20 is required (`CMAKE_CXX_STANDARD 20`).
- Follow the existing formatting: two-space indentation, braces on the same line, and banner-style block comments at section boundaries.
- Keep current naming patterns: `PascalCase` class names (e.g., `Arb`, `ArbInt`), `camelCase`/`PascalCase` member functions (e.g., `Base`, `PointPos`), and test executables named `*_test`.

## Testing Guidelines
- Tests are simple executables added in `Tests/CMakeLists.txt` and registered with `add_test`.
- Name test sources after the unit under test (for example, `Tests/NumInfo.c++` builds `NumInfo_test`).
- If you add a test, ensure it is wired into CTest and runs quickly enough for CI/local iteration.
- Add regression tests for every change, with comments explaining why the before and after behaviors are valid.

## Commit & Pull Request Guidelines
- Recent commit messages are short, descriptive sentences; there is no strict convention. Use a concise summary line that explains the change.
- PRs should include a brief rationale, test results (commands + outcome), and any toolchain assumptions (for example, LLVM via Homebrew). Link related issues when relevant and call out skipped/disabled tests.

## Configuration Notes
- The default build script expects LLVM from Homebrew; if you use another toolchain, mention it in your change description.
- Bump `config/VER_*` only when intentionally changing the published library version.
