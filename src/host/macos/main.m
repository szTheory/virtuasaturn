#import "appkit_host.h"
#include <stdio.h>

@interface VSApplicationDelegate : NSObject <NSApplicationDelegate>
@end
@implementation VSApplicationDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)application { (void)application; return YES; }
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc!=3 && argc!=5) { fputs("Usage: virtuasaturn-appkit --image FILE [--close-after SECONDS]\n",stderr); return 1; }
        if (strcmp(argv[1],"--image")) return 1;
        NSString *error=nil; NSData *image=VSReadImage([NSString stringWithUTF8String:argv[2]],&error);
        if (!image) { fprintf(stderr,"VirtuaSaturn: %s\n",error.UTF8String); return 1; }
        double closeAfter=0;
        if (argc==5) {
            char *end=NULL; closeAfter=strtod(argv[4],&end);
            if (strcmp(argv[3],"--close-after") || !end || *end || !isfinite(closeAfter) || closeAfter<=0 || closeAfter>10) return 1;
        }
        [NSApplication sharedApplication]; [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        VSApplicationDelegate *delegate=[VSApplicationDelegate new]; NSApp.delegate=delegate; [NSApp finishLaunching];
        VSAppKitHost *host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/60,1,NO}];
        if (![host open]) { [host close]; fputs("VirtuaSaturn: Native window launch failed.\n",stderr); return 1; }
        if (closeAfter) [NSTimer scheduledTimerWithTimeInterval:closeAfter repeats:NO block:^(NSTimer *timer) {
            (void)timer; [host.window performClose:nil];
        }];
        [NSApp run]; [host close];
        return host.closed && !host.timerActive && !host.instance ? 0 : 1;
    }
}
