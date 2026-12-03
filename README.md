# softprojector

Build the project with Qt/CMake or Qt/qmake in the IDE or toolchain of your choice.

CMake build:

```
cmake -S . -B build-cmake -DCMAKE_PREFIX_PATH="<PathToQt>/<Version>/<Kit>" -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake --parallel
```

On macOS with Qt 6, the CMake build creates a universal `x86_64;arm64` app bundle by default.

If the NDI SDK is installed, CMake enables NDI slide output automatically. On macOS it looks in `/Library/NDI SDK for Apple`; set `NDI_SDK_ROOT` to use another SDK location.

Qt Creator now uses the normal shadow-build output folders for this project. Deploy from the executable inside your selected build directory, for example `src/build/<kit-name>/release/SoftProjector.exe` on Windows.

Windows deployment:

```
.\windeployqt.exe --qmldir "<ProjectDirectory>\\src" "<PathToBuiltExe>"
```

macOS deployment:

```
macdeployqt "<PathToAppBundle>/SoftProjector.app" -qmldir="<ProjectDirectory>/src"
```

For universal macOS qmake builds with Qt 6, the project file sets `QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64`.
