# Maze Pathfinding System

The source document describes a maze pathfinding practice project. It says the
project is split into 8 subtasks, but only 7 are listed and explained in the
file. This repository implements those 7 subtasks as separate executables.

## Subprojects

1. `task1.exe` - read `maze.txt` and display the maze.
2. `task2.exe` - choose start/end and walk the maze manually.
3. `task3.exe` - choose start/end and search one path with DFS.
4. `task4.exe` - generate a random maze with DFS and display it.
5. `task5.exe` - dynamically show the DFS maze generation process.
6. `task6.exe` - generate a maze, choose start/end, and dynamically show DFS search.
7. `task7.exe` - generate a maze, choose start/end, and show the BFS shortest path.

## Build

Use MinGW/GNU Make with EasyX installed:

```sh
make
```

All executables are placed in `bin/`. The sample `maze.txt` is copied there too,
so run the file-reading tasks from `bin/`.

The build uses MinGW, EasyX, and `winmm`, because the assignment requires
EasyX graphics. If you build from a Visual Studio Developer Command Prompt
with EasyX configured for VS2022, use:

```sh
make TOOLCHAIN=msvc
```

The code is written in C style. Each `src/task*/main.c` file contains the
complete code for that task, without a shared maze implementation module.
