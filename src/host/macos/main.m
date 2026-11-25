#import "appkit_host.h"
#include <stdio.h>

@interface VSApplicationDelegate : NSObject <NSApplicationDelegate>
@end
@implementation VSApplicationDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)application { (void)application; return YES; }
@end

int main(int argc, char **argv) {
    @autoreleasepool {
        NSString *path=nil; double closeAfter=0; BOOL background=NO, live=NO;
        vs_profile_id profile=VS_PROFILE_DIRECT_LOAD;
        for (int i=1;i<argc;i++) {
            if (!strcmp(argv[i],"--image") && i+1<argc) path=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--automation-background")) background=YES;
            else if (!strcmp(argv[i],"--profile") && i+1<argc) {
                const char *name=argv[++i];
                if (!strcmp(name,"graphics")) profile=VS_PROFILE_DIRECT_LOAD_GRAPHICS;
                else if (!strcmp(name,"legacy")) profile=VS_PROFILE_DIRECT_LOAD;
                else if (!strcmp(name,"audio")) profile=VS_PROFILE_DIRECT_LOAD_AUDIO;
                else return 1;
            } else if (!strcmp(argv[i],"--close-after") && i+1<argc) {
                char *end=NULL; closeAfter=strtod(argv[++i],&end); background=YES;
                if (!end || *end || !isfinite(closeAfter) || closeAfter<=0 || closeAfter>10) return 1;
            } else if (!strcmp(argv[i],"--audio-live")) live=YES;
            else return 1;
        }
        /* Live output is owner-only (D-06): refused with any background flag
           (--close-after sets background inside the loop) or a non-audio profile,
           before the image is read and before NSApplication or any engine exists. */
        if (live && (profile!=VS_PROFILE_DIRECT_LOAD_AUDIO || background)) {
            fputs("virtuasaturn-appkit: audio_live_refused\n",stderr); return 1;
        }
        if (!path) { fputs("Usage: virtuasaturn-appkit --image FILE [--profile legacy|graphics|audio] [--automation-background] [--close-after SECONDS] [--audio-live]\n",stderr); return 1; }
        NSString *error=nil; NSData *image=VSReadImage(path,&error);
        if (!image) { fprintf(stderr,"VirtuaSaturn: %s\n",error.UTF8String); return 1; }
        if (background && !closeAfter) closeAfter=2;
        [NSApplication sharedApplication];
        NSApplicationActivationPolicy requested=background?NSApplicationActivationPolicyProhibited:NSApplicationActivationPolicyRegular;
        [NSApp setActivationPolicy:requested];
        if (NSApp.activationPolicy!=requested) return 1;
        VSApplicationDelegate *delegate=[VSApplicationDelegate new]; NSApp.delegate=delegate; [NSApp finishLaunching];
        VSAppKitHost *host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/60,1,NO} profile:profile background:background];
        host.audioLive=live;
        if (!(background?[host openBackground]:[host open])) { [host close]; fputs("VirtuaSaturn: Host launch failed.\n",stderr); return 1; }
        if (closeAfter) [NSTimer scheduledTimerWithTimeInterval:closeAfter repeats:NO block:^(NSTimer *timer) {
            (void)timer; [host close]; [NSApp stop:nil];
        }];
        if (background) {
            /* No window event is needed to wake NSApplication's event loop
               after the close timer: return directly from this bounded loop. */
            while (!host.closed) [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode
                beforeDate:[NSDate dateWithTimeIntervalSinceNow:.01]];
        } else [NSApp run];
        [host close];
        return host.closed && !host.timerActive && !host.instance ? 0 : 1;
    }
}
