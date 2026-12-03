# softprojector (Qt 6 / macOS / NDI fork)

This is an unofficial fork / side project of the main [SoftProjector 2](https://github.com/SoftProjector/softprojector) project. It is not affiliated with or endorsed by the SoftProjector team. It was developed independently on a Qt 6 port, so its git history is unrelated to upstream and it cannot be merged directly.

Main additions: secondary Bible version side-by-side view, optional NDI output, macOS support, and UI font settings. See [CHANGES.md](CHANGES.md) for the full list.

Licensed under the GNU GPL v3, like upstream. See `LICENSE`.

Build the project with Qt/CMake or Qt/qmake in the IDE or toolchain of your choice.

CMake build:

```
cmake -S . -B build-cmake -DCMAKE_PREFIX_PATH="<PathToQt>/<Version>/<Kit>" -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake --parallel
```

On macOS with Qt 6, the CMake build creates a universal `x86_64;arm64` app bundle by default.

If the NDI SDK is installed, CMake enables NDI slide output automatically. On macOS it looks in `/Library/NDI SDK for Apple`; set `NDI_SDK_ROOT` to use another SDK location.

NDI is optional. The NDI SDK is **not** included and must be installed separately by anyone who wants NDI output. The NDI runtime is loaded dynamically, so the app runs normally without it.

Qt Creator now uses the normal shadow-build output folders for this project. Deploy from the executable inside your selected build directory, for example `src/build/<kit-name>/release/SoftProjector.exe` on Windows.

Windows deployment:

```
.\windeployqt.exe --qmldir "<ProjectDirectory>\\src" "<PathToBuiltExe>"
```

Windows translations: after building, copy the compiled translations and flag images into a `translations` folder next to `SoftProjector.exe`, otherwise the language list will be empty. From the repository root in PowerShell:

```
New-Item -ItemType Directory -Force "<PathToBuiltExeFolder>\translations"
Copy-Item src\translations\softpro_*.qm, src\translations\flag_*.png "<PathToBuiltExeFolder>\translations\"
```

On macOS the CMake build copies these into the app bundle automatically (`Contents/Resources/translations`).

macOS deployment:

```
macdeployqt "<PathToAppBundle>/SoftProjector.app" -qmldir="<ProjectDirectory>/src"
```

For universal macOS qmake builds with Qt 6, the project file sets `QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64`.

<img width="2059" height="997" alt="image" src="https://github.com/user-attachments/assets/47f76f2d-0733-4c69-8c68-767cefa69b73" />

<img width="844" height="788" alt="image" src="https://github.com/user-attachments/assets/73931187-1caf-4bf3-9760-aae1d2d1ed86" />


