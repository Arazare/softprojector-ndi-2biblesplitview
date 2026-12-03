# Changes compared to upstream SoftProjector

This is a community fork of [SoftProjector/softprojector](https://github.com/SoftProjector/softprojector)
(GPL-3.0). It was developed independently on a Qt 6 port, so its git history is **not** shared with
upstream and it cannot be merged directly. Everything below is relative to upstream `master`
(commit `97a88e7`).

No NDI SDK files are included. NDI output is optional: the NDI runtime is loaded dynamically and the
app runs normally without it.

## Platform / build
- CMake build (Qt 6) alongside the existing qmake `.pro`; Windows and macOS (universal x86_64 + arm64
  app bundle, `Info.plist`, `.icns` icon, `macwindowutils.mm`).
- Startup logger (`startuplogger.*`) and a reworked `main.cpp` startup sequence.
- Fixed compact display windows not appearing on a second screen.
- Fixed negative QML animation durations and null image-provider warnings.
- Fixed `[[nodiscard]]` warnings (translator load, XML file open results).

## NDI output
- New `ndislidesender` streams the projected slide over NDI.
- NDI runtime is loaded dynamically, so the app starts and works without NDI installed.
- NDI output fades when display text is cleared.

## Display / projection
- Clearing display text (Shift+D) always fades.
- Reworked `projectordisplayscreen`, `DisplayArea.qml` and `imagegenerator`.
- `mediawidget` / media playback updates.

## Bible
- Fixed search for non-Latin text (e.g. Russian Bibles) and sharper search-result rendering.
- Secondary Bible version shown side by side with the main one, with swap and collapse.
  Verse is relocated by id when swapping.
- Bible tab main/secondary versions stay in sync with settings and projection.
- Book list: draggable, persisted width; Book and Chapter columns span the full tab height.
- Chapter pane: collapse toggle, 1-4 columns with auto-sized widths, column-major layout.
- "Order of the Bible Rendering" setting.
- English wisdom books and Gospels are colour-coded in the book list.
- "Keep" toggle preserves Bible book names across main-version changes.
- Fixed the Main Bible label not showing on start.

## Settings / UI
- App-wide UI font size, plus separate fonts for the UI and for the Bible/song panes
  (operator UI only; projected output fonts still come from Themes).
- Saved UI fonts are re-applied at the end of startup.
- Search result count label uses the default text colour.
- Settings pages reworked (`generalsettingwidget`, `biblesettingwidget`, `settings.*`).

## Translations
- Updated `.ts` / `.qm` for cs, de, hy, ru, ua, including the new Bible tab strings.

## Not included
- Build outputs, NDI SDK files, Qt DLLs and release zips.
