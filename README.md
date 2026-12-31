# verlet ![Stars](https://img.shields.io/github/stars/realTristan/verlet?color=brightgreen) ![Watchers](https://img.shields.io/github/watchers/realTristan/verlet?label=Watchers)

Verlet is a physics engine built from scratch. It currently has Python (pygame) and C++ (SFML) implementations. The Python implementation can be found on my research GitHub account. (Simpson Computer Technologies Research)

![The menu demo: balls and a soft body in a circle, next to a rope](.github/menu.webp)

### Lines of Code
`3079`

### SFML Graphics Library
Verlet uses SFML v2.6 for graphics. Eventually, it will transition to [CGL](https://github.com/realTristan/CGL), my custom OpenGL graphics library.

# Build
You need a C++20 compiler and [CMake](https://cmake.org/download/). Run these from the root of the repository, on Windows, macOS or Linux:

```
cmake -B out
cmake --build out --config Release --target run
```

If SFML 2.6 isn't installed, then CMake downloads and builds SFML 2.6.2. SFML 3 has a different API, so it doesn't count. That takes a few minutes the first time.

- **Windows**: Visual Studio 2022 or MinGW. For MinGW, add `-G "MinGW Makefiles"` to the first command.
- **macOS**: `xcode-select --install`, then `brew install cmake`. Homebrew only has SFML 3, so CMake builds SFML 2.6.2 for you
- **Linux**: `sudo apt install g++ cmake libsfml-dev`. Without `libsfml-dev`, SFML needs `libx11-dev libxrandr-dev libxcursor-dev libudev-dev libfreetype-dev libgl-dev` to build.

### Without CMake
`make` builds and runs it too, on Linux and Windows. On Linux it uses `libsfml-dev`. On Windows it uses the SFML v2.6.0 files in this repository, which only work with the same MinGW version that they were built with:
- https://www.sfml-dev.org/files/SFML-2.6.0-windows-gcc-13.1.0-mingw-64-bit.zip
- https://github.com/brechtsanders/winlibs_mingw/releases/download/13.1.0-16.0.5-11.0.0-msvcrt-r5/winlibs-x86_64-posix-seh-gcc-13.1.0-mingw-w64msvcrt-11.0.0-r5.7z

# Demos
Run one by its name, from the root of the repository (that's where the font is): `./out/verlet fluid` or `make DEMO=fluid`. Click to add more balls, and drag them with the right mouse button. In `rope`, `cloth`, `soft-body` and `rotating` drag with the left one. Pull the cloth hard enough and it rips.

- `circles` (default), `fluid`, `rotating`, `rope`, `cloth`, `soft-body`
- `line`, `ball`, `open-circle`, `closed-circle`, `open-rect`, `closed-rect`, `line-collider`, `screen-collider`, `menu`, `grid`

`menu` has buttons to turn the colliders, a rope, a cloth and a soft body on and off.

# How it works
A `World` has balls, and sticks that keep two balls at the same distance. Ropes, cloth and soft bodies are made out of those (`Bodies`). Every step takes 1/120 of a second, no matter what the framerate is:

1. Move every ball by its speed and gravity.
2. Put the balls in a grid, so that only the ones close to each other are checked for collisions.
3. Fix the sticks, collisions and colliders. Fixing one breaks the ones next to it a bit, so this is repeated 6 times.

```cpp
World world(800, 600);
ScreenCollider screen(800, 600);

Body rope = Bodies::create_rope(&world, Vec2D<float>(400, 50), Vec2D<float>(600, 50), 20);
rope.balls.front()->is_pinned = true;

world.step(FixedClock::TIME_STEP, [&](VerletBall *ball) { screen.apply(ball); });
```

# Tests
The tests don't open a window. The drawing test is skipped if there isn't a screen: `make test`, or with CMake:

```
cmake --build out --config Release
ctest --test-dir out -C Release
```

`make benchmark` compares checking every ball for collisions, the grid, and a `World` (which uses the grid too, but solves everything 6 times). These are the times for one physics step, on a Linux cloud machine:

| Balls | Every ball | Grid | World |
| --- | --- | --- | --- |
| 400 | 0.15 ms | 0.06 ms | 0.07 ms |
| 1000 | 1.13 ms | 0.17 ms | 0.23 ms |
| 5000 | 25.3 ms | 0.96 ms | 1.34 ms |

All of the balls are drawn at once, instead of one at a time. The same machine doesn't have a graphics card, and there a frame with 2000 balls went from 144 ms to 7 ms.

# Previews
<p>
  <img src=".github/fluid.webp" width="400" alt="fluid: hundreds of balls in a circle">
  <img src=".github/cloth.webp" width="400" alt="cloth: a hanging cloth that rips">
  <img src=".github/soft-body.webp" width="400" alt="soft-body: a pile of soft circles and squares">
  <img src=".github/rope.webp" width="400" alt="rope: a swinging rope, and one that holds balls">
</p>



https://github.com/realTristan/verlet/assets/75189508/5fd79ba6-6369-4ab3-b510-0cdba65f4f4d


https://github.com/realTristan/pyverlet/assets/75189508/09cd6759-2277-45d8-8948-0acf13d17325


https://github.com/realTristan/pyverlet/assets/75189508/d467f252-49c7-4505-a21b-5e276d26c687


# Style
`make format` formats the code, and `make lint` checks it (including missing curly brackets). They need `clang-format` and `clang-tidy`.

# License
The font is Liberation Sans, which has [its own license](assets/fonts/LiberationSans-LICENSE.txt), and so does SFML. Verlet's own code is MIT:

MIT License

Copyright (c) 2023 Tristan

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
