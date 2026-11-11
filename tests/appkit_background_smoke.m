#import "appkit_host.h"
#import <objc/runtime.h>
#include <stdio.h>
#include <unistd.h>

/* Observe only this process. Unsafe requests are counted AND refused, so a
   regression fails the observation without deliberately disturbing the desktop. */
static NSUInteger activationRequests, windowRequests, keyRequests, orderRequests, responderRequests;
static NSUInteger activeNotifications, keyNotifications, mainNotifications, policyRequests;
static NSTimeInterval started;
static NSMutableArray *safety, *observations;
static NSString *failure=@"none", *control=@"none", *captures;
static NSUInteger callbacks;
static BOOL lifecycle;
static NSInteger policyBefore=-1, policyAfter=-1;
static BOOL policyRequestReturned;
static NSDictionary *pixelFailure;
@interface VSBackgroundApplication : NSApplication
@end
@implementation VSBackgroundApplication
- (void)activateIgnoringOtherApps:(BOOL)flag { (void)flag; activationRequests++; }
- (void)activate { activationRequests++; }
- (BOOL)setActivationPolicy:(NSApplicationActivationPolicy)policy {
    if (policy!=NSApplicationActivationPolicyProhibited) { policyRequests++; return NO; }
    return [super setActivationPolicy:policy];
}
@end
@interface NSWindow (VSSafety)
- (instancetype)vs_initWithContentRect:(NSRect)rect styleMask:(NSWindowStyleMask)style backing:(NSBackingStoreType)backing defer:(BOOL)defer;
- (void)vs_orderWindow:(NSWindowOrderingMode)place relativeTo:(NSInteger)other;
- (void)vs_makeKeyWindow;
- (void)vs_makeKeyAndOrderFront:(id)sender;
- (BOOL)vs_makeFirstResponder:(NSResponder *)responder;
@end
@implementation NSWindow (VSSafety)
- (instancetype)vs_initWithContentRect:(NSRect)rect styleMask:(NSWindowStyleMask)style backing:(NSBackingStoreType)backing defer:(BOOL)defer {
    (void)rect; (void)style; (void)backing; (void)defer; windowRequests++; return nil;
}
- (void)vs_orderWindow:(NSWindowOrderingMode)place relativeTo:(NSInteger)other { (void)place; (void)other; orderRequests++; }
- (void)vs_makeKeyWindow { keyRequests++; }
- (void)vs_makeKeyAndOrderFront:(id)sender { (void)sender; keyRequests++; orderRequests++; }
- (BOOL)vs_makeFirstResponder:(NSResponder *)responder { (void)responder; responderRequests++; return NO; }
@end
/* A controlled fault at the production error seam checks retained rendering;
   malformed guest execution is checked separately through reload/real timer. */
@interface VSAppKitHost (FaultObservation)
- (void)fail:(NSString *)detail;
@end
static BOOL check(BOOL value,NSString *detail) { if (!value) failure=detail; return value; }
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void exchange(SEL original,SEL replacement) {
    method_exchangeImplementations(class_getInstanceMethod(NSWindow.class,original),class_getInstanceMethod(NSWindow.class,replacement));
}
static BOOL safe(VSAppKitHost *host,NSString *stage) {
    BOOL ok=NSApp.activationPolicy==NSApplicationActivationPolicyProhibited && !NSApp.active &&
        NSApp.windows.count==0 && !host.window && !host.gameView.window &&
        !(activationRequests|windowRequests|keyRequests|orderRequests|responderRequests|policyRequests|
          activeNotifications|keyNotifications|mainNotifications);
    /* Bounded evidence: transitions plus the first unsafe observation. */
    if (![stage isEqual:@"pump"] || !ok) {
        if (safety.count<32) [safety addObject:@{@"stage":stage,@"seconds":@(NSProcessInfo.processInfo.systemUptime-started),
            @"policy":@(NSApp.activationPolicy),@"active":@(NSApp.active),@"windows":@(NSApp.windows.count),
            @"has_responder":@(host.window.firstResponder!=nil),@"safe":@(ok)}];
    }
    return check(ok,@"background_safety");
}
static BOOL through(VSAppKitHost *host,uint64_t end) {
    host.stopAtTick=end;
    NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+2;
    while (host.tick<end && !host.faulted && NSProcessInfo.processInfo.systemUptime<deadline) {
        @autoreleasepool {
            [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.001]];
            if (!safe(host,@"pump")) return NO;
        }
    }
    return check(host.tick==end && !host.faulted && host.timerCallbacks>0,@"guest_time_or_fault");
}
static BOOL waiting(VSAppKitHost *host) {
    uint8_t raw[143360]; vs_video_frame_info info;
    [host.gameView layoutSubtreeIfNeeded];
    NSTextField *label=(NSTextField *)host.gameView.subviews.lastObject;
    return check(![host copyRawFrame:raw capacity:sizeof raw info:&info] && host.frameStatus==VS_NOT_READY &&
        [host refreshFrame] && !host.faulted && !label.hidden &&
        [label.stringValue hasPrefix:@"Waiting for guest frame"],@"waiting");
}
static BOOL observe(VSAppKitHost *host,unsigned cell,unsigned mask,unsigned count,unsigned won,uint64_t identity,NSString *name) {
    @autoreleasepool {
        uint8_t raw[143360],state[32]; vs_video_frame_info info;
        if (!check([host copyRawFrame:raw capacity:sizeof raw info:&info],@"raw_frame")) return NO;
        if ([control isEqual:@"malformed-frame"]) info.row_stride_bytes=1;
        if (!check(info.width==320 && info.height==224 && info.row_stride_bytes==640 && info.frame_id==identity,@"frame_geometry")) return NO;
        uint32_t address=host.profile==VS_PROFILE_DIRECT_LOAD_GRAPHICS?0x06020400:0x06020000;
        if (!check(vs_instance_read_memory(host.instance,address,state,sizeof state)==VS_OK,@"memory")) return NO;
        if (!check(word(state)==(host.profile==VS_PROFILE_DIRECT_LOAD_GRAPHICS?0x56534747U:0x56534739U) &&
            word(state+4)==1 && word(state+8)==cell+([control isEqual:@"wrong-semantic"]?1U:0U) &&
            word(state+12)==mask && word(state+16)==count && word(state+20)==won && word(state+28)>0,@"semantic")) return NO;
        unsigned coordinates[16][2],colors[16],n=0; const unsigned xs[]={32,96,160,224};
        for (unsigned c=0;c<4;c++) {
            coordinates[n][0]=xs[c]+1; coordinates[n][1]=140; colors[n++]=0x7c00;
            coordinates[n][0]=xs[c]+18; coordinates[n][1]=164; colors[n++]=c==cell?0x7fff:0;
            coordinates[n][0]=xs[c]+22; coordinates[n][1]=114; colors[n++]=c!=1&&!(mask&(1U<<c))?0x03ff:0;
        }
        for (unsigned k=0;k<3;k++) { coordinates[n][0]=138+16*k; coordinates[n][1]=34; colors[n++]=k<count?0x03e0:0x0421; }
        coordinates[n][0]=100; coordinates[n][1]=68; colors[n++]=won?0x03e0:0;
        for (unsigned i=0;i<n;i++) {
            unsigned offset=2*(coordinates[i][1]*320+coordinates[i][0]);
            if (!check(((unsigned)raw[offset]<<8|raw[offset+1])==colors[i],@"raw_pixel")) return NO;
        }
        if (!check([host refreshFrame],@"production_view")) return NO;
        if (!check(host.faulted || [host.statusText isEqual:@"Guest frame ready"],@"ready_status")) return NO;
        NSView *view=host.gameView; [view layoutSubtreeIfNeeded];
        NSRect rect=view.bounds,raster=host.rasterRect;
        if (!check(!view.window && NSContainsRect(rect,raster) && rect.size.width==800 && rect.size.height==560,@"capture_geometry")) return NO;
        /* AppKit creates a compatible finite bitmap; the production drawRect
           (including RGB conversion and layout) supplies every captured pixel. */
        NSBitmapImageRep *bitmap=[view bitmapImageRepForCachingDisplayInRect:rect];
        if ([control isEqual:@"missing-capture"]) bitmap=nil;
        if (!check(bitmap && bitmap.bitmapData && bitmap.pixelsWide>0 && bitmap.pixelsHigh>0 &&
            bitmap.pixelsWide<=1600 && bitmap.pixelsHigh<=1120 && bitmap.bitsPerSample==8 &&
            bitmap.samplesPerPixel>=3 && bitmap.bytesPerRow>0 && bitmap.bytesPerRow<=12800,@"capture_missing")) return NO;
        /* A detached view has no window color space. Set the destination's
           explicit space before AppKit draws into it, rather than interpreting
           an implicit device-space capture as sRGB afterwards. */
        bitmap=[bitmap bitmapImageRepByRetaggingWithColorSpace:NSColorSpace.sRGBColorSpace];
        if (!check(bitmap!=nil,@"capture_color_space")) return NO;
        [view cacheDisplayInRect:rect toBitmapImageRep:bitmap];
        bitmap=[bitmap bitmapImageRepByConvertingToColorSpace:NSColorSpace.sRGBColorSpace renderingIntent:NSColorRenderingIntentDefault];
        if (!check(bitmap && bitmap.colorSpace.colorSpaceModel==NSColorSpaceModelRGB,@"capture_color_space")) return NO;
        /* Every shell label must contribute visible ink in the full capture.
           A raster-only cache can otherwise satisfy all guest-pixel checks. */
        for (NSUInteger labelIndex=0;labelIndex<7;labelIndex++) {
            NSRect label=view.subviews[labelIndex].frame;
            unsigned low=255,high=0;
            for (NSInteger y=(NSInteger)floor(NSMinY(label)*bitmap.pixelsHigh/rect.size.height);
                 y<(NSInteger)ceil(NSMaxY(label)*bitmap.pixelsHigh/rect.size.height);y+=2)
                for (NSInteger x=(NSInteger)floor(NSMinX(label)*bitmap.pixelsWide/rect.size.width);
                     x<(NSInteger)ceil(NSMaxX(label)*bitmap.pixelsWide/rect.size.width);x+=2) {
                    NSUInteger rgb[8]={0};
                    if (!check(x>=0 && y>=0 && x<bitmap.pixelsWide && y<bitmap.pixelsHigh,@"shell_geometry")) return NO;
                    [bitmap getPixel:rgb atX:x y:y];
                    for (unsigned k=0;k<3;k++) { low=MIN(low,(unsigned)rgb[k]); high=MAX(high,(unsigned)rgb[k]); }
                }
            if (!check(high-low>=48,@"capture_shell")) return NO;
        }
        for (unsigned i=0;i<n;i++) {
            NSInteger x=(NSInteger)floor((raster.origin.x+(coordinates[i][0]+.5)*raster.size.width/320)*bitmap.pixelsWide/rect.size.width);
            NSInteger y=(NSInteger)floor((raster.origin.y+(coordinates[i][1]+.5)*raster.size.height/224)*bitmap.pixelsHigh/rect.size.height);
            if (!check(x>=0 && y>=0 && x<bitmap.pixelsWide && y<bitmap.pixelsHigh,@"capture_geometry")) return NO;
            NSUInteger rgb[8]={0}; [bitmap getPixel:rgb atX:x y:y];
            unsigned expected[]={(colors[i]&31)*255/31,((colors[i]>>5)&31)*255/31,((colors[i]>>10)&31)*255/31};
            if ([control isEqual:@"wrong-pixel"] && i==0) expected[0]=255;
            if (!check(labs((long)rgb[0]-expected[0])<=4 && labs((long)rgb[1]-expected[1])<=4 &&
                labs((long)rgb[2]-expected[2])<=4,@"capture_pixel")) {
                pixelFailure=@{@"sample":@(i),@"x":@(x),@"y":@(y),
                    @"actual":@[@(rgb[0]),@(rgb[1]),@(rgb[2])],
                    @"expected":@[@(expected[0]),@(expected[1]),@(expected[2])]};
                if (captures) [[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
                    writeToFile:[captures stringByAppendingPathComponent:@"diagnostic-failure.png"] atomically:YES];
                return NO;
            }
        }
        if (captures && name) {
            NSData *png=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
            if (!check(png.length>0 && png.length<=2*1024*1024 && [png writeToFile:[captures stringByAppendingPathComponent:[name stringByAppendingString:@".png"]] atomically:YES],@"capture_write")) return NO;
        }
        NSMutableArray *words=[NSMutableArray array];
        for (unsigned i=0;i<8;i++) [words addObject:@(word(state+4*i))];
        [observations addObject:@{@"profile":@(host.profile),@"tick":@(host.tick),@"frame_id":@(info.frame_id),
            @"words":words,@"cell":@(cell),@"mask":@(mask),@"count":@(count),@"won":@(won),
            @"raw_and_semantic_pass":@YES,@"capture_pass":@YES,@"shell_pass":@YES,@"literal_samples":@(n),
            @"capture_width":@(bitmap.pixelsWide),@"capture_height":@(bitmap.pixelsHigh)}];
        return safe(host,@"capture");
    }
}
static BOOL cleanup(VSAppKitHost *host) {
    callbacks+=host.timerCallbacks; [host close];
    return check(host.closed && !host.instance && !host.timerActive && !host.heldButtons,@"close_lifetime") && safe(host,@"close");
}
static VSAppKitHost *openHost(NSData *image,vs_profile_id profile) {
    VSAppKitHost *host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/120,1,NO} profile:profile background:YES];
    host.stopAtTick=0;
    if (!check(host && [host openBackground],@"native_launch") || !safe(host,@"open")) { [host close]; return nil; }
    return host;
}
static BOOL play(NSData *image,NSData *legacy) {
    VSAppKitHost *host=openHost(image,VS_PROFILE_DIRECT_LOAD_GRAPHICS);
    BOOL ok=NO; if (!host) return NO;
    if (!waiting(host) || !through(host,2097152) || !observe(host,1,0,0,0,1,@"initial")) goto done;
    { const unsigned buttons[]={36,0,40,0,40,0,40,0,16};
      const unsigned cells[]={0,0,1,1,2,2,3,3,1}, masks[]={1,1,1,1,5,5,13,13,0}, counts[]={1,1,1,1,2,2,3,3,0};
      const uint64_t ids[]={2,2,3,3,4,4,5,5,6};
      for (unsigned i=0;i<9;i++) {
        vs_input_event event={host.tick,buttons[i]};
        if (!check(vs_instance_schedule_input(host.instance,&event,1)==VS_OK,@"input_admission") ||
            !through(host,host.tick+524288) || !observe(host,cells[i],masks[i],counts[i],i==6||i==7,ids[i],i==6?@"win":i==8?@"replay":nil)) goto done;
      }
    }
    [host fail:@"Controlled host fault"];
    if (!check(host.faulted && !host.timerActive && !host.heldButtons && [host.statusText containsString:@"Close and relaunch"],@"fault_lifetime") ||
        !observe(host,1,0,0,0,6,@"fault")) goto done;
    if (!check([host reloadImage:image] && host.tick==0 && !host.heldButtons && host.timerActive,@"reset") || !waiting(host)) goto done;
    { NSMutableData *bad=[image mutableCopy]; ((uint8_t *)bad.mutableBytes)[0]=255; ((uint8_t *)bad.mutableBytes)[1]=255;
      if (!check([host reloadImage:bad],@"fault_reload")) goto done;
      host.stopAtTick=4096;
      NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+2;
      while (!host.faulted && NSProcessInfo.processInfo.systemUptime<deadline) {
          [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.001]];
          if (!safe(host,@"pump")) goto done;
      }
      if (!check(host.faulted && !host.timerActive && !host.heldButtons,@"guest_fault")) goto done;
    }
    ok=YES;
done:
    ok=cleanup(host)&&ok;
    if (ok && legacy) {
        host=openHost(legacy,VS_PROFILE_DIRECT_LOAD); if (!host) return NO;
        ok=waiting(host) && through(host,393216) && observe(host,1,0,0,0,384,@"legacy-initial");
        ok=cleanup(host)&&ok;
    }
    lifecycle=ok; return ok;
}
static BOOL negatives(NSData *image,NSMutableArray *results) {
    VSAppKitHost *host=openHost(image,VS_PROFILE_DIRECT_LOAD_GRAPHICS); if (!host) return NO;
    BOOL ok=NO;
    control=@"missing-frame";
    uint8_t raw[143360]; vs_video_frame_info info;
    BOOL result=check([host copyRawFrame:raw capacity:sizeof raw info:&info],@"raw_frame");
    [results addObject:@{@"control":control,@"observed_success":@(result),@"detail":failure}];
    if (result || ![failure isEqual:@"raw_frame"]) goto done;
    control=@"none"; failure=@"none";
    if (!through(host,2097152)) goto done;
    { NSArray *names=@[@"wrong-semantic",@"wrong-pixel",@"malformed-frame",@"missing-capture"];
      NSArray *details=@[@"semantic",@"capture_pixel",@"frame_geometry",@"capture_missing"];
      for (NSUInteger i=0;i<names.count;i++) {
        control=names[i]; failure=@"none"; result=observe(host,1,0,0,0,1,nil);
        [results addObject:@{@"control":control,@"observed_success":@(result),@"detail":failure}];
        if (result || ![failure isEqual:details[i]]) goto done;
      }
    }
    control=@"no-input"; failure=@"none";
    if (!through(host,host.tick+524288)) goto done;
    result=observe(host,0,1,1,0,1,nil);
    [results addObject:@{@"control":control,@"observed_success":@(result),@"detail":failure}];
    if (result || ![failure isEqual:@"semantic"]) goto done;
    failure=@"none"; ok=YES;
done:
    return cleanup(host)&&ok;
}
int main(int argc,char **argv) {
    @autoreleasepool {
        alarm(12);
        BOOL ok=NO,background=NO,graphics=NO; NSString *fixture=nil,*legacyPath=nil,*error=nil;
        NSData *image=nil,*legacy=nil; NSMutableArray *results=[NSMutableArray array];
        observations=[NSMutableArray array]; safety=[NSMutableArray array];
        started=NSProcessInfo.processInfo.systemUptime;
        for (int i=1;i<argc;i++) {
            if (!strcmp(argv[i],"--automation-background")) background=YES;
            else if (!strcmp(argv[i],"--fixture") && i+1<argc) fixture=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--legacy-fixture") && i+1<argc) legacyPath=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--profile") && i+1<argc) graphics=!strcmp(argv[++i],"graphics");
            else if (!strcmp(argv[i],"--captures") && i+1<argc) captures=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--control") && i+1<argc) control=[NSString stringWithUTF8String:argv[++i]];
            else { failure=@"arguments"; goto done; }
        }
        /* This binary is automation-only, including default/control invocations. */
        (void)background;
        exchange(@selector(initWithContentRect:styleMask:backing:defer:),@selector(vs_initWithContentRect:styleMask:backing:defer:));
        exchange(@selector(orderWindow:relativeTo:),@selector(vs_orderWindow:relativeTo:));
        exchange(@selector(makeKeyWindow),@selector(vs_makeKeyWindow));
        exchange(@selector(makeKeyAndOrderFront:),@selector(vs_makeKeyAndOrderFront:));
        exchange(@selector(makeFirstResponder:),@selector(vs_makeFirstResponder:));
        { NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
          [center addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; activeNotifications++; }];
          [center addObserverForName:NSWindowDidBecomeKeyNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; keyNotifications++; }];
          [center addObserverForName:NSWindowDidBecomeMainNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; mainNotifications++; }];
        }
        [VSBackgroundApplication sharedApplication];
        policyBefore=NSApp.activationPolicy;
        policyRequestReturned=[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
        policyAfter=NSApp.activationPolicy;
        if (!check(policyAfter==NSApplicationActivationPolicyProhibited,@"background_policy")) goto done;
        if (!safe(nil,@"before_launch")) goto done;
        [NSApp finishLaunching];
        if (!safe(nil,@"after_launch")) goto done;
        if (!fixture || !graphics) { failure=@"arguments"; goto done; }
        image=VSReadImage(fixture,&error);
        if (!image) { failure=@"image_admission"; goto done; }
        if (legacyPath) { legacy=VSReadImage(legacyPath,&error); if (!legacy) { failure=@"image_admission"; goto done; } }
        if ([control isEqual:@"native-failures"]) ok=negatives(image,results);
        else if ([control isEqual:@"none"]) ok=play(image,legacy);
        else {
            VSAppKitHost *host=openHost(image,VS_PROFILE_DIRECT_LOAD_GRAPHICS);
            if (host) {
                if ([control isEqual:@"missing-frame"]) { uint8_t raw[143360]; vs_video_frame_info info; ok=check([host copyRawFrame:raw capacity:sizeof raw info:&info],@"raw_frame"); }
                else ok=through(host,2097152) && observe(host,[control isEqual:@"no-input"]?0:1,0,0,0,1,nil);
                ok=cleanup(host)&&ok;
            }
        }
done:;
        NSDictionary *record=@{@"schema_version":@3,@"component":@"appkit-background",@"status":ok?@"pass":@"fail",@"detail":failure,
            @"profile":@4,@"timer_callbacks":@(callbacks),@"lifecycle_pass":@(lifecycle),@"negative_controls":results,
            @"policy_before":@(policyBefore),@"policy_request_returned":@(policyRequestReturned),@"policy_after":@(policyAfter),
            @"pixel_failure":pixelFailure?pixelFailure:@{},
            @"observations":observations,@"safety":safety,@"elapsed_seconds":@(NSProcessInfo.processInfo.systemUptime-started),
            @"activation_requests":@(activationRequests),@"window_requests":@(windowRequests),@"key_requests":@(keyRequests),
            @"order_requests":@(orderRequests),@"responder_requests":@(responderRequests),@"policy_requests":@(policyRequests),
            @"active_notifications":@(activeNotifications),@"key_notifications":@(keyNotifications),@"main_notifications":@(mainNotifications)};
        NSData *json=[NSJSONSerialization dataWithJSONObject:record options:0 error:NULL];
        puts([[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding].UTF8String);
        return ok?0:1;
    }
}
