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

## Controls

| Player | Accelerate | Brake / reverse | Steer |
| --- | --- | --- | --- |
| Player 1 | W | S | A / D |
| Player 2 | Up arrow | Down arrow | Left / Right arrows |

Press **R** to restart the race and **Esc** to quit. Both players race at once; the first to complete three laps wins.
