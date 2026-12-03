#include "../headers/macwindowutils.hpp"

#ifdef Q_OS_MACOS

#import <AppKit/AppKit.h>
#include <QWidget>

void spSetMacWindowAboveMenuBar(QWidget *window, bool aboveMenuBar, bool stayOnTop)
{
    if (!window || !window->windowHandle())
        return;

    NSView *view = reinterpret_cast<NSView *>(window->winId());
    NSWindow *nsWindow = view ? [view window] : nil;
    if (!nsWindow)
        return;

    if (aboveMenuBar) {
        [nsWindow setLevel:NSMainMenuWindowLevel + 1];
        [nsWindow setHidesOnDeactivate:NO];
        [nsWindow setCollectionBehavior:NSWindowCollectionBehaviorCanJoinAllSpaces
                                        | NSWindowCollectionBehaviorFullScreenAuxiliary];
    } else {
        [nsWindow setLevel:stayOnTop ? NSFloatingWindowLevel : NSNormalWindowLevel];
        [nsWindow setCollectionBehavior:NSWindowCollectionBehaviorDefault];
    }
}

#endif
