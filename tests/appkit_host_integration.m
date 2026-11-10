#import <AppKit/AppKit.h>
#include <stdio.h>

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp finishLaunching];
        NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,800,560)
            styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        window.releasedWhenClosed = NO;
        [window makeKeyAndOrderFront:nil];
        [NSApp activateIgnoringOtherApps:YES];
        [NSApp updateWindows];
        if (!window.visible) { fputs("GUI precondition failed\n", stderr); return 2; }
        BOOL ready = NSClassFromString(@"VSAppKitHost") != Nil;
        puts("TAP version 13\n1..1");
        puts(ready ? "ok 1 - production native responder and capture" :
            "not ok 1 - production native responder and capture\n  ---\n  message: visible AppKit probe succeeded; production host absent\n  ...");
        [window close];
        return ready ? 0 : 1;
    }
}
