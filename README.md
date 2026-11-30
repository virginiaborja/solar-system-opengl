# Solar System OpenGL

A real-time 3D solar system simulation in C++ and OpenGL, with GLSL shaders, Phong lighting, textured planets, a procedural starfield, and elliptical orbits.

![Solar System](screenshots/solar-system.png)

## Features

- **GLSL shaders** — separate vertex/fragment programs for planets, the Sun, Saturn's rings, the skybox, and orbit trails, compiled and linked at runtime by a small `Shader` class.
- **Phong lighting** — ambient + diffuse + specular shading with the Sun as a single point light source; the Sun itself is unlit and gets a Fresnel-based rim glow instead.
- **Texture mapping** — JPG surface maps loaded with `stb_image` and applied with per-vertex UVs, including Earth's Moon. Any missing texture falls back to a generated solid-color texture, so the project still runs without the image files.
- **Starfield skybox** — a cube drawn at maximum depth with a fragment shader that hashes view directions into a procedural star grid, including blue-white, yellow, and orange-red stars over a deep-space gradient.
- **Elliptical orbits based on NASA data** — each planet has its own semi-major/semi-minor axis, orbital inclination, axial tilt, and relative orbital and rotational speeds, drawn as visible orbit trails. Distances and radii are scaled for visual clarity rather than to true scale.
- **Saturn's rings** — a flat quad with a fragment shader that discards fragments outside the ring radius and bands the remainder into golden-brown tones with soft alpha edges.
- **Free-fly and focus camera** — WASD/QE flight with mouse look and scroll zoom, plus number keys to snap the camera onto any body.
- **A small easter egg** — press `9`. 🛸

## Tech Stack

- **C++** — core simulation and rendering code
- **OpenGL** (3.3 core profile) — rendering API
- **GLSL** — vertex and fragment shaders
- **GLEW / GLFW** — extension loading and windowing/input, via `nupengl.core`
- **GLM** — vector and matrix math
- **stb_image** — texture loading (single-header, vendored — public domain, see [Credits](#credits))
- **Visual Studio 2022** — build environment (MSVC, x64)
- **NuGet** — `nupengl.core`, `nupengl.core.redist`, `glm`

## Build and Run

**Requirements:** Windows, Visual Studio 2022 with the *Desktop development with C++* workload, and a GPU supporting OpenGL 3.3.

1. Clone the repository and open `SolarSystem.sln` in Visual Studio.
2. Restore the NuGet packages — right-click the solution in Solution Explorer → **Restore NuGet Packages**. (The `packages/` folder is not committed; NuGet recreates it.)
3. Set the configuration to **Debug** or **Release** and the platform to **x64**.
4. Build the solution (`Ctrl+Shift+B`), then run (`F5`).

The executable loads shaders from `shaders/` and textures from `textures/` relative to its working directory. Visual Studio's default working directory is the project folder, so running from the IDE works as-is; if you launch the `.exe` directly, copy `shaders/` and `textures/` next to it or run it from the project folder.

## Controls

| Input | Action |
| --- | --- |
| `W` / `A` / `S` / `D` | Move camera forward / left / back / right |
| `E` / `Q` | Move camera up / down |
| Mouse | Look around |
| Scroll wheel | Zoom (field of view) |
| `+` / `=` | Double simulation speed (up to 128×) |
| `-` | Halve simulation speed (down to 0.0625×) |
| `0` | Focus camera on the Sun |
| `1` – `8` | Focus camera on Mercury through Neptune |
| `9` | Focus Neptune — and something is waiting there 👽 |
| `Esc` | Quit |

## Screenshots

![The full system: Sun, eight planets, inclined elliptical orbit paths, and Saturn's rings](screenshots/solar-system.png)

*The whole system at once — inclined elliptical orbit trails, Phong-lit planets, Saturn's banded rings, and the Sun's Fresnel corona.*

![ET standing on Neptune](screenshots/solar-system-9.png)

*Press `9`.*

## Project Structure

```
SolarSystem.sln
SolarSystem/
├── main.cpp            # Window setup, planet data, render loop, input
├── Camera.h/.cpp       # Free-fly camera (view matrix, keyboard/mouse/scroll)
├── Shader.h/.cpp       # GLSL program loading, compiling, uniform helpers
├── Sphere.h/.cpp       # UV-sphere mesh generation (positions, normals, UVs)
├── Planet.h            # Planet/orbit/moon data struct
├── TextureLoader.h/.cpp# stb_image texture loading + solid-color fallback
├── stb_image.h         # Vendored single-header image loader
├── shaders/            # planet, sun, ring, skybox GLSL shaders
└── textures/           # Planet surface maps
screenshots/
```

## Credits

- **Planet and Moon textures** — [Solar System Scope](https://www.solarsystemscope.com/textures/),
  licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/);
  their maps are derived from NASA imagery and elevation data.
- **`stb_image.h`** — [Sean Barrett](https://github.com/nothings/stb) (nothings/stb),
  released into the public domain (Unlicense), also available under MIT.
- **Orbital parameters** — NASA planetary fact sheets; distances and radii
  scaled for visual clarity rather than to true scale.

## About

Built for my Graphics Programming course at Palm Beach Atlantic University (Spring 2026).
