#import "appkit_host.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>

NSData *VSReadImage(NSString *path, NSString **error) {
    uint8_t bytes[VS_DIRECT_LOAD_IMAGE_CAPACITY];
    int fd = open(path.fileSystemRepresentation, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    struct stat st;
    size_t n = 0;
    BOOL ok = fd >= 0 && fstat(fd, &st) == 0 && S_ISREG(st.st_mode) &&
        st.st_size > 0 && (uint64_t)st.st_size <= sizeof bytes && st.st_size % 2 == 0;
    if (ok) {
        while (n < (size_t)st.st_size) {
            ssize_t got = read(fd, bytes+n, (size_t)st.st_size-n);
            if (got < 0 && errno == EINTR) continue;
            if (got <= 0) { ok = NO; break; }
            n += (size_t)got;
        }
        uint8_t extra;
        if (ok && read(fd, &extra, 1) != 0) ok = NO;
    }
    if (fd >= 0) close(fd);
    if (!ok) {
        if (error) *error = @"Use a readable, nonempty, even-sized regular guest image of at most 65536 bytes.";
        return nil;
    }
    return [NSData dataWithBytes:bytes length:n];
}

@class VSGameView;
@interface VSAppKitHost ()
@property(nonatomic, readwrite) NSWindow *window;
@property(nonatomic, readwrite) vs_instance *instance;
@property(nonatomic, readwrite) uint64_t tick;
@property(nonatomic, readwrite) uint32_t heldButtons;
@property(nonatomic, readwrite) NSUInteger timerCallbacks;
@property(nonatomic, readwrite) BOOL closed;
@property(nonatomic, readwrite) BOOL faulted;
@property(nonatomic) NSTimer *timer;
@property(nonatomic) VSGameView *view;
@property(nonatomic) VSHostPolicy policy;
@property(nonatomic) BOOL inputDirty;
@property(nonatomic) NSMutableArray<NSDictionary *> *events;
@property(nonatomic, readwrite) vs_profile_id profile;
@property(nonatomic, readwrite) BOOL background;
@property(nonatomic, readwrite) vs_status frameStatus;
- (void)prepareView;
- (void)key:(NSEvent *)event down:(BOOL)down;
- (void)fail:(NSString *)detail;
- (void)pace:(NSTimer *)timer;
- (void)clearInput;
- (void)startTimer;
@end

@interface VSGameView : NSView
@property(nonatomic, weak) VSAppKitHost *host;
@property(nonatomic) NSImage *image;
@property(nonatomic) NSArray<NSTextField *> *labels;
@property(nonatomic) NSTextField *waitingLabel;
@property(nonatomic) NSRect raster;
@property(nonatomic) NSRect informationSurface;
@end

static NSDictionary *VSTextAttributes(CGFloat size, BOOL heading, NSColor *color) {
    NSMutableParagraphStyle *paragraph = [[NSMutableParagraphStyle alloc] init];
    paragraph.minimumLineHeight = paragraph.maximumLineHeight = size*(heading?1.2:size==16?1.35:1.3);
    paragraph.lineBreakMode = NSLineBreakByWordWrapping;
    return @{NSFontAttributeName:[NSFont systemFontOfSize:size weight:heading?NSFontWeightSemibold:NSFontWeightRegular],
        NSForegroundColorAttributeName:color, NSParagraphStyleAttributeName:paragraph};
}

@implementation VSGameView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)becomeFirstResponder { self.needsDisplay = YES; return YES; }
- (BOOL)resignFirstResponder { self.needsDisplay = YES; return YES; }
- (void)keyDown:(NSEvent *)event { [self.host key:event down:YES]; }
- (void)keyUp:(NSEvent *)event { [self.host key:event down:NO]; }
- (void)layout {
    [super layout];
    CGFloat width = MAX(1, self.bounds.size.width-48), y = 24;
    for (NSUInteger i=0; i<2; i++) {
        NSTextField *label = self.labels[i];
        CGFloat h = ceil([label.cell cellSizeForBounds:NSMakeRect(0,0,width,1000)].height);
        label.frame = NSMakeRect(24,y,width,h); y += h+8;
    }
    CGFloat bottom = self.bounds.size.height-24;
    for (NSInteger i=(NSInteger)self.labels.count-1; i>=2; i--) {
        NSTextField *label = self.labels[(NSUInteger)i];
        CGFloat h = ceil([label.cell cellSizeForBounds:NSMakeRect(0,0,width,1000)].height);
        bottom -= h; label.frame = NSMakeRect(24,bottom,width,h); bottom -= 8;
    }
    self.informationSurface = NSMakeRect(16,bottom, self.bounds.size.width-32,self.bounds.size.height-16-bottom);
    NSRect area = NSMakeRect(24,y+8,width,MAX(1,bottom-y-24));
    CGFloat scale = MIN(area.size.width/320,area.size.height/224);
    self.raster = NSMakeRect(NSMidX(area)-160*scale,NSMidY(area)-112*scale,320*scale,224*scale);
    CGFloat waitingHeight = ceil([self.waitingLabel.cell cellSizeForBounds:NSMakeRect(0,0,width,1000)].height);
    self.waitingLabel.frame = NSMakeRect(area.origin.x,area.origin.y,width,waitingHeight);
    self.waitingLabel.hidden = self.image != nil || self.host.faulted;
    self.needsDisplay = YES;
}
- (void)drawRect:(NSRect)dirty {
    (void)dirty;
    [NSColor.windowBackgroundColor setFill]; NSRectFill(self.bounds);
    [NSColor.controlBackgroundColor setFill]; NSRectFill(self.informationSurface);
    /* Semantic backgrounds can coincide in dark appearance; the native
       separator keeps the information/status group perceptible there. */
    [NSColor.separatorColor setStroke];
    NSBezierPath *group = [NSBezierPath bezierPathWithRect:self.informationSurface];
    group.lineWidth = 1; [group stroke];
    if (self.image) {
        NSGraphicsContext.currentContext.imageInterpolation = NSImageInterpolationNone;
        [self.image drawInRect:self.raster fromRect:NSMakeRect(0,0,320,224)
            operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:nil];
    }
    if (self.window.keyWindow && self.window.firstResponder == self) {
        [NSColor.controlAccentColor setStroke];
        NSBezierPath *cue = [NSBezierPath bezierPathWithRect:NSInsetRect(self.raster,-4,-4)];
        cue.lineWidth = 2; [cue stroke];
    }
}
@end

@implementation VSAppKitHost
- (instancetype)initWithImage:(NSData *)image policy:(VSHostPolicy)policy {
    return [self initWithImage:image policy:policy profile:VS_PROFILE_DIRECT_LOAD background:NO];
}
- (instancetype)initWithImage:(NSData *)image policy:(VSHostPolicy)policy profile:(vs_profile_id)profile background:(BOOL)background {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    self = [super init];
    if (self) {
        _policy = policy; _profile = profile; _background = background;
        _frameStatus = VS_NOT_READY; _stopAtTick = UINT64_MAX; _events = [NSMutableArray array];
        if (policy.interval <= 0 || !isfinite(policy.interval) || policy.renderEvery == 0 ||
            (profile!=VS_PROFILE_DIRECT_LOAD && profile!=VS_PROFILE_DIRECT_LOAD_GRAPHICS) ||
            vs_instance_create(profile,&_instance) != VS_OK) return nil;
        if (![self reloadImage:image]) { vs_instance_destroy(&_instance); return nil; }
    }
    return self;
}
- (NSView *)gameView { return self.view; }
- (BOOL)timerActive { return self.timer.valid; }
- (NSArray<NSDictionary *> *)admittedEvents { return [self.events copy]; }
- (NSString *)statusText { NSString *text=self.view.labels.lastObject.stringValue; return text?text:@"Starting VirtuaSaturn…"; }
- (NSRect)rasterRect { [self.view layoutSubtreeIfNeeded]; return self.view.raster; }
- (BOOL)open {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed || self.view || !self.instance || self.background ||
        NSApp.activationPolicy==NSApplicationActivationPolicyProhibited) return NO;
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,800,560)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable
        backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.title = @"VirtuaSaturn";
    self.window.contentMinSize = NSMakeSize(480,400); self.window.contentMaxSize = NSMakeSize(1280,960);
    self.window.delegate = self;
    [self prepareView];
    self.window.contentView = self.view; [self.window center];
    [self.window makeKeyAndOrderFront:nil]; [self.window makeFirstResponder:self.view];
    [NSApp activateIgnoringOtherApps:YES]; [NSApp updateWindows];
    [self setStatus:@"Keyboard ready." color:NSColor.labelColor];
    [self startTimer];
    return self.window.visible && self.window.firstResponder == self.view;
}
- (BOOL)openBackground {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (!self.background || self.closed || self.view || !self.instance ||
        NSApp.activationPolicy!=NSApplicationActivationPolicyProhibited) return NO;
    [self prepareView];
    [self setStatus:@"Waiting for guest frame" color:NSColor.labelColor];
    [self startTimer];
    return self.view && !self.window && !self.view.window && self.timerActive;
}
- (void)prepareView {
    self.view = [[VSGameView alloc] initWithFrame:NSMakeRect(0,0,800,560)]; self.view.host = self;
    NSArray *strings = @[@"VirtuaSaturn", @"Collect all three tokens: move to each token, then press Space (A).",
        @"Controls", @"Left / Right: move · Space (A): collect · Return (Start): restart.",
        @"Start or restart: press Return (Start).",
        @"Silent, direct-loaded guest; firmware and CD boot are outside this route.", @"Starting VirtuaSaturn…"];
    NSMutableArray *labels = [NSMutableArray array];
    for (NSUInteger i=0;i<strings.count;i++) {
        NSTextField *label = [NSTextField wrappingLabelWithString:strings[i]];
        label.attributedStringValue = [[NSAttributedString alloc] initWithString:strings[i]
            attributes:VSTextAttributes(i==0?24:i==1?16:i==2?20:12,i==0||i==2,
                i==4?NSColor.controlAccentColor:NSColor.labelColor)];
        [self.view addSubview:label]; [labels addObject:label];
    }
    self.view.labels = labels;
    self.view.waitingLabel = [NSTextField wrappingLabelWithString:@""];
    NSMutableAttributedString *waiting = [[NSMutableAttributedString alloc]
        initWithString:@"Waiting for guest frame\n" attributes:VSTextAttributes(20,YES,NSColor.labelColor)];
    [waiting appendAttributedString:[[NSAttributedString alloc]
        initWithString:@"The first guest frame will appear here when startup completes."
        attributes:VSTextAttributes(16,NO,NSColor.labelColor)]];
    self.view.waitingLabel.attributedStringValue = waiting;
    [self.view addSubview:self.view.waitingLabel];
}
- (void)startTimer {
    [self.timer invalidate];
    __weak VSAppKitHost *weakSelf = self;
    self.timer = [NSTimer scheduledTimerWithTimeInterval:self.policy.interval repeats:YES block:^(NSTimer *timer) {
        [weakSelf pace:timer];
    }];
}
- (void)key:(NSEvent *)event down:(BOOL)down {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (!self.instance || self.closed || self.faulted || (down && event.ARepeat)) return;
    uint32_t bit = event.keyCode==123?4:event.keyCode==124?8:event.keyCode==49?32:event.keyCode==36?16:0;
    uint32_t next = down ? self.heldButtons|bit : self.heldButtons&~bit;
    if (next != self.heldButtons) { self.heldButtons = next; self.inputDirty = YES; }
}
- (void)clearInput { self.heldButtons = 0; self.inputDirty = YES; }
- (void)setStatus:(NSString *)text color:(NSColor *)color {
    self.view.labels.lastObject.attributedStringValue = [[NSAttributedString alloc]
        initWithString:text attributes:VSTextAttributes(12,NO,color)];
    self.view.needsLayout = YES; self.view.needsDisplay = YES;
}
- (void)windowDidResignKey:(NSNotification *)notification {
    (void)notification;
    [self clearInput];
    if (!self.faulted) [self setStatus:@"Keyboard focus lost; guest continues. Click the window to resume controls." color:NSColor.labelColor];
    self.view.needsLayout = YES; self.view.needsDisplay = YES;
}
- (void)windowDidBecomeKey:(NSNotification *)notification {
    (void)notification;
    if (!self.faulted) [self setStatus:@"Keyboard ready." color:NSColor.labelColor];
    self.view.needsLayout = YES; self.view.needsDisplay = YES;
}
- (void)fail:(NSString *)detail {
    [self clearInput]; self.faulted = YES;
    [self.timer invalidate]; self.timer = nil;
    [self setStatus:[NSString stringWithFormat:
        @"Guest stopped: %@. Close and relaunch VirtuaSaturn to start a fresh run.",detail] color:NSColor.systemRedColor];
    self.view.needsLayout = YES; self.view.needsDisplay = YES;
}
- (BOOL)reloadImage:(NSData *)image {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed || !self.instance || image.length==0 || image.length>VS_DIRECT_LOAD_IMAGE_CAPACITY) return NO;
    [self clearInput]; [self.events removeAllObjects]; self.tick = 0;
    self.faulted = NO; self.view.image = nil; self.frameStatus = VS_NOT_READY;
    if (vs_instance_reset(self.instance)!=VS_OK || vs_instance_load_direct(self.instance,image.bytes,image.length,
        VS_DIRECT_LOAD_DEFAULT_ADDRESS,VS_DIRECT_LOAD_DEFAULT_ADDRESS)!=VS_OK) { [self fail:@"Image loading failed"]; return NO; }
    if (self.view) {
        [self setStatus:self.background?@"Waiting for guest frame":@"Keyboard ready." color:NSColor.labelColor];
        self.view.needsLayout = YES; self.view.needsDisplay = YES;
        if (!self.timer.valid) [self startTimer];
    }
    return YES;
}
- (void)pace:(NSTimer *)timer {
    (void)timer;
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed || self.faulted || !self.instance || self.tick>=self.stopAtTick) return;
    self.timerCallbacks++;
    /* Dirty logical state is copied at the next cumulative guest boundary,
       before the CPU work at that timestamp, through the shared profile-3/4 SMPC. */
    if (self.inputDirty) {
        vs_input_event event = {self.tick,self.heldButtons};
        if (vs_instance_schedule_input(self.instance,&event,1)!=VS_OK) { [self fail:@"Input admission failed"]; return; }
        [self.events addObject:@{@"tick":@(self.tick),@"buttons":@(self.heldButtons)}];
        if (self.events.count>256) [self.events removeObjectAtIndex:0];
        self.inputDirty = NO;
    }
    uint64_t remaining = MIN(UINT64_C(65536),self.stopAtTick-self.tick);
    /* Uneven requests still exhaust only one finite callback budget. */
    static const uint64_t chunks[] = {997,4096,211,17}; NSUInteger index=0;
    while (remaining) {
        /* AppKit's MIN macro may evaluate an operand twice. Keep the chunk
           iterator outside it so a final short request cannot underflow. */
        uint64_t limit = self.policy.unevenChunks?chunks[index++%4]:UINT64_C(4096);
        uint64_t n = MIN(remaining,limit);
        vs_advance_result r;
        if (vs_instance_advance(self.instance,n,&r)!=VS_OK) { [self fail:@"Guest advance refused"]; return; }
        self.tick = r.total_ticks;
        if (r.consumed_ticks!=n || r.stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED || r.fault_kind!=VS_GUEST_FAULT_NONE) {
            [self fail:[NSString stringWithFormat:@"Execution fault %u at synthetic tick %llu (opcode %04x, PC %08x)",
                (unsigned)r.fault_kind,(unsigned long long)self.tick,r.fault_opcode,r.fault_pc]]; return;
        }
        remaining -= n;
    }
    if (self.timerCallbacks%self.policy.renderEvery==0) [self refreshFrame];
}
- (BOOL)copyRawFrame:(uint8_t *)bytes capacity:(size_t)capacity info:(vs_video_frame_info *)info {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (!self.instance || !bytes || !info || capacity<143360) return NO;
    vs_video_capability_info cap;
    self.frameStatus = VS_INVALID_ARGUMENT;
    if (vs_video_capability(self.profile,&cap)!=VS_OK || !cap.available ||
        cap.format!=VS_VIDEO_FORMAT_RGB555_BE || cap.width!=320 || cap.height!=224) return NO;
    vs_video_frame_info frame;
    self.frameStatus = vs_instance_copy_video_frame(self.instance,bytes,capacity,&frame);
    if (self.frameStatus!=VS_OK) return NO;
    if (frame.width!=320 || frame.height!=224 || frame.row_stride_bytes!=640 ||
        (self.profile==VS_PROFILE_DIRECT_LOAD && frame.frame_id!=self.tick/1024) ||
        (self.profile==VS_PROFILE_DIRECT_LOAD_GRAPHICS && frame.frame_id==0)) {
        self.frameStatus = VS_INVALID_ARGUMENT; return NO;
    }
    *info = frame; return YES;
}
- (BOOL)refreshFrame {
    uint8_t raw[143360]; vs_video_frame_info frame;
    if (![self copyRawFrame:raw capacity:sizeof raw info:&frame]) {
        if (self.frameStatus==VS_NOT_READY) return YES;
        [self fail:@"No valid 320 by 224 RGB555 frame is available"]; return NO;
    }
    NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:320 pixelsHigh:224
        bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace
        bytesPerRow:960 bitsPerPixel:24];
    if (!bitmap || !bitmap.bitmapData || bitmap.bytesPerRow!=960) { [self fail:@"Frame allocation failed"]; return NO; }
    for (size_t y=0;y<224;y++) for (size_t x=0;x<320;x++) {
        size_t o=y*640+x*2; uint16_t p=(uint16_t)((unsigned)raw[o]<<8|raw[o+1]);
        uint8_t *rgb=bitmap.bitmapData+y*(size_t)bitmap.bytesPerRow+x*3;
        rgb[0]=(uint8_t)((p&31)*255/31); rgb[1]=(uint8_t)(((p>>5)&31)*255/31); rgb[2]=(uint8_t)(((p>>10)&31)*255/31);
    }
    bitmap = [bitmap bitmapImageRepByRetaggingWithColorSpace:NSColorSpace.sRGBColorSpace];
    if (!bitmap) { [self fail:@"Frame color-space tagging failed"]; return NO; }
    NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize(320,224)]; [image addRepresentation:bitmap];
    self.view.image=image;
    if (self.background && !self.faulted)
        [self setStatus:@"Guest frame ready" color:NSColor.labelColor];
    self.view.needsLayout=YES; self.view.needsDisplay=YES; return YES;
}
- (void)windowWillClose:(NSNotification *)notification { (void)notification; [self close]; }
- (void)close {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed) return;
    self.closed = YES; [self clearInput];
    [self.timer invalidate]; self.timer=nil;
    vs_instance *owned=self.instance; self.instance=NULL; vs_instance_destroy(&owned);
    self.window.delegate=nil; [self.window close]; self.view.host=nil;
}
@end
