# 3dGameTest

A minimal C++17 SDL3 + OpenGL 2.1 3D sandbox with grass terrain, five primitives, directional lighting and a free camera.

## Build (Windows / MinGW)

Place the SDL3 source distribution in `SDL3-3.4.2/` beside `CMakeLists.txt`, or provide an installed SDL3 CMake package via `SDL3_DIR`.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j
.\build\3dGameTest.exe
```

Controls: WASD move, mouse look, Space rise, Left Ctrl descend, Left Shift sprint, F1 wireframe, R reset, Escape toggle mouse capture. Close the window to quit.

Requires an OpenGL compatibility context. The initial grass is procedural colored geometry, not a texture. No physics or collisions yet.
