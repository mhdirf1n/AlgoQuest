# AlgoQuest VI - Vice Edition (Cinematic)

## One-time setup (MSYS2 UCRT64 terminal)
    pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib

## Build + run from VS Code / PowerShell
    cd "D:\DS ADV\AlgoQuest"
    .\build.ps1
(If scripts are blocked:  Set-ExecutionPolicy -Scope Process Bypass)

## Build + run from the MSYS2 UCRT64 terminal
    cd /d/"DS ADV"/AlgoQuest
    gcc -g -std=c11 -Wall -Wextra -O1 main.c graphics/*.c structures/*.c -o AlgoQuest.exe -lraylib -lopengl32 -lgdi32 -lwinmm && ./AlgoQuest.exe

Open the AlgoQuest folder itself in VS Code (File > Open Folder) so IntelliSense finds raylib.h.

## Keys
    F1   graphics quality: LOW -> HIGH -> ULTRA   (auto-lowers itself if FPS < 40)
    F2   reduced motion (no screen shake / flashes)
    ESC  back to the Vice Hub
    any key / click  skips the intro

## What is in this build
    * Phase 3.2 fixes + Phase 3.3 Sorting Performance Lab (COMPARE ALL)
    * GTA Edition neon theme, particles, screen shake, bursts
    * Cinematic renderer (graphics/fx.c): off-screen scene, 2x supersampling (ULTRA),
      GLSL post-processing: bloom + halo, chromatic aberration, colour grading,
      vignette, scanlines, film grain, WASTED desaturation
    * Living city backdrop: stars, clouds, 3-layer skyline with flickering windows,
      beacons, searchlight, traffic light-trails, sun reflection, lens flare
    * Intro sequence, letterbox "district discovered" banner, radar minimap,
      heat level / map completion, MISSION PASSED / WASTED quiz result, wanted-star streak
