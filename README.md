# 3dGameTest

C++17 procedural 3D sandbox using SDL3 GPU and Direct3D 12 on Windows. Grass, flagstone road, primitives and walkable two-storey house are baked into a static GPU vertex buffer. Door meshes for both states are uploaded at startup. Camera and collision remain on CPU; HLSL performs projection and directional lighting on GPU.

## Build (Windows / MinGW)

Use the local SDL3 3.4.2 MinGW development SDK at `SDL3-3.4.2/x86_64-w64-mingw32`. Requires a Direct3D 12 capable GPU/driver and Windows `d3dcompiler_47.dll`; shaders compile at startup, no DXC setup needed.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 8
.\build\3dGameTest.exe
```

The console logs the SDL_GPU backend and uploaded vertex count. Controls: WASD, mouse, Space jump, Shift sprint, H house, E door, F1 wireframe (if supported), F2 fly (Space/Ctrl up/down), R reload, Escape mouse capture. Close the window to quit.

This is an experimental Windows renderer; no textures, shadow maps or performance benchmark yet.
