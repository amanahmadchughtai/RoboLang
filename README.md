# RoboLang Compiler

RoboLang is a small language for robot movement instructions. This project is its educational
compiler, written in C++17: lexical analysis, syntax analysis and semantic analysis, with a
console program, a Qt desktop interface and a robot simulator with a 3D view.

Compiler Construction Project, University of South Asia
Alishba Abrar (B-29811), Aman Ahmad (B-29859)

```
START
INT steps = 5;
MOVE FORWARD steps;
TURN RIGHT;
WAIT 2;
PRINT "Robot instructions accepted";
STOP
```

## Run in VS Code (Windows)

### 1. Install once

1. **Visual Studio Code** with the **C/C++** extension from Microsoft.
2. **The Microsoft C++ compiler**: *Build Tools for Visual Studio 2022* (or Visual Studio 2022) with
   the workload *Desktop development with C++*. VS Code is only an editor and needs this compiler.
3. **Qt 6**: in the Qt installer select *Qt 6.12.1 > MSVC 2022 64-bit*.

The project looks for Qt in `C:\Qt\6.12.1\msvc2022_64`. For another folder, set the environment
variable `QT_FOLDER`.

### 2. Desktop program (GUI)

1. In VS Code choose *File > Open Folder* and select this folder (the one with `CMakeLists.txt`).
2. If VS Code asks, choose *Yes, I trust the authors*.
3. Press **Ctrl+F5**. The program is built and started.

| Action | How |
|---|---|
| Build only | **Ctrl+Shift+B** (runs `build.bat`) |
| Run the 75 tests | *Terminal > Run Task > Run the 75 tests* |
| Console version | Choose *RoboLang (console)* in the *Run and Debug* panel |

In the program: **F5** compiles, **F6** compiles and starts the simulator. The buttons *Demo 1*,
*Demo 2* and *Demo 3* open three easy programs. The *Examples* menu opens all sample programs. Click a diagnostic, token or tree node to jump to its source line.

The finished program is in `build_vscode\Release`, together with the Qt files it needs.

If Windows reports that *an Application Control policy has blocked this file*, Smart App Control has
stopped the new, unsigned program. This is a Windows setting and not an error in the project.

### 3. Console program (no Qt needed)

Open the *Developer Command Prompt for VS 2022* from the Start menu, go to this folder and run:

```
build_console.bat
run_samples.bat
build_console\robolang.exe samples\03_valid_if_else.robo --all
```

`build_console.bat` also works with MinGW. It runs the test suite after building.

| Option | Shows |
|---|---|
| `--tokens` | Token table (phase 1) |
| `--ast` | Abstract syntax tree (phase 2) |
| `--symbols` | Symbol table (phase 3) |
| `--run` | Simulation on a text grid |
| `--all` | Everything above |

Exit codes: 0 valid, 1 compilation errors, 2 wrong usage, 3 runtime error.

## Run on Ubuntu (optional)

Tested on Ubuntu 26.04 with Qt 6.10. Run these commands in the project folder:

```
sudo apt update && sudo apt install -y build-essential cmake qt6-base-dev
cmake -S . -B ~/robolang -DROBOLANG_GUI_TESTS=ON
cmake --build ~/robolang
~/robolang/robolang_tests
~/robolang/robolang_gui
```

`~/robolang/robolang_gui_tests` checks the interface automatically with real clicks (22 checks).
`~/robolang/robolang_random 100000` compiles and runs 100,000 random programs.

## Folders

| Path | Contents |
|---|---|
| `src/core` | Compiler phases and simulator engine. Plain C++, independent from Qt |
| `src/cli` | Console program |
| `src/gui` | Qt Widgets desktop program |
| `.vscode`, `build.bat` | VS Code settings and the build script |
| `tests` | Test suite (75 cases), interface check and random-program check |
| `images` | Pictures of the robot for the window |
| `samples` | Three easy demos, and valid, lexical, syntax, semantic and runtime error programs |
| `docs` | Documentation, slides, poster, code explained line by line, all code in one file, language specification, test matrix, screenshots |
