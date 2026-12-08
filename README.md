# LVGL Simulator for VSCode

A minimal, ready-to-debug PC simulator for [LVGL](https://github.com/lvgl/lvgl)
and the [LVGL Editor](https://lvgl.io/pro). It runs LVGL in a desktop window
(SDL2, or LVGL's own Win32 driver on Windows) so you can build and debug
embedded GUIs without any hardware.

- `lvgl/` – LVGL as a git submodule
- `lv_conf.h` – LVGL configuration (SDL2 by default)
- `configs/` – the configurations the LVGL Editor turns into `lv_conf.h`
- `Kconfig` – LVGL's Kconfig plus the UI resolution, read by the LVGL Editor
- `ui/` – export your UI from the LVGL Editor here
- `src/` – `main.c` and the display/input setup
- `.vscode/` – build, run and debug configuration

## Get the project

```bash
git clone --recursive https://github.com/lvgl/lv_port_pc_vscode
```

If you cloned without `--recursive`, run `git submodule update --init`.

## Dependencies

You need **CMake** (≥ 3.16), a **C compiler**, **Python 3** and **SDL2**
(not on Windows, see below). CMake runs a Python script from LVGL to read
`lv_conf.h`. Without Python it still builds: CMake reads `lv_conf.h` with a
simpler fallback and prints a warning.

```bash
# Debian / Ubuntu
sudo apt install build-essential cmake python3 libsdl2-dev
# Arch
sudo pacman -S base-devel cmake python sdl2
# Fedora
sudo dnf install @development-tools cmake python3 SDL2-devel
# macOS
brew install cmake python sdl2
```

### Windows

Use LVGL's built-in Win32 driver. It needs nothing besides the compiler, so
you don't have to install SDL2.

1. Install Visual Studio with the _Desktop development with C++_ workload,
   CMake and [Python 3](https://www.python.org/downloads/) (tick _Add
   python.exe to PATH_).
2. MSVC can't do the step that reads `lv_conf.h`, so also run:

   ```bash
   pip install pcpp
   ```

3. Switch `lv_conf.h` to the Win32 driver, see
   [Use the Win32 driver](#use-the-win32-driver).

If you need SDL2 on Windows anyway, use [MSYS2](https://www.msys2.org/) and
keep `SDL2.dll` (in `C:\msys64\mingw64\bin`) on your `PATH`.

## Build and run

### In VSCode

1. Open the project folder and install the recommended extensions
   (_CodeLLDB_, _clangd_).
2. Press **F5** to build and start debugging.

`Ctrl+Shift+B` only builds; the **Run** task builds and runs without the debugger.

### From the command line

```bash
cmake -B build
cmake --build build -j
cmake --build build --target run
```

The `run` target starts the simulator from the project root, so the `A:ui`
asset path resolves to the `ui/` folder.

## Configuration

### Via lv_conf.h

LVGL is configured in `lv_conf.h`. Edit it and rebuild. CMake reads it again
on the next build.

### Via LVGL Pro

When you create a project with the LVGL Pro Editor, you pick a configuration and
options, and the Editor overwrites `lv_conf.h` with them:

- [`configs/sdl2.defconfig`](configs/sdl2.defconfig): SDL2 window. The default
  `lv_conf.h` is this plus the fonts the widgets demo uses.
- [`configs/windows.defconfig`](configs/windows.defconfig): LVGL's Win32 driver,
  Windows only.
- [`configs/fragments/`](configs/fragments/): the options (logging, monitors,
  asserts, redraw debug).

The window size is `UI_HOR_RES` × `UI_VER_RES`. The Editor writes them into
`lv_conf.h` from the resolution you pick. Without them,
[`src/main.c`](src/main.c) uses 800 × 480.

### Use the Win32 driver

To run on Windows without SDL2, change these three lines in `lv_conf.h`:

```c
#define LV_USE_OS LV_OS_WINDOWS
#define LV_USE_SDL 0
#define LV_USE_WINDOWS 1
```

`LV_USE_WINDOWS` is inside an `#if LV_USE_OS == LV_OS_WINDOWS` block, so it
only takes effect together with `LV_USE_OS`.

## Using your LVGL Editor UI

Export C code from the LVGL Editor into the [`ui/`](ui/) folder. It is detected
automatically and `main.c` calls `ui_init("A:ui")`. To show one of your screens, uncomment
the `lv_screen_load(...)` example in [`src/main.c`](src/main.c) and put your
screen's create function in it.
See [using exported C code](https://lvgl.io/docs/pro/integration/using-exported-c-code).

Until a UI is exported, the LVGL widgets demo runs.

## Support

- LVGL documentation: [https://lvgl.io/docs/open](https://lvgl.io/docs/open)
- LVGL Pro documentation: [https://lvgl.io/docs/pro](https://lvgl.io/docs/pro)
- LVGL forum: [https://forum.lvgl.io](https://forum.lvgl.io)
- Issues: [https://github.com/lvgl/lv_port_pc_vscode/issues](https://github.com/lvgl/lv_port_pc_vscode/issues)
