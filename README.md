# 2 Player 3D F1 Racing

A split-screen, two-player racing game written in C++ with [raylib](https://www.raylib.com/). Race three laps around a 3D circuit and compare lap times.

## Download

Clone this repository:

```bash
git clone https://github.com/amul-yav/f1racinggame.git
cd f1racinggame
```

The game source is `main.cpp`. The `raylib/` folder contains the raylib library source used to build it.

## Build and run on Linux

Install a C++ compiler, CMake, and raylib's Linux build dependencies. On Ubuntu or Debian:

```bash
sudo apt update
sudo apt install build-essential cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev
```

Build raylib and then the game from the repository root:

```bash
cmake -S raylib -B build -DBUILD_EXAMPLES=OFF
cmake --build build
g++ -std=c++11 main.cpp -Iraylib/src build/raylib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11 -o twincars
./twincars
```

The prebuilt `twincars` file, if present in the repository, is for 64-bit Linux and may not run on other operating systems. Build the game on your own system using the steps above.

## Build and run on Windows

These instructions use [MSYS2](https://www.msys2.org/) with its UCRT64 environment. Install MSYS2, open **MSYS2 UCRT64** from the Start menu, then install the compiler, CMake, and Git:

```bash
pacman -Syu
pacman -S --needed git mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake
```

Clone the repository in that terminal if you have not already, then build raylib and the game from the repository folder:

```bash
git clone https://github.com/amul-yav/f1racinggame.git
cd f1racinggame
cmake -S raylib -B build-raylib -G "MinGW Makefiles" -DBUILD_EXAMPLES=OFF
cmake --build build-raylib
g++ -std=c++11 main.cpp -Iraylib/src build-raylib/raylib/libraylib.a -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 -o twincars.exe
./twincars.exe
```

If you already cloned the repository, skip the `git clone` and `cd f1racinggame` commands. Run the game from the same UCRT64 terminal after building.

## Controls

| Player | Accelerate | Brake / reverse | Steer |
| --- | --- | --- | --- |
| Player 1 | W | S | A / D |
| Player 2 | Up arrow | Down arrow | Left / Right arrows |

Press **R** to restart the race and **Esc** to quit. Both players race at once; the first to complete three laps wins.
