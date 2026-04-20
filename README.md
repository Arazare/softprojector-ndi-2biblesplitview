# softprojector

Build the project with Qt/qmake in the IDE or toolchain of your choice.

Qt Creator now uses the normal shadow-build output folders for this project. Deploy from the executable inside your selected build directory, for example `src/build/<kit-name>/release/SoftProjector.exe` on Windows.

Windows deployment:

```
.\windeployqt.exe --qmldir "<ProjectDirectory>\\src" "<PathToBuiltExe>"
```

macOS deployment:

```
macdeployqt "<PathToAppBundle>/SoftProjector.app" -qmldir="<ProjectDirectory>/src"
```

For universal macOS builds with Qt 6, the project file now sets `QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64`.
