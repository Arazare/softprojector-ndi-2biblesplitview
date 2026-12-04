# AGENTS.md

Guidance for AI coding agents working in this repository (SoftProjector, a Qt/C++ church projection app).

## Do NOT build the project yourself

- **Never run builds** (cmake, ninja, qmake, make, MSBuild, Qt Creator builds, etc.) on your own initiative.
- Do not launch the built executable to test it either.
- Make the code changes, then tell the user what was changed and ask them to build and test it themselves.
- Only build if the user explicitly asks you to in the current conversation.
- Do not modify or delete anything under `build/`, `build-*/` or `src/build/`.

## Project layout

- `src/headers/`, `src/sources/`: C++ headers and sources
- `src/ui/`: Qt Designer `.ui` files
- `CMakeLists.txt`: build definition (Qt 6)
- `WORK_PLAN.md`: task list and prompts

## Conventions

- Keep code platform-neutral (Windows and macOS). Use Qt APIs; avoid OS-specific code unless guarded with `Q_OS_*`.
- Operator UI settings live in `GeneralSettings` (`src/headers/settings.hpp`, `src/sources/settings.cpp`). Projected output fonts come from Themes, not from general UI font settings.
- Keep changes focused; do not touch unrelated code.
- Do not commit or push unless the user asks.
