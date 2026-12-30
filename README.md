# 3dGameTest

C++17 procedural 3D sandbox using SDL3 GPU and Direct3D 12 on Windows. Grass, flagstone road, primitives and walkable two-storey house are baked into a static GPU vertex buffer. Door meshes for both states are uploaded at startup. Camera and collision remain on CPU; HLSL performs projection and directional lighting on GPU.

## Build (Windows / MinGW)

Use the local SDL3 3.4.2 MinGW development SDK at `SDL3-3.4.2/x86_64-w64-mingw32`. Requires a Direct3D 12 capable GPU/driver and Windows `d3dcompiler_47.dll`; shaders compile at startup, no DXC setup needed.

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 8
.\build\3dGameTest.exe
```

The console logs the SDL_GPU backend and uploaded vertex count. Controls: WASD, mouse, Space jump, Shift sprint, H house, E door, P world menu (teleport, flight, time presets and hour/minute adjustment), Space/Ctrl fly up/down, R reload, Escape settings (including wireframe). The world clock pauses while the P menu is open. Turning flight off returns you to the house. Close the window to quit.

## Combat

Select the rifle (slot 6 in the initial hotbar). Hold left click to fire, hold right click to aim and press R to reload. Gold hit markers confirm damage and red markers indicate a defeat. The sword uses the same line-of-sight checks. Zombies, slimes, bats and rock golems patrol the meadow, farm and wilds. They respawn after 16 seconds once the player leaves their home area.

## Exploring the countryside

Follow the lane east past the original terraces or choose **P ¡ú Explore** to visit successive points on the trail. Use **P ¡ú Spawn** to return. The home area is fixed. Outside it, the game streams 32 m tiles of rolling farmland, mountains and woodland around the player. Terrain and scenery regenerate from the same seed on return.

Each launch picks a new world seed and prints it to the console. To revisit a landscape, set `$env:GAME_WORLD_SEED = "1776"` in PowerShell before starting the game. Use `Remove-Item Env:GAME_WORLD_SEED` to restore random seeds.


## Asset pack (game.pak)

Every file under the local \`assets/\` directory is packed automatically after the game target builds. The generated archive is written beside \`3dGameTest.exe\` as \`game.pak\`; model loading checks this archive first and falls back to loose files when the archive or an entry is unavailable.

The archive is an uncompressed, indexed container. This keeps startup and random-access reads simple while allowing GLB files to be parsed directly from memory. Current GLB assets should be self-contained binary GLB files (embedded BIN chunk); external \`.bin\` sidecars are not resolved from the archive yet.

For a compact distribution folder, include \`3dGameTest.exe\`, \`game.pak\`, and the required runtime DLLs. The source \`assets/\` directory does not need to be shipped separately. To also copy loose files beside the executable during development, configure with:

\`\`\`powershell
cmake -S . -B build -G "MinGW Makefiles" -DGAME_COPY_LOOSE_ASSETS=ON
\`\`\`

The picture-frame file picker intentionally continues to load the image file selected by the player from its original path; it is not forced into the built-in asset archive.
