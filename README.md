# verlet ![Stars](https://img.shields.io/github/stars/realTristan/verlet?color=brightgreen) ![Watchers](https://img.shields.io/github/watchers/realTristan/verlet?label=Watchers)

Verlet is a physics engine built from scratch. It currently has Python (pygame) and C++ (SFML) implementations. The Python implementation can be found on my research GitHub account. (Simpson Computer Technologies Research)

### Lines of Code
`2196`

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
- **macOS**: `xcode-select --install`
- **Linux**: `sudo apt install g++ cmake libsfml-dev`. Without `libsfml-dev`, SFML needs `libx11-dev libxrandr-dev libxcursor-dev libudev-dev libfreetype-dev libgl-dev` to build.

### Without CMake
`make` builds and runs it too. On Linux it uses `libsfml-dev`. On Windows it uses the SFML v2.6.0 files in this repository, which only work with the same MinGW version that they were built with:
- https://www.sfml-dev.org/files/SFML-2.6.0-windows-gcc-13.1.0-mingw-64-bit.zip
- https://github.com/brechtsanders/winlibs_mingw/releases/download/13.1.0-16.0.5-11.0.0-msvcrt-r5/winlibs-x86_64-posix-seh-gcc-13.1.0-mingw-w64msvcrt-11.0.0-r5.7z

# Demos
Run one by its name, from the root of the repository (that's where the font is): `./out/verlet fluid` or `make DEMO=fluid`. Click to add more balls.

- `circles` (default), `fluid`, `rotating`
- `line`, `ball`, `open-circle`, `closed-circle`, `line-collider`, `screen-collider`, `menu`, `grid`

# Tests
The tests don't open a window: `make test`, or with CMake:

```
cmake --build out --config Release
ctest --test-dir out -C Release
```

`make benchmark` compares the grid to checking every ball for collisions. These are the times for one physics step, on a Linux cloud machine:

| Balls | Every ball | Grid |
| --- | --- | --- |
| 400 | 0.17 ms | 0.08 ms |
| 1000 | 1.09 ms | 0.17 ms |
| 5000 | 28.3 ms | 0.97 ms |

# Previews
<img width="350" height="300" alt="Screenshot 2023-07-02 at 6 16 56 PM" src="https://github.com/realTristan/pyverlet/assets/75189508/1b873a68-162c-46ef-967f-6f6d1c39c3c1">
<img width="430" height="300" alt="Screenshot 2023-07-01 at 8 13 59 PM" src="https://github.com/realTristan/pyverlet/assets/75189508/692cd07b-5900-4296-ba5d-9f71fff5aeec">
<img width="782" alt="Screenshot 2023-07-03 at 1 25 23 PM" src="https://github.com/realTristan/pyverlet/assets/75189508/ff8fefe5-b300-4802-8538-9e714525e38c">



https://github.com/realTristan/verlet/assets/75189508/5fd79ba6-6369-4ab3-b510-0cdba65f4f4d


https://github.com/realTristan/pyverlet/assets/75189508/09cd6759-2277-45d8-8948-0acf13d17325


https://github.com/realTristan/pyverlet/assets/75189508/d467f252-49c7-4505-a21b-5e276d26c687


# Style
`make format` formats the code, and `make lint` checks it (including missing curly brackets). They need `clang-format` and `clang-tidy`.

# License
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
