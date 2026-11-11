#import "appkit_host.h"
#include <stdio.h>
#include <unistd.h>

static NSString *failure=@"none";
static unsigned completedCheckpoints;
static NSMutableArray *observations;
static NSMutableArray *focusStates;
static NSMutableArray *inputStates,*requestedEvents;
static NSMutableIndexSet *deliveredRequests;
static __weak VSAppKitHost *inputHost;
static NSUInteger inputPolicy,inputCheckpoint;
static BOOL fixedInputBoundary;
static NSMutableArray<NSData *> *baselineStates,*baselineFrames;
static NSArray *baselineEvents;
static NSString *captureDirectory;
static NSUInteger callbackTotal;
static NSString *control=@"none";
static BOOL recordCheckpoint=YES;
static BOOL check(BOOL condition, NSString *detail);
static BOOL layoutOK(VSAppKitHost *host) {
    [host.gameView layoutSubtreeIfNeeded];
    NSArray *copy=@[@"VirtuaSaturn",@"Collect all three tokens: move to each token, then press Space (A).",
        @"Controls",@"Left / Right: move · Space (A): collect · Return (Start): restart.",
        @"Start or restart: press Return (Start).",@"Silent, direct-loaded guest; firmware and CD boot are outside this route."];
    if (!check(host.gameView.subviews.count==8,@"native_labels")) return NO;
    for (NSUInteger i=0;i<7;i++) {
        NSTextField *label=(NSTextField *)host.gameView.subviews[i];
        NSSize needed=[label.cell cellSizeForBounds:NSMakeRect(0,0,label.frame.size.width,1000)];
        if (!check((i>=copy.count||[label.stringValue isEqual:copy[i]]) &&
            NSContainsRect(host.gameView.bounds,label.frame) && label.frame.size.height+.1>=needed.height,
            @"exterior_copy_layout")) return NO;
        NSParagraphStyle *style=[label.attributedStringValue attribute:NSParagraphStyleAttributeName atIndex:0 effectiveRange:NULL];
        CGFloat size=i==0?24:i==1?16:i==2?20:12;
        CGFloat height=size*(i==0||i==2?1.2:i==1?1.35:1.3);
        if (!check(fabs(style.minimumLineHeight-height)<.01 && fabs(style.maximumLineHeight-height)<.01,
            @"explicit_line_height")) return NO;
    }
    NSRect r=host.rasterRect;
    for (NSView *label in [host.gameView.subviews subarrayWithRange:NSMakeRange(0,7)])
        if (!check(!NSIntersectsRect(r,label.frame),@"exterior_raster_separation")) return NO;
    return check(r.size.height>0 && fabs(r.size.width/r.size.height-10.0/7)<.001 &&
        NSContainsRect(host.gameView.bounds,r),@"letterbox_geometry");
}
static BOOL waitingOK(VSAppKitHost *host,BOOL visible) {
    [host.gameView layoutSubtreeIfNeeded];
    NSTextField *label=(NSTextField *)host.gameView.subviews.lastObject;
    NSSize needed=[label.cell cellSizeForBounds:NSMakeRect(0,0,label.frame.size.width,1000)];
    NSTextField *objective=(NSTextField *)host.gameView.subviews[1];
    NSTextField *controls=(NSTextField *)host.gameView.subviews[2];
    return check(label.hidden!=visible && [label.stringValue isEqual:@"Waiting for guest frame\nThe first guest frame will appear here when startup completes."] &&
        (!visible || (NSContainsRect(host.gameView.bounds,label.frame) && label.frame.size.height+.1>=needed.height &&
        NSMinY(label.frame)>=NSMaxY(objective.frame)+8 && NSMaxY(label.frame)+8<=NSMinY(controls.frame))),
        @"waiting_fault_copy_layout");
}
static BOOL check(BOOL condition, NSString *detail) { if (!condition) failure=detail; return condition; }
static uint32_t word(const uint8_t *p) { return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]; }
static void recordInput(NSString *stage,NSUInteger request) {
    VSAppKitHost *host=inputHost;
    if (!host || !host.instance) return;
    uint8_t state[32]={0};
    vs_status status=vs_instance_read_memory(host.instance,0x06020000,state,sizeof state);
    NSMutableDictionary *item=[@{@"stage":stage,@"policy":@(inputPolicy),@"checkpoint":@(inputCheckpoint),
        @"request":@(request),@"tick":@(host.tick),@"boundary":@(host.stopAtTick),
        @"held_buttons":@(host.heldButtons),@"memory_status":@(status),
        @"guest_buttons":@(word(state+24)),@"sample_counter":@(word(state+28)),
        @"first_responder":@(host.window.firstResponder==host.gameView),
        @"admitted_count":@(host.admittedEvents.count),
        @"last_admitted":host.admittedEvents.lastObject?host.admittedEvents.lastObject:@{}} mutableCopy];
    if (request<requestedEvents.count) {
        NSEvent *event=requestedEvents[request];
        item[@"key_code"]=@(event.keyCode); item[@"down"]=@(event.type==NSEventTypeKeyDown);
        item[@"repeat"]=@(event.ARepeat);
        item[@"timestamp"]=@(event.timestamp); item[@"window"]=@(event.windowNumber);
    }
    [inputStates addObject:item];
    /* Retain the failure seam within the existing 64 KiB process-output cap. */
    if (inputStates.count>12) [inputStates removeObjectAtIndex:0];
}
/* Observe all AppKit dispatch, including dispatch performed by its run loop.
   Native events may be copied; object identity is not a delivery receipt. */
@interface VSIntegrationApplication : NSApplication
@end
@implementation VSIntegrationApplication
- (void)sendEvent:(NSEvent *)event {
    NSUInteger request=NSNotFound;
    if ((event.type==NSEventTypeKeyDown || event.type==NSEventTypeKeyUp) && requestedEvents.count) {
        NSUInteger pending=requestedEvents.count-1;
        NSEvent *expected=requestedEvents[pending];
        if (![deliveredRequests containsIndex:pending] && event.type==expected.type &&
            event.keyCode==expected.keyCode && event.windowNumber==expected.windowNumber &&
            event.ARepeat==expected.ARepeat && fabs(event.timestamp-expected.timestamp)<.000001)
            request=pending;
    }
    NSDictionary *receipt=nil;
    if (request!=NSNotFound) {
        receipt=@{@"key_code":@(event.keyCode),@"down":@(event.type==NSEventTypeKeyDown),
            @"repeat":@(event.ARepeat),@"timestamp":@(event.timestamp),@"window":@(event.windowNumber)};
        recordInput(@"delivery_before",request);
        [inputStates.lastObject setObject:receipt forKey:@"received_event"];
    }
    [super sendEvent:event];
    if (request!=NSNotFound) {
        [deliveredRequests addIndex:request];
        recordInput(@"delivery_after",request);
        [inputStates.lastObject setObject:receipt forKey:@"received_event"];
    }
}
@end
static void pump(NSTimeInterval interval) {
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:interval];
    do {
        /* Poll AppKit without letting a repeating timer keep one nextEvent call
           inside its run loop indefinitely when no native event arrives. */
        NSTimer *wake=[NSTimer scheduledTimerWithTimeInterval:.0001 repeats:NO block:^(NSTimer *timer) {
            (void)timer; CFRunLoopStop(CFRunLoopGetCurrent());
        }];
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,.001,true);
        [wake invalidate];
        NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES];
        if (event) [NSApp sendEvent:event];
        [NSApp updateWindows];
    } while (end.timeIntervalSinceNow>0);
}
static BOOL through(VSAppKitHost *host,uint64_t target) {
    recordInput(@"boundary_before",NSNotFound);
    host.stopAtTick=target;
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:2];
    while (host.tick<target && !host.faulted && end.timeIntervalSinceNow>0) pump(.001);
    recordInput(@"boundary_after",NSNotFound);
    return check(host.tick==target && !host.faulted,@"guest_time_or_fault");
}
static BOOL post(VSAppKitHost *host,unsigned short code,BOOL down,BOOL repeat) {
    if ([control isEqual:@"no-input"]) return YES;
    uint64_t boundary=host.tick;
    uint32_t bit=code==123?4:code==124?8:code==49?32:code==36?16:0;
    uint32_t expected=down?(repeat?host.heldButtons:host.heldButtons|bit):host.heldButtons&~bit;
    NSEvent *event=[NSEvent keyEventWithType:down?NSEventTypeKeyDown:NSEventTypeKeyUp
        location:NSZeroPoint modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime
        windowNumber:host.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@""
        isARepeat:repeat keyCode:code];
    [requestedEvents addObject:event];
    NSUInteger request=requestedEvents.count-1;
    recordInput(@"requested",request);
    /* A wall-clock delay does not establish delivery. Keep the current guest
       ceiling until the requested native event has traversed NSApplication and
       the production first responder. The process deadlines remain unchanged. */
    [NSApp postEvent:event atStart:NO];
    NSTimeInterval deadline=NSDate.timeIntervalSinceReferenceDate+.25;
    while (![deliveredRequests containsIndex:request] && NSDate.timeIntervalSinceReferenceDate<deadline) pump(.0001);
    recordInput(@"post_return",request);
    return check([deliveredRequests containsIndex:request] &&
        host.window.firstResponder==host.gameView && host.heldButtons==(host.faulted?0:expected) &&
        (!fixedInputBoundary || host.tick==boundary),@"input_responder_delivery");
}
static BOOL observeOnce(VSAppKitHost *host,unsigned cell,unsigned mask,unsigned count,unsigned won,BOOL capture,NSString *png) {
    uint8_t state[32],raw[143360]; vs_video_frame_info info;
    if (!check(vs_instance_read_memory(host.instance,0x06020000,state,sizeof state)==VS_OK,@"memory")) return NO;
    recordInput(@"checkpoint",NSNotFound);
    if ([control isEqual:@"wrong-semantic"]) cell++;
    if (!check(word(state)==0x56534739 && word(state+4)==1 && word(state+8)==cell &&
        word(state+12)==mask && word(state+16)==count && word(state+20)==won,@"semantic")) return NO;
    if (!check([host copyRawFrame:raw capacity:sizeof raw info:&info],@"raw_frame")) return NO;
    if ([control isEqual:@"malformed-frame"]) info.row_stride_bytes=1;
    if (!check(info.width==320 && info.height==224 && info.row_stride_bytes==640 && info.frame_id==host.tick/1024,@"frame_geometry")) return NO;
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
    NSData *stateData=[NSData dataWithBytes:state length:sizeof state],*frameData=[NSData dataWithBytes:raw length:sizeof raw];
    NSUInteger index=observations.count%50;
    if (recordCheckpoint) {
    if (!check(word(state+24)==host.heldButtons && word(state+28)>0,@"sampled_buttons_counter")) return NO;
    if (index>0) {
        const uint8_t *previous=baselineStates[index-1].bytes;
        BOOL restarted=(host.heldButtons&16) && !(word(previous+24)&16);
        if (!check(restarted?word(state+28)<word(previous+28):word(state+28)>word(previous+28),@"restart_edge_counter")) return NO;
    }
    if (observations.count<50) { [baselineStates addObject:stateData]; [baselineFrames addObject:frameData]; }
    else if (!check([baselineStates[index] isEqual:stateData] && [baselineFrames[index] isEqual:frameData],@"policy_invariance")) return NO;
    [observations addObject:@{@"tick":@(host.tick),@"frame_id":@(info.frame_id),@"cell":@(cell),@"mask":@(mask),@"count":@(count),@"won":@(won),@"raw_and_semantic_pass":@YES}];
    }
    if (!capture) return YES;
    if (!check([host refreshFrame] && host.window.visible && host.window.firstResponder==host.gameView,@"production_view")) return NO;
    NSView *view=host.gameView; [view layoutSubtreeIfNeeded]; [view displayIfNeeded];
    NSRect raster=host.rasterRect;
    /* Named UI states retain the complete shell. Every other checkpoint still
       captures the actual production view, restricted to its guest raster. */
    NSRect captureRect=png?view.bounds:NSIntersectionRect(view.bounds,NSIntegralRect(raster));
    NSRect backingRect=[view convertRectToBacking:captureRect];
    NSBitmapImageRep *bitmap=[view bitmapImageRepForCachingDisplayInRect:captureRect];
    if ([control isEqual:@"missing-capture"]) bitmap=nil;
    if (!check(bitmap && bitmap.bitmapData && bitmap.pixelsWide>0 && bitmap.pixelsHigh>0 &&
        bitmap.bytesPerRow>0 && bitmap.bitsPerSample==8 && bitmap.samplesPerPixel>=3,@"capture_missing")) return NO;
    if (!check(NSContainsRect(captureRect,raster) &&
        fabs(bitmap.pixelsWide-backingRect.size.width)<.01 &&
        fabs(bitmap.pixelsHigh-backingRect.size.height)<.01,@"capture_backing_geometry")) return NO;
    [view cacheDisplayInRect:captureRect toBitmapImageRep:bitmap];
    bitmap=[bitmap bitmapImageRepByConvertingToColorSpace:NSColorSpace.sRGBColorSpace renderingIntent:NSColorRenderingIntentDefault];
    if (!check(bitmap!=nil,@"capture_color_space")) return NO;
    for (unsigned i=0;i<n;i++) {
        NSPoint sample=NSMakePoint(raster.origin.x+(coordinates[i][0]+.5)*raster.size.width/320,
            raster.origin.y+(coordinates[i][1]+.5)*raster.size.height/224);
        CGFloat pixelX=(sample.x-captureRect.origin.x)*bitmap.pixelsWide/captureRect.size.width;
        CGFloat pixelY=(sample.y-captureRect.origin.y)*bitmap.pixelsHigh/captureRect.size.height;
        NSInteger x=(NSInteger)floor(pixelX), y=(NSInteger)floor(pixelY);
        NSPoint backingSample=[view convertPointToBacking:sample];
        /* AppKit backing coordinates are unflipped; bitmap rows follow this
           view's top-down coordinates. Compare before integer rounding. */
        CGFloat backingY=view.flipped?NSMaxY(backingRect)-backingSample.y:backingSample.y-NSMinY(backingRect);
        if (!check(fabs(pixelX-(backingSample.x-NSMinX(backingRect)))<.01 &&
            fabs(pixelY-backingY)<.01,@"capture_crop_mapping")) {
            fprintf(stderr,"crop mapping local %.6f,%.6f backing %.6f,%.6f rect %.6f,%.6f %.6f,%.6f pixel %ld,%ld\n",
                sample.x,sample.y,backingSample.x,backingSample.y,backingRect.origin.x,backingRect.origin.y,
                backingRect.size.width,backingRect.size.height,(long)x,(long)y);
            return NO;
        }
        if (!check(x>=0&&y>=0&&x<bitmap.pixelsWide&&y<bitmap.pixelsHigh,@"capture_geometry")) return NO;
        NSUInteger components[8]={0}; [bitmap getPixel:components atX:x y:y];
        unsigned expected[]={ (colors[i]&31)*255/31,((colors[i]>>5)&31)*255/31,((colors[i]>>10)&31)*255/31 };
        if ([control isEqual:@"wrong-pixel"] && i==0) expected[0]=255;
        if (!check(bitmap.colorSpace.colorSpaceModel==NSColorSpaceModelRGB &&
            labs((long)components[0]-expected[0])<=4 && labs((long)components[1]-expected[1])<=4 &&
            labs((long)components[2]-expected[2])<=4,@"capture_pixel")) {
            fprintf(stderr,"capture %u at %ld,%ld: %lu,%lu,%lu expected %u,%u,%u; %s\n",i,(long)x,(long)y,
                components[0],components[1],components[2],expected[0],expected[1],expected[2],bitmap.colorSpace.description.UTF8String);
            return NO;
        }
    }
    if (recordCheckpoint) {
        NSMutableDictionary *item=[observations.lastObject mutableCopy];
        item[@"capture_pass"]=@YES;
        item[@"capture_width"]=@(bitmap.pixelsWide); item[@"capture_height"]=@(bitmap.pixelsHigh);
        item[@"backing_scale"]=@(host.window.backingScaleFactor);
        observations[observations.count-1]=item;
    }
    if (png) {
        NSData *data=[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if (!check([data writeToFile:png atomically:YES],@"capture_write")) return NO;
    }
    return YES;
}
static BOOL observe(VSAppKitHost *host,unsigned cell,unsigned mask,unsigned count,unsigned won,BOOL capture,NSString *png) {
    /* A full backing-scale capture and its converted bitmap are temporary.
       Drain them per checkpoint; the arrays retain the comparison evidence. */
    @autoreleasepool {
        return observeOnce(host,cell,mask,count,won,capture,png);
    }
}
/* Literal game expectations authored separately from the guest program. Up is
   deliberately unmapped in the native shell; its checkpoint remains a no-op. */
typedef struct { unsigned buttons,cell,mask,count,won; } Checkpoint;
static const Checkpoint schedule[]={
 {32,1,0,0,0},{32,1,0,0,0},{0,1,0,0,0},{4,0,0,0,0},{4,0,0,0,0},{0,0,0,0,0},
 {4,0,0,0,0},{0,0,0,0,0},{32,0,1,1,0},{0,0,1,1,0},{32,0,1,1,0},{0,0,1,1,0},
 {12,0,1,1,0},{0,0,1,1,0},{8,1,1,1,0},{8,1,1,1,0},{0,1,1,1,0},
 {40,2,5,2,0},{40,2,5,2,0},{0,2,5,2,0},{8,3,5,2,0},{0,3,5,2,0},
 {8,3,5,2,0},{0,3,5,2,0},{32,3,13,3,1},{0,3,13,3,1},{36,3,13,3,1},{0,3,13,3,1},
 {60,1,0,0,0},{60,1,0,0,0},{0,1,0,0,0},{36,0,1,1,0},{0,0,1,1,0},
 {56,1,0,0,0},{56,1,0,0,0},{0,1,0,0,0},{0,1,0,0,0},{0,1,0,0,0},
 {36,0,1,1,0},{0,0,1,1,0},{8,1,1,1,0},{0,1,1,1,0},{40,2,5,2,0},{0,2,5,2,0},
 {40,3,13,3,1},{0,3,13,3,1},{16,1,0,0,0},{16,1,0,0,0},{0,1,0,0,0}
};
static BOOL buttons(VSAppKitHost *host,unsigned wanted) {
    unsigned before=host.heldButtons,bits[]={4,8,32,16}; unsigned short codes[]={123,124,49,36};
    for (unsigned i=0;i<4;i++) if (((before^wanted)&bits[i]) && !post(host,codes[i],(wanted&bits[i])!=0,NO)) return NO;
    for (unsigned i=0;i<4;i++) if ((wanted&bits[i]) && !post(host,codes[i],YES,YES)) return NO;
    return YES;
}
static void recordFocus(VSAppKitHost *host,NSWindow *other,NSUInteger variant,NSString *stage) {
    [focusStates addObject:@{@"policy":@(variant),@"stage":stage,
        @"application_active":@(NSApp.active),@"host_key":@(host.window.keyWindow),
        @"other_key":@(other.keyWindow),@"host_first_responder":@(host.window.firstResponder==host.gameView),
        @"held_buttons":@(host.heldButtons),@"focus_lost_status":@([host.statusText containsString:@"focus lost"])}];
}
static BOOL play(NSData *image,NSUInteger variant) {
    VSAppKitHost *host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){variant?1.0/120:1.0/60,variant?3:1,variant!=0}];
    inputHost=host; inputPolicy=variant; inputCheckpoint=0;
    BOOL ok=NO; NSWindow *other=nil; NSMutableData *bad=nil; host.stopAtTick=393216;
    if (!check([host open],@"native_launch")) goto done;
    if ([control isEqual:@"missing-frame"]) {
        uint8_t unavailable[143360]; vs_video_frame_info info;
        if (!check([host copyRawFrame:unavailable capacity:sizeof unavailable info:&info],@"raw_frame")) goto done;
    }
    [host.window setContentSize:NSMakeSize(480,400)];
    if (!layoutOK(host) || !waitingOK(host,YES)) goto done;
    if (captureDirectory) {
        NSView *view=host.gameView; [view displayIfNeeded];
        NSBitmapImageRep *bitmap=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
        [view cacheDisplayInRect:view.bounds toBitmapImageRep:bitmap];
        if (!check([[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
            writeToFile:[captureDirectory stringByAppendingPathComponent:[NSString stringWithFormat:@"waiting-%lu.png",(unsigned long)variant]] atomically:YES],@"capture_write")) goto done;
    }
    [host.window setContentSize:variant?NSMakeSize(480,400):NSMakeSize(800,560)];
    if (!layoutOK(host) || !through(host,393216) || !observe(host,1,0,0,0,YES,
        captureDirectory?[captureDirectory stringByAppendingPathComponent:[NSString stringWithFormat:@"play-%lu.png",(unsigned long)variant]]:nil)) goto done;
    for (NSUInteger i=0;i<sizeof schedule/sizeof schedule[0];i++) {
        inputCheckpoint=i+1;
        const Checkpoint *e=&schedule[i];
        fixedInputBoundary=YES;
        if (!buttons(host,e->buttons)) goto done;
        fixedInputBoundary=NO;
        NSString *png=captureDirectory && i==24?[captureDirectory stringByAppendingPathComponent:[NSString stringWithFormat:@"win-%lu.png",(unsigned long)variant]]:nil;
        if (!through(host,393216+(i+1)*32768) || !observe(host,e->cell,e->mask,e->count,e->won,YES,png)) goto done;
        if (!variant) completedCheckpoints++;
    }
    if (!variant) baselineEvents=host.admittedEvents;
    else if (!check([baselineEvents isEqual:host.admittedEvents],@"event_timestamp_invariance")) goto done;
    [host.window setContentSize:NSMakeSize(1280,960)];
    recordCheckpoint=NO;
    if (!layoutOK(host) || !observe(host,1,0,0,0,YES,captureDirectory?[captureDirectory stringByAppendingPathComponent:[NSString stringWithFormat:@"large-%lu.png",(unsigned long)variant]]:nil)) goto done;
    recordCheckpoint=YES;
    recordFocus(host,nil,variant,@"before_hold");
    /* Visibility and first responder do not establish a prior key window.
       Exercise a real key resignation only after native acquisition completes. */
    [NSApp activateIgnoringOtherApps:YES];
    [host.window makeKeyAndOrderFront:nil]; [host.window makeFirstResponder:host.gameView];
    NSTimeInterval focusDeadline=NSDate.timeIntervalSinceReferenceDate+.25;
    while ((!NSApp.active || !host.window.keyWindow) && NSDate.timeIntervalSinceReferenceDate<focusDeadline) pump(.001);
    recordFocus(host,nil,variant,@"key_acquired");
    if (!check(NSApp.active && host.window.keyWindow && host.window.firstResponder==host.gameView,@"focus_key_acquisition")) goto done;
    if (!buttons(host,52)) goto done;
    recordFocus(host,nil,variant,@"after_hold");
    if (!check(host.heldButtons==52,@"held_before_focus")) goto done;
    other=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,100,100) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    other.releasedWhenClosed=NO; [other makeKeyAndOrderFront:nil];
    focusDeadline=NSDate.timeIntervalSinceReferenceDate+.25;
    while ((!other.keyWindow || host.window.keyWindow || host.heldButtons!=0 ||
        ![host.statusText containsString:@"focus lost"]) && NSDate.timeIntervalSinceReferenceDate<focusDeadline) pump(.001);
    recordFocus(host,other,variant,@"after_transfer");
    BOOL focus=check(other.keyWindow && !host.window.keyWindow && host.heldButtons==0 &&
        [host.statusText containsString:@"focus lost"],@"focus_release");
    [other close]; [host.window makeKeyAndOrderFront:nil]; [host.window makeFirstResponder:host.gameView];
    if (!focus || !through(host,host.tick+32768) || !check([host.admittedEvents.lastObject[@"buttons"] unsignedIntValue]==0,@"focus_sample")) goto done;
    if (!buttons(host,52)) goto done;
    if (!check([host reloadImage:image] && host.heldButtons==0 && host.tick==0 && host.admittedEvents.count==0,@"reload_release")) goto done;
    if (!through(host,393216)) goto done;
    uint8_t state[32];
    if (!check(vs_instance_read_memory(host.instance,0x06020000,state,sizeof state)==VS_OK && word(state+8)==1 && word(state+24)==0,@"reload_guest")) goto done;
    if (!buttons(host,52)) goto done;
    bad=[image mutableCopy]; ((uint8_t *)bad.mutableBytes)[0]=255; ((uint8_t *)bad.mutableBytes)[1]=255;
    if (!check([host reloadImage:bad],@"fault_reload")) goto done;
    if (!buttons(host,52)) goto done;
    host.stopAtTick=4096; pump(.03);
    uint64_t faultTick=host.tick; NSUInteger events=host.admittedEvents.count;
    if (!buttons(host,8)) goto done;
    pump(.02);
    if (!check(host.faulted && !host.timerActive && host.heldButtons==0 && host.tick==faultTick && host.admittedEvents.count==events &&
        [host.statusText containsString:@"Close and relaunch"],@"fault_lifetime")) goto done;
    [host.window setContentSize:NSMakeSize(480,400)];
    if (!layoutOK(host) || !waitingOK(host,NO)) goto done;
    if (captureDirectory) {
        NSView *view=host.gameView; [view displayIfNeeded];
        NSBitmapImageRep *bitmap=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
        [view cacheDisplayInRect:view.bounds toBitmapImageRep:bitmap];
        if (!check([[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
            writeToFile:[captureDirectory stringByAppendingPathComponent:[NSString stringWithFormat:@"fault-%lu.png",(unsigned long)variant]] atomically:YES],@"capture_write")) goto done;
    }
    if (!check([host reloadImage:image] && host.timerActive && !host.faulted && host.heldButtons==0,@"fault_reload_recovery") || !through(host,393216)) goto done;
    ok=YES;
done:
    fixedInputBoundary=NO;
    callbackTotal+=host.timerCallbacks; [host.window performClose:nil]; [host close]; pump(.001);
    return check(host.closed && !host.instance && !host.timerActive && host.heldButtons==0,@"close_lifetime") && ok;
}
/* Retained historical diagnostics compile for source continuity, but no entry
   dispatches them. New evidence belongs to appkit_background_smoke. */
static int __attribute__((unused)) legacyFocusDiagnostics(int argc,char **argv) {
    @autoreleasepool {
        alarm(12); /* Backstop even if a native callback or run-loop regresses. */
        BOOL ok=NO; NSString *error=nil; NSData *image=nil; VSAppKitHost *controlHost=nil;
        NSMutableArray *negativeControls=[NSMutableArray array];
        observations=[NSMutableArray array]; focusStates=[NSMutableArray array]; inputStates=[NSMutableArray array];
        requestedEvents=[NSMutableArray array]; baselineStates=[NSMutableArray array]; baselineFrames=[NSMutableArray array];
        deliveredRequests=[NSMutableIndexSet indexSet];
        if (argc<3 || strcmp(argv[1],"--fixture")) { failure=@"arguments"; goto done; }
        for (int i=3;i<argc;i++) {
            if (!strcmp(argv[i],"--control") && i+1<argc) control=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--captures") && i+1<argc) captureDirectory=[NSString stringWithUTF8String:argv[++i]];
            else { failure=@"arguments"; goto done; }
        }
        image=VSReadImage([NSString stringWithUTF8String:argv[2]],&error);
        if (!image) { failure=@"image_admission"; goto done; }
        [VSIntegrationApplication sharedApplication]; [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited]; [NSApp finishLaunching];
        if ([control isEqual:@"native-failures"]) {
            NSArray *names=@[@"wrong-semantic",@"wrong-pixel",@"no-input",@"missing-frame",@"malformed-frame",@"missing-capture"];
            NSArray *details=@[@"semantic",@"capture_pixel",@"semantic",@"raw_frame",@"frame_geometry",@"capture_missing"];
            for (NSUInteger i=0;i<names.count;i++) {
                control=names[i]; failure=@"none"; recordCheckpoint=YES;
                [observations removeAllObjects]; [baselineStates removeAllObjects]; [baselineFrames removeAllObjects];
                BOOL result;
                if (i==2 || i==3) {
                    /* Withheld events need the real play path; a missing frame
                       needs a fresh instance before its first publication. */
                    result=play(image,0);
                } else {
                    /* These four controls alter only the observation seam.
                       Keep one actual production host at the same ready tick. */
                    if (!controlHost) {
                        controlHost=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/60,1,NO}];
                        controlHost.stopAtTick=393216;
                        if (!check([controlHost open],@"native_launch") || !through(controlHost,393216)) goto done;
                    }
                    [controlHost.window makeKeyAndOrderFront:nil];
                    [controlHost.window makeFirstResponder:controlHost.gameView];
                    result=observe(controlHost,1,0,0,0,YES,nil);
                }
                [negativeControls addObject:@{@"control":control,@"observed_success":@(result),@"detail":failure}];
                if (result || ![failure isEqual:details[i]]) { failure=@"negative_control_not_rejected"; goto done; }
            }
            [controlHost close];
            if (!check(controlHost.closed && !controlHost.instance && !controlHost.timerActive &&
                controlHost.heldButtons==0,@"close_lifetime")) goto done;
            failure=@"none"; ok=YES; goto done;
        }
        if (!play(image,0) || !play(image,1)) goto done;
        if (!check(completedCheckpoints==49 && observations.count==100,@"full_native_schedule")) goto done;
        ok=YES;
done:;
        callbackTotal+=controlHost.timerCallbacks; [controlHost close];
        NSDictionary *record=@{@"schema_version":@1,@"component":@"appkit-host",@"status":ok?@"pass":@"fail",
            @"detail":failure,@"timer_callbacks":@(callbackTotal),@"actual_window_responder_capture":@(ok&&negativeControls.count==0),
            @"completed_checkpoints":@(completedCheckpoints),@"policy_invariance":@(ok&&negativeControls.count==0),@"lifecycle_pass":@(ok&&negativeControls.count==0),
            @"negative_controls":negativeControls,
            @"focus_states":focusStates,
            @"input_states":inputStates,
            @"requested_event_count":@(requestedEvents.count),@"delivered_event_count":@(deliveredRequests.count),
            @"policies":@[@{@"interval":@(1.0/60),@"render_every":@1,@"chunks":@[@4096]},
                          @{@"interval":@(1.0/120),@"render_every":@3,@"chunks":@[@997,@4096,@211,@17]}],
            @"events":baselineEvents?baselineEvents:@[],@"observations":observations};
        NSData *json=[NSJSONSerialization dataWithJSONObject:record options:0 error:NULL];
        puts([[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding].UTF8String);
        return ok?0:1;
    }
}
int main(int argc,char **argv) {
    (void)argc; (void)argv;
    @autoreleasepool {
        [VSIntegrationApplication sharedApplication];
        if (![NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited]) return 1;
        [NSApp finishLaunching];
        puts("{\"schema_version\":1,\"component\":\"appkit-host\",\"status\":\"fail\",\"detail\":\"legacy_focus_diagnostics_quarantined\"}");
        return 1;
    }
}
