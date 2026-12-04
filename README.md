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

## Rhema "Send to App" protocol (AI Detection)

SoftProjector listens for Bible references from Rhema on a local socket. Each connection carries one JSON line ending in `\n`; SoftProjector answers with one JSON line and closes the connection.

| Platform | Endpoint |
| --- | --- |
| Windows | Named pipe `softprojector2` (`\.\pipe\softprojector2`) |
| Linux | Local socket name `softprojector2` |
| macOS | Unix domain socket at the fixed path `/tmp/softprojector2.sock` |

On macOS a bare local-socket name would resolve to the per-user `$TMPDIR`, so the fixed `/tmp` path is used instead. Qt clients must pass the full path, e.g. `QLocalSocket::connectToServer("/tmp/softprojector2.sock")`. The socket is world-accessible, so on a Mac shared by several users another account could send references to it.

Example request (`protocol` 1, action `show_bible_reference`):

```
{"protocol":1,"action":"show_bible_reference","request_id":"t1","book_number":43,"chapter":3,"verse_start":16,"verse_end":16}
```

Quick test on macOS:

```
echo '{"protocol":1,"action":"show_bible_reference","request_id":"t1","book_number":43,"chapter":3,"verse_start":16}' | nc -U /tmp/softprojector2.sock
```

A successful reply is `{"ok":true,"protocol":1,"request_id":"t1"}`. Errors return `"ok":false` with `error` set to `parse_error`, `unsupported_protocol`, `unknown_action`, `unknown_book` or `verse_out_of_range`.
