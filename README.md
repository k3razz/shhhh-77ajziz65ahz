# FPS Engine Prototype

A C++17 first-person movement prototype. See the controls and build instructions below.

## Current prototype
- WASD movement relative to camera yaw
- Mouse look on both axes (moving the mouse up looks up)
- Space jumps once per press; holding Space does not auto-jump
- Ctrl smoothly crouches to 50% player height
- Shift slows walking
- Gravity and basic platform collision
- One large flat platform

## Build
Requirements: CMake 3.20+, a C++17 compiler, and OpenGL development libraries. GLFW is fetched automatically.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run `build/FPSPrototype` (or `build/Release/FPSPrototype.exe` on Windows).

Press Escape to release the mouse; press Enter to capture it again.

## Controls
| Key | Action |
| --- | --- |
| W / A / S / D | Move |
| Mouse | Look |
| Space | Jump (one jump per press) |
| Left Ctrl | Crouch |
| Left Shift | Slow walk |
| Escape | Release mouse / quit |
| Enter | Capture mouse again |

This is an early movement foundation, not yet a complete game or networked build.
