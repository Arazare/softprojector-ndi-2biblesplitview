# Qt 6 / macOS Port Checklist

## In Progress

- [x] Replace Qt 5 multimedia loop shims in the projector path with Qt 6 APIs.
- [x] Bind the projector QML `MediaPlayer` to explicit Qt 6 `AudioOutput` and `VideoOutput` objects.
- [x] Switch projector seeking/mute/volume control to Qt 6 QML properties.
- [x] Fix the projector C++ mute bridge to call the correct QML method.
- [x] Set macOS universal qmake architectures to `x86_64 arm64`.
- [x] Add macOS deployment guidance with `macdeployqt`.
- [x] Disable the Windows-only dark-theme override outside Windows builds.

## Next Fixes

- [ ] Test the projector display path on Qt 6 with real video and audio files.
- [ ] Verify that projector playback works on macOS, not only in the in-app media preview.
- [ ] Check whether `QWidget::createWindowContainer(QQuickView)` behaves correctly in fullscreen on macOS Spaces.
- [ ] Validate multi-monitor projector placement on macOS when multiple displays are attached.
- [ ] Replace the Windows-only dark-theme override with a true cross-platform implementation.
- [ ] Review the module downloader URLs and move legacy `http://` endpoints to `https://` where supported.
- [ ] Decide whether to keep `qmake` as the primary build system or add a CMake build for long-term Qt 6 maintenance.

## Release Readiness

- [ ] Build a macOS app bundle with `macdeployqt`.
- [ ] Confirm that Qt plugins, QML imports, SQL driver plugins, and multimedia backends are present in the bundle.
- [ ] Test both Apple Silicon (`arm64`) and Intel (`x86_64`) output, or verify a universal bundle on macOS.
- [ ] If distributing outside development machines, sign the app bundle and validate launch on a clean Mac.
