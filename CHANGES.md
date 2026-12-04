# Features and changes compared to upstream SoftProjector

This is an unofficial community fork / side project of
[SoftProjector 2](https://github.com/SoftProjector/softprojector) (GPL-3.0). It was developed
independently on a Qt 6 port, so its git history is **not** shared with upstream and it cannot be
merged directly. Everything below is relative to upstream `master` (commit `97a88e7`).

The NDI SDK is **not** included. NDI output is optional and the NDI runtime is loaded dynamically,
so the app runs normally without it.

Contents: [Platforms](#platforms-and-build) · [Display](#display-and-projection) · [NDI](#ndi-output) ·
[Bible tab](#bible-tab-operator-screen) · [Bible settings](#bible-settings-and-projection) ·
[Fonts](#application-fonts-operator-screen-only) · [Window](#main-window) · [Media](#media-tab) ·
[Translations](#translations) · [Fixes](#other-fixes)

---

## Platforms and build
- Builds with **CMake and Qt 6**, in addition to the existing qmake `.pro` file.
- **macOS support:** universal (x86_64 + arm64) app bundle, `Info.plist`, app icon, and data files kept
  in `Contents/Resources`. Translations are copied into the bundle automatically.
- On macOS the shortcut for turning the display on/off is **Ctrl+F1**, because the system reserves
  function keys. On Windows it is **Shift+D**.
- The macOS projector windows are normal windows, not native fullscreen Spaces, so they can stay in
  the background for NDI.
- An app launched from Finder uses the home folder for file dialogs, instead of the disk root.
- Startup logger (`startuplogger`) records the start-up sequence for troubleshooting.
- Windows and macOS share the same code. OS-specific parts are guarded with `Q_OS_*`.

## Display and projection
- **Transition animations:** slides fade into each other. New setting **Transition duration** (in ms,
  `0` = instant changes) in the General settings.
- **Always fade on clear:** clearing the display text (Shift+D / Display On/Off) fades out, whatever
  transition the previous slide used.
- **Compact display window:** new checkbox **Use compact resizable display window**. The slide and NDI
  output keep the selected screen resolution, but the projection is shown in a smaller, resizable
  window. This is useful for testing, for streaming-only setups, or when there is no second monitor.
  When it's off, the projection covers the whole screen, including the menu bar and Dock on macOS.
- Fixed compact display windows not appearing on a second screen.
- Reworked display pipeline (`projectordisplayscreen`, `DisplayArea.qml`, image provider) to make
  rendering and sizing more reliable, and to remove QML warnings at start-up (negative animation
  durations, null image provider).
- Text is drawn directly with the painter, so it stays sharp (vector text) on HiDPI screens.

## NDI output
All NDI features are optional and need the NDI runtime installed separately.
- **Stream slide output over NDI** (checkbox in General settings). Receivers such as OBS see
  SoftProjector as an NDI video source.
- **Custom NDI output resolution** (group box with width and height). When the compact display
  window is off, the projection window is sized to match.
- NDI output **fades** between slides with the same transition duration as the screen, and fades out
  when the text is cleared.
- The NDI runtime is **loaded dynamically**, so SoftProjector starts and works without it.
  If NDI isn't available, the checkbox is disabled with a tooltip, and enabling it shows an
  "NDI unavailable" message with the reason.

## Bible tab (operator screen)
- **Secondary Bible version:** pick a second version in a drop-down and see it **side by side** with
  the main version in the verse list. It follows the main version verse by verse. A verse missing in
  one version leaves an empty placeholder, so the rows stay aligned.
- **⇄ Swap button:** swaps the main and secondary versions and keeps the current verse.
- **< / > Collapse button** for the secondary section.
- The Bible tab's main and secondary versions stay **in sync with the Settings and with what is
  projected**. A verse that is already live is re-rendered when you change versions.
- **Keep** toggle button (book naming): keeps the book names of the current main Bible after the main
  Bible changes or is swapped, until you switch it off.
- **Chapter pane:**
  - **Chapter columns 1 / 2 / 3 / 4** buttons. Column widths are sized automatically and chapters
    are laid out column by column.
  - **Collapse button** that hides the column buttons only.
  - The Book and Chapter columns span the full height of the tab.
- **Draggable Book pane width.** The width, the chapter column count, the collapsed states and the
  Keep setting are all remembered between runs.
- **Colour-coded book list:** the wisdom books are shown on a bronze background and the Gospels on a
  dark red background, so they stand out when you pick a book. This works for the English and
  Russian book names.
- **Main Bible label** is shown correctly at start-up.
- **Search fixes:** search now works for non-Latin text such as Russian Bibles, results render more
  sharply, and the result-count label uses the normal text colour.

## Bible settings and projection
- **Order of the Bible Rendering** (Bible settings): choose which Bible is shown on top, in the
  middle and at the bottom of the projected screen, when more than one is used. Six orders:
  Primary / Secondary / Trinary in any sequence. Only the Bibles in use take a slot.
- Bible settings pages were reworked (alignment and caption alignment options, cleaner lists).
- Fixed the search highlighter so a new search pattern always applies.

## Application fonts (operator screen only)
New group **Application fonts (operator screen only)** in the General settings. These never change the
fonts of the projected output, which still come from Themes.
- **Interface size** (70 % to 180 %, 100 % = system default). It scales the whole operator UI and the
  Bible/song pane text.
- **Interface font** with a **System default** checkbox.
- **Bible/song text font** with a **Same as interface font** checkbox.
- **Bible/song text size** (Default, or a base size at 100 %; the interface percentage is applied on
  top).
- **Reset** button.
- **View menu actions** with shortcuts: Increase Font Size (**Ctrl+=** / **Ctrl+Plus**), Decrease Font
  Size (**Ctrl+-**), Reset Font Size (**Ctrl+0**). They take effect immediately, with no restart.
- Saved fonts are re-applied at the end of start-up, after all widgets are in place.

## Main window
- **Window position and size are remembered**, including the maximized state.
- If the saved monitor is no longer connected, the window is moved onto the primary screen. It
  leaves room for the title bar, so it can't end up hidden off-screen.
- **Dark theme:** on Windows the custom `DarkTheme.ini` is used. On macOS the app follows the
  system light/dark appearance, and the settings checkbox explains this in its tooltip.

## Media tab
- Ported to the Qt 6 multimedia API (audio output, playback state, video-track detection).
- **Missing files:** media that can't be found are marked in the list ("File not found... select it
  to locate the file"). You can **locate** a file with a dialog, and the other missing files in the
  same folder are **relinked automatically**. Paths from another OS (for example `C:\Music\a.mp3`
  opened on macOS) are kept as stored, and both path separators are handled.
- Better status text: a delayed "Loading..." (no flicker on short buffering), "Media Stalled", and a
  clear error message.
- Seeking briefly mutes the audio to hide stutter. The audio output is detached when the volume is
  zero, to save resources and avoid sync problems.
- Better duration detection for formats like MKV that report it in metadata only.

## Translations
- Updated translations for Czech, German, Armenian, Russian and Ukrainian, including the new Bible
  tab strings.

## Other fixes
- Fixed compiler warnings for ignored results (translator loading, XML file opening).
- Fixed the settings reader: values saved as hex are now read back correctly.
- Settings, settings dialog and manage-data dialog changes needed for the new options above.

## Not included
- Build outputs, NDI SDK files, Qt DLLs and release archives are not in the repository. A Windows build
  is attached to the GitHub Releases page.
