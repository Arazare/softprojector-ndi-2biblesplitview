#ifndef MACWINDOWUTILS_HPP
#define MACWINDOWUTILS_HPP

#include <QtGlobal>

#ifdef Q_OS_MACOS
class QWidget;

// macOS only. Lifts a (frameless) projector output window above the menu bar and
// Dock so the whole screen is covered, or restores the normal level when
// `aboveMenuBar` is false. Call after the window has been shown.
void spSetMacWindowAboveMenuBar(QWidget *window, bool aboveMenuBar, bool stayOnTop);
#endif

#endif // MACWINDOWUTILS_HPP
