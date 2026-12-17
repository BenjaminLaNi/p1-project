# Panum
*Named after Peter Ludvig Panum, a Danish physiologist and pathologist known among other things for his study of the measles epidemic in the Faroe Islands.*

Interactive **SIR epidemic simulator** with a contact network. Each person is a node and contacts are edges. The infection spreads tick by tick with age-group multipliers and distance-based transmission. You can configure a run, play it back and inspect people and their contacts.

Built in C11 with [SDL3](https://github.com/libsdl-org/SDL), [SDL_ttf](https://github.com/libsdl-org/SDL_ttf), and [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear).

## Features

- SIR compartments: **Susceptible** (green), **Infected** (red), **Recovered** (blue)
- Age groups: Child, Young, Adult and Senior; each with transmission, recovery, edge degree and distance multipliers
- Contact network with min/max degree and contact distance in cm
- Playback: play/pause, step, scrub the timeline, adjustable playback speed
- Graph view: pan, zoom, click a node or edge to inspect it
- Live stats: compartment counts, realized infection rate, average infection duration, eradication tick

## Preview

![Demonstration of the simulation running](/assets/demo.gif)
<img alt="Demonstration of the General UI" src="/assets/demo%201.png" title="Demonstration of the General UI" width="45%"/>
<img alt="Demonstration of Zoom, Inspector and Context Menu" src="/assets/demo%202.png" title="Demonstration of Zoom, Inspector and Context Menu" width="45%"/>
<img alt="Demonstration of Age Group Popup" src="/assets/demo%203.png" title="Demonstration of Age Group Popup" width="45%"/>
<img alt="Demonstration of a simulation mid-run" src="/assets/demo%204.png" title="Demonstration of a simulation mid-run" width="45%"/>

## Requirements

- Git
- [CMake](https://cmake.org/) **3.16** or newer (see `CMakeLists.txt`)
- A C compiler
- A system font (used for node labels):
  - Windows: Arial / Segoe UI / Tahoma
  - macOS: Arial / Helvetica
  - Linux: DejaVu Sans / Liberation Sans / FreeSans

## Cloning Repository

Clone **with submodules** so SDL3, SDL_ttf, and Nuklear are present:
```bash
git clone --recurse-submodules https://github.com/BenjaminLaNi/p1-project.git
```
If submodules aren't installed run:
```bash
git submodule update --init --recursive
```

### Installing SDL_ttf's vendored libraries
SDL_ttf has additional libraries it does not ship. You must run its install script before building:
#### Windows (PowerShell):
```bash
cd external/SDL_ttf/external
.\Get-GitModules.ps1
cd ../../..
```
#### Linux/macOS:
```bash
cd external/SDL_ttf/external
chmod +x download.sh   # if needed
./download.sh
cd ../../..
```

## Building and running
From the repository root run:
```bash
cmake -S . -B build
cmake --build build
```
Alternatively, you can open the folder in an IDE instead.
The executable and SDL DLLs/shared libraries are written in the same directory. The additional files are required for the model to run.
