# Uplink Developer CD - desktop build

Use an out-of-source CMake build. The original makefiles, Visual Studio projects and HTML guides describe the old SDL 1.2 toolchain, not this port. Keep the original licensed data files in `uplink/bin`. The build copies the ten required `.dat` archives, `NotoSansDisplay-CondensedMedium.ttf` and `Noto-LICENSE.txt` next to the executable, not the old DLLs. Keep these files together. Run from a writable build directory. This is not a standalone distribution.

## Linux (Debian 13, GCC or Clang)

```sh
sudo apt install build-essential cmake ninja-build libgl-dev libglu1-mesa-dev libsdl2-dev libsdl2-mixer-dev libmikmod-dev libftgl-dev libfreetype-dev libtiff-dev
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
./build/release/uplink
```

The game needs desktop OpenGL with legacy fixed-function support, not OpenGL ES. SDL2 handles the window and input, SDL2_mixer handles effects and libmikmod decodes the original UNI music. Linux and macOS keep options, saves and `debug.log` under `~/.uplink`. Use a separate `HOME` for manual testing. Back up profiles before testing old saves. Compatibility between 32-bit and 64-bit saves is not verified.

## Windows x86-64 (MinGW-w64)

Use the MSYS2 UCRT64 shell, with the compiler and libraries from the same prefix. The tested cross-build produced a PE32+ executable on Linux; native execution is unverified. MSVC and the original installer are not targets of this build.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,sdl2-compat,sdl2-mixer,libmikmod,ftgl,freetype,libtiff}
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/windows --parallel
ctest --test-dir build/windows --output-on-failure
./build/windows/uplink.exe
```

Keep the MSYS2 UCRT64 `bin` directory on PATH for runtime DLLs, including compiler runtimes and transitive dependencies. Do not copy the Developer CD's 32-bit DLLs. Profiles and logs are in `users` beside the executable.

## macOS (Apple Clang, unverified)

Install Xcode Command Line Tools, CMake, Ninja, SDL2, SDL2_mixer, libmikmod, FTGL 2.4, FreeType and libtiff for the same architecture. The SDK must provide the legacy OpenGL framework. Point `CMAKE_PREFIX_PATH` at the installed dependency prefix (for example Homebrew, with `FTGL/ftgl.h` and `libftgl` present). This builds a command-line executable, not an app bundle.

```sh
cmake -S . -B build/macos -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build/macos --parallel
ctest --test-dir build/macos --output-on-failure
./build/macos/uplink
```

## Display and controls

The interface starts in Russian by default. Use the top-right button at startup or select **Русский** or **English** in the **Language** row in **Options** or **Options > Game**. The selected language is outlined. The change is immediate and survives a normal exit. You can also launch with `-game_russian` for English or `+game_russian` for Russian. Translation happens at display time. Company, server and program names stay searchable in English. The original save format and Latin-1 text input are unchanged. Use Latin characters for agent names and passwords.

First launch uses the desktop resolution. Existing profiles keep their saved mode if available. Graphics options take effect after restart. To select a specific window size, or reset fullscreen to the desktop, run one of these commands in the build directory (POSIX shell):

```sh
./uplink -graphics_fullscreen '!graphics_screenwidth' 1366 '!graphics_screenheight' 768
./uplink +graphics_fullscreen '!graphics_screenwidth' 0 '!graphics_screenheight' 0 -graphics_safemode
```

Choose **Options > Graphics > UI SCALE**, click **Apply Changes** and restart. Auto recalculates the scale at each launch: 150% at 1080p, 200% at 1440p and 300% at 2160p. Manual choices are 100, 125, 150, 175, 200, 250 and 300 percent. A manual choice stays fixed until you change it or select Auto again. On a smaller display the game temporarily limits the scale to keep at least 640x480 layout units visible. Scaling does not change the display mode. At 150% on Full HD the layout is 1280x720, with fonts rendered at the native display resolution.

```sh
./uplink '!graphics_uiscale' 200  # Larger controls and text
./uplink '!graphics_uiscale' 100  # Original size
./uplink '!graphics_uiscale' 0    # Auto
```

The game saves command-line changes. `+graphics_safemode` opens a smaller window at 100% for recovery. F9 saves `screenshot.bmp` at the drawable resolution in the profile directory. F12 saves the running game and exits. The map fits the available width and height without stretching.

## Tests

CTest checks the translation catalog, formatted messages, map bounds, zoom projection, mouse scaling and hit areas, Latin-1 input and `uplink -v`. For the optional Linux test, install `xvfb xauth xdotool imagemagick libgl1-mesa-dri`, configure with `-DUPLINK_GUI_TEST=ON`, rebuild and run CTest. The test uses an isolated X server, a temporary profile, software OpenGL and dummy audio. It checks fullscreen startup, screenshots, an explicit window size, language and scale persistence across restarts and F12 exit. It does not check physical audio output or play through a mission.
