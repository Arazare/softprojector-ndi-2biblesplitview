# Cross-platform work plan (do before the macOS compatibility pass)

Each task is self-contained: paste its "Prompt" into a new chat.
Suggested order: 1 → 2 → 3 → 4 (3 and 4 touch the same settings code, so do them one after another).

## 1. Bible search doesn't work
Code: `src/sources/biblewidget.cpp` (`on_search_button_clicked`, ~line 361), `src/sources/bible.cpp` (`searchBible` overloads, ~line 297+), `src/headers/bible.hpp`.
Prompt:
> Bible search in SoftProjector doesn't work (search button in the Bible pane returns nothing / wrong results). Reproduce it, find the root cause (check the QRegularExpression setup in BibleWidget::on_search_button_clicked – case-insensitivity, the `clean()` helper, the `\\W*` / `\\b` patterns, Unicode handling for non-Latin Bibles like RST – and the three Bible::searchBible overloads, plus whether operatorBible is populated), fix it, and verify all 4 search types and 3 ranges (entire Bible / current book / current chapter) with the bundled KJV and RST modules. Keep the fix platform-neutral. Don't touch unrelated code.

## 2. Remember window position/size and pane layout
Findings: `SoftProjector::saveSettings()` / `applySetting()` (`src/sources/softprojector.cpp` ~538 and ~595) persist splitter states and only the *maximized* flag. Window geometry (x, y, width, height) is never saved. Settings are stored via `src/sources/settings.cpp` (`spMain`, ~line 855 and ~1022) and `src/headers/settings.hpp` (`SpSettings`).
Prompt:
> SoftProjector doesn't remember the main window's screen position and size, and the pane (splitter) layout isn't reliably restored on relaunch. Add saving/restoring of the main window geometry (use QWidget::saveGeometry/restoreGeometry stored as hex like the splitters in SpSettings, in settings.cpp read/write + DB column handling), make sure it's restored before show(), guard against the saved position being on a monitor that is no longer connected, and verify the splitter states (main, bible shown/hidden, song) actually restore – check that restoreState is called after the widgets have their final size and that saveSettings runs on every close path. Keep it Qt-only, no OS-specific code, so it behaves the same on Windows and macOS.

## 3. App-wide UI font size (increase/decrease)
Prompt:
> Add a setting to scale the font size of the whole SoftProjector UI (menus, lists, buttons, dialogs), with Increase / Decrease / Reset controls (menu actions + shortcuts like Ctrl+= / Ctrl+- / Ctrl+0, and a control in the General settings tab). Persist it through the existing Settings system (src/sources/settings.cpp, generalsettingwidget.cpp), apply it live via QApplication::setFont (or equivalent) without restart, clamp to a sane range, and make sure layouts still look right at the extremes. This must NOT change the fonts of the projected output on the display screen, only the operator UI.

## 4. Separate font choices: UI vs Bible/Song text in the operator panes
Depends on task 3 (shares the settings plumbing).
Prompt:
> Add font options so the application UI font and the Bible/song text shown in the operator panes (verse list, search results, song lyrics preview, etc. in biblewidget / songwidget) can be set independently: a font family + size picker for UI, and another for Bible/Song text, in the General settings tab. Persist via the Settings class, apply live, and integrate with the UI font-size scaling from task 3 (decide and document whether pane text scales with the global size or has its own). Don't change projected-output fonts (those come from Themes/displaysetting). Use only Qt's QFontDatabase so fonts behave the same on Windows and macOS.

## 5. (empty bullet in your list)
You left a blank bullet after the layout item – add that issue here when you remember it.
