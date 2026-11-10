#import "appkit_host.h"
#include <stdio.h>

static NSString *failure=@"none";
static unsigned completedCheckpoints;
static BOOL check(BOOL condition, NSString *detail) { if (!condition) failure=detail; return condition; }
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void pump(NSTimeInterval interval) {
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:interval];
    do {
        NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:end inMode:NSDefaultRunLoopMode dequeue:YES];
        if (event) [NSApp sendEvent:event];
        [NSApp updateWindows];
    } while (end.timeIntervalSinceNow>0);
}
static BOOL through(VSAppKitHost *host,uint64_t target) {
    host.stopAtTick=target;
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:2];
    while (host.tick<target && !host.faulted && end.timeIntervalSinceNow>0) pump(.001);
    return check(host.tick==target && !host.faulted,@"guest_time_or_fault");
}
static void post(VSAppKitHost *host,unsigned short code,BOOL down,BOOL repeat) {
    NSEvent *event=[NSEvent keyEventWithType:down?NSEventTypeKeyDown:NSEventTypeKeyUp
        location:NSZeroPoint modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime
        windowNumber:host.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@""
        isARepeat:repeat keyCode:code];
    [NSApp postEvent:event atStart:NO]; pump(.001);
}
static BOOL observe(VSAppKitHost *host,unsigned cell,unsigned mask,unsigned count,unsigned won,BOOL capture,NSString *png) {
    uint8_t state[32],raw[143360]; vs_video_frame_info info;
    if (!check(vs_instance_read_memory(host.instance,0x06020000,state,sizeof state)==VS_OK,@"memory")) return NO;
    if (!check(word(state)==0x56534739 && word(state+4)==1 && word(state+8)==cell &&
        word(state+12)==mask && word(state+16)==count && word(state+20)==won,@"semantic")) return NO;
    if (!check([host copyRawFrame:raw capacity:sizeof raw info:&info],@"raw_frame")) return NO;
    const unsigned xs[]={32,96,160,224};
    unsigned coordinates[16][2],colors[16],n=0;
    for (unsigned c=0;c<4;c++) {
        coordinates[n][0]=xs[c]+1; coordinates[n][1]=140; colors[n++]=0x7c00;
        coordinates[n][0]=xs[c]+18; coordinates[n][1]=164; colors[n++]=c==cell?0x7fff:0;
        coordinates[n][0]=xs[c]+22; coordinates[n][1]=114; colors[n++]=c!=1&&!(mask&(1U<<c))?0x03ff:0;
    }
    for (unsigned k=0;k<3;k++) { coordinates[n][0]=138+16*k; coordinates[n][1]=34; colors[n++]=k<count?0x03e0:0x0421; }
    coordinates[n][0]=100; coordinates[n][1]=68; colors[n++]=won?0x03e0:0;
    for (unsigned i=0;i<n;i++) {
        unsigned o=2*(coordinates[i][1]*320+coordinates[i][0]);
        if (!check(((unsigned)raw[o]<<8|raw[o+1])==colors[i],@"raw_pixel")) return NO;
    }
    if (!capture) return YES;
    if (!check([host refreshFrame] && host.window.visible && host.window.firstResponder==host.gameView,@"production_view")) return NO;
    NSView *view=host.gameView; [view layoutSubtreeIfNeeded]; [view displayIfNeeded];
    NSBitmapImageRep *bitmap=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
    if (!check(bitmap && bitmap.bitmapData && bitmap.pixelsWide>0 && bitmap.pixelsHigh>0 &&
        bitmap.bytesPerRow>0 && bitmap.bitsPerSample==8 && bitmap.samplesPerPixel>=3,@"capture_missing")) return NO;
    [view cacheDisplayInRect:view.bounds toBitmapImageRep:bitmap];
    bitmap=[bitmap bitmapImageRepByConvertingToColorSpace:NSColorSpace.sRGBColorSpace renderingIntent:NSColorRenderingIntentDefault];
    if (!check(bitmap!=nil,@"capture_color_space")) return NO;
    NSRect raster=host.rasterRect;
    for (unsigned i=0;i<n;i++) {
        NSInteger x=(NSInteger)floor((raster.origin.x+(coordinates[i][0]+.5)*raster.size.width/320)*bitmap.pixelsWide/view.bounds.size.width);
        NSInteger y=(NSInteger)floor((raster.origin.y+(coordinates[i][1]+.5)*raster.size.height/224)*bitmap.pixelsHigh/view.bounds.size.height);
        if (!check(x>=0&&y>=0&&x<bitmap.pixelsWide&&y<bitmap.pixelsHigh,@"capture_geometry")) return NO;
        NSUInteger components[8]={0}; [bitmap getPixel:components atX:x y:y];
        unsigned expected[]={ (colors[i]&31)*255/31,((colors[i]>>5)&31)*255/31,((colors[i]>>10)&31)*255/31 };
        if (!check(bitmap.colorSpace.colorSpaceModel==NSColorSpaceModelRGB &&
            labs((long)components[0]-expected[0])<=2 && labs((long)components[1]-expected[1])<=2 &&
            labs((long)components[2]-expected[2])<=2,@"capture_pixel")) {
            fprintf(stderr,"capture %u at %ld,%ld: %lu,%lu,%lu expected %u,%u,%u; %s\n",i,(long)x,(long)y,
                components[0],components[1],components[2],expected[0],expected[1],expected[2],bitmap.colorSpace.description.UTF8String);
            [[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"build/native/capture-debug.png" atomically:YES];
            return NO;
        }
    }
    if (png) {
        NSData *data=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if (!check([data writeToFile:png atomically:YES],@"capture_write")) return NO;
    }
    return YES;
}
int main(int argc,char **argv) {
    @autoreleasepool {
        VSAppKitHost *host=nil; BOOL ok=NO; NSUInteger callbacks=0; NSString *error=nil; NSData *image=nil;
        if (argc!=3 || strcmp(argv[1],"--fixture")) { failure=@"arguments"; goto done; }
        image=VSReadImage([NSString stringWithUTF8String:argv[2]],&error);
        if (!image) { failure=@"image_admission"; goto done; }
        [NSApplication sharedApplication]; [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular]; [NSApp finishLaunching];
        host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/60,1,NO}];
        host.stopAtTick=393216;
        if (!check([host open],@"native_launch") || !through(host,393216) || !observe(host,1,0,0,0,YES,nil)) goto done;
        post(host,123,YES,NO);
        if (!through(host,425984) || !observe(host,0,0,0,0,YES,nil)) goto done;
        post(host,123,NO,NO);
        callbacks=host.timerCallbacks;
        [host.window performClose:nil]; pump(.001);
        if (!check(host.closed&&!host.instance&&!host.timerActive&&host.heldButtons==0&&callbacks>0,@"close_lifetime")) goto done;
        if (!check(completedCheckpoints==49,@"full_native_schedule")) goto done;
        ok=YES;
done:
        [host close];
        NSDictionary *record=@{@"schema_version":@1,@"component":@"appkit-host",@"status":ok?@"pass":@"fail",
            @"detail":failure,@"timer_callbacks":@(callbacks),@"actual_window_responder_capture":@(ok)};
        NSData *json=[NSJSONSerialization dataWithJSONObject:record options:0 error:NULL];
        if (getenv("VS_APPKIT_TAP")) {
            printf("TAP version 13\n1..1\n%s 1 - complete native play and lifecycle\n",ok?"ok":"not ok");
            if (!ok) printf("  ---\n  message: %s\n  ...\n",failure.UTF8String);
        } else puts([[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding].UTF8String);
        return ok?0:1;
    }
}
