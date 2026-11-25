#import "appkit_host.h"
#import <AVFAudio/AVFAudio.h>
#include "audio_sink.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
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

/* The source-node body (D-02): C only, with no Objective-C messaging,
   allocation or locks, because AVFAudio may call it on any thread (A6). The
   sink's SPSC acquire/release indices carry the hand-off from the main thread.
   A buffer list other than two planar float buffers of frameCount samples is
   zero-filled and refused, which fails the render that asked for it. */
static OSStatus VSAudioSourceRender(vs_host_audio_sink *sink, AVAudioFrameCount frames, AudioBufferList *output) {
    if (!sink || !output) return kAudio_ParamError;
    BOOL usable = output->mNumberBuffers == 2;
    for (UInt32 b=0; b<output->mNumberBuffers; b++) {
        if (!output->mBuffers[b].mData || output->mBuffers[b].mDataByteSize < (UInt64)frames*sizeof(float)) usable = NO;
    }
    if (!usable) {
        for (UInt32 b=0; b<output->mNumberBuffers; b++)
            if (output->mBuffers[b].mData) memset(output->mBuffers[b].mData,0,output->mBuffers[b].mDataByteSize);
        return kAudio_ParamError;
    }
    vs_host_audio_pull_f32(sink,(float *)output->mBuffers[0].mData,(float *)output->mBuffers[1].mData,frames);
    return noErr;
}

/* Profile-5 audio output (D-01, D-02, correction 7). The ring, sink and
   scratch are C memory owned here; the producer is the main thread (a drain
   after every advance in pace:, one render pass after each pace callback). The
   engine and its source node are stopped and released before the ring is
   freed. Main thread only, except the source block. */
@interface VSAudioOutput : NSObject
@property(nonatomic, readonly) vs_host_audio_sink *sink;
@property(nonatomic, readonly) int16_t *scratch;
@property(nonatomic, readonly) size_t scratchFrames;
@end

/* Host audio captures are bounded (T-18-16). */
#define VS_HOST_AUDIO_CAPTURE_MAX_BYTES 65536u

@implementation VSAudioOutput {
    AVAudioEngine *_engine;
    AVAudioSourceNode *_source;
    AVAudioPCMBuffer *_buffer;
    uint64_t _engineFrames, _renderCalls;
    AVAudioFramePosition _sampleBase;
    BOOL _live;
    int16_t *_pulledCapture;
    NSUInteger _captureBytes;
    NSMutableData *_enginePCM;
    NSDictionary *_final;
    NSData *_finalPulled;
}
- (instancetype)initWithRingFrames:(NSUInteger)ringFrames captureBytes:(NSUInteger)captureBytes {
    self = [super init];
    if (!self) return nil;
    vs_audio_profile_info info;
    if (ringFrames < 8 || ringFrames > VS_HOST_AUDIO_RING_MAX_FRAMES || captureBytes > VS_HOST_AUDIO_CAPTURE_MAX_BYTES ||
        vs_audio_profile_get(VS_PROFILE_DIRECT_LOAD_AUDIO,&info) != VS_OK ||
        info.read_frames_per_call == 0 || info.read_frames_per_call > 4096) return nil;
    _sink = calloc(1,sizeof *_sink);
    int16_t *ring = calloc(ringFrames*2u,sizeof *ring);
    _scratchFrames = (size_t)info.read_frames_per_call;
    _scratch = calloc(_scratchFrames*2u,sizeof *_scratch);
    if (!_sink || !ring || !_scratch || vs_host_audio_sink_init(_sink,ring,(uint32_t)ringFrames) != VS_OK) {
        free(ring); free(_scratch); free(_sink); _sink = NULL; _scratch = NULL; return nil;
    }
    if (![self bindCaptureBytes:captureBytes]) { [self invalidate]; return nil; }
    return self;
}
/* Pulled frames are captured by the sink, engine output after each render on
   the main thread; both stop at captureBytes (4 bytes per stereo frame). */
- (BOOL)bindCaptureBytes:(NSUInteger)captureBytes {
    size_t frames = captureBytes/4u;
    int16_t *capture = frames ? calloc(frames*2u,sizeof *capture) : NULL;
    if (frames && !capture) return NO;
    if (vs_host_audio_sink_set_capture(_sink,capture,frames) != VS_OK) { free(capture); return NO; }
    free(_pulledCapture); _pulledCapture = capture;
    _captureBytes = frames*4u;
    _enginePCM = [NSMutableData dataWithCapacity:_captureBytes];
    return _enginePCM != nil;
}
- (void)dealloc { [self invalidate]; }
- (AVAudioSourceNode *)sourceNodeWithFormat:(AVAudioFormat *)format {
    vs_host_audio_sink *sink = _sink; /* the block captures only this C pointer */
    return [[AVAudioSourceNode alloc] initWithFormat:format renderBlock:^OSStatus(BOOL *isSilence,
            const AudioTimeStamp *timestamp, AVAudioFrameCount frameCount, AudioBufferList *outputData) {
        (void)isSilence; (void)timestamp;
        return VSAudioSourceRender(sink,frameCount,outputData);
    }];
}
/* Fixed order (A1, A2, A4): the engine is created and switched to manual
   offline rendering before any of its nodes is touched; the source node is then
   attached, connected to the main mixer and the engine started. The format is a
   plain value object made before the engine exists. Any error fails closed. */
- (BOOL)startOfflineEngine {
    if (!_sink || _engine) return NO;
    AVAudioFormat *format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:VS_HOST_AUDIO_RATE_LABEL_HZ channels:2];
    if (!format) return NO;
    NSError *error = nil;
    AVAudioEngine *engine = [[AVAudioEngine alloc] init];
    if (!engine || ![engine enableManualRenderingMode:AVAudioEngineManualRenderingModeOffline format:format
            maximumFrameCount:VS_HOST_AUDIO_RENDER_MAX_FRAMES error:&error]) return NO;
    AVAudioSourceNode *source = [self sourceNodeWithFormat:format];
    if (!source) return NO;
    [engine attachNode:source];
    [engine connect:source to:engine.mainMixerNode format:format];
    if (![engine startAndReturnError:&error]) { [engine detachNode:source]; return NO; }
    AVAudioFormat *rendered = engine.manualRenderingFormat;
    AVAudioPCMBuffer *buffer = [[AVAudioPCMBuffer alloc] initWithPCMFormat:rendered frameCapacity:VS_HOST_AUDIO_RENDER_MAX_FRAMES];
    if (!buffer || !buffer.floatChannelData || rendered.commonFormat != AVAudioPCMFormatFloat32 ||
        rendered.channelCount != 2 || rendered.isInterleaved || rendered.sampleRate != VS_HOST_AUDIO_RATE_LABEL_HZ) {
        [engine stop]; [engine detachNode:source]; return NO;
    }
    _engine = engine; _source = source; _buffer = buffer;
    return YES;
}
/* Owner-only live output (D-06): a separate engine NOT in manual mode with the
   same source block and sink, pulled by the default output device. Never used
   by automation; the host skips its render pass in this mode. */
- (BOOL)startLiveEngine {
    if (!_sink || _engine) return NO;
    AVAudioFormat *format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:VS_HOST_AUDIO_RATE_LABEL_HZ channels:2];
    if (!format) return NO;
    NSError *error = nil;
    AVAudioEngine *engine = [[AVAudioEngine alloc] init];
    AVAudioSourceNode *source = [self sourceNodeWithFormat:format];
    if (!engine || !source) return NO;
    [engine attachNode:source];
    [engine connect:source to:engine.mainMixerNode format:format];
    if (![engine startAndReturnError:&error]) { [engine stop]; [engine detachNode:source]; return NO; }
    _engine = engine; _source = source; _live = YES;
    return YES;
}
/* Reload (D-02): the engine stops first, so no consumer runs while the sink is
   reset (or rebuilt for a new ring size) and the captures and engine counters
   are cleared; resume restarts the same engine. */
- (BOOL)resetWithRingFrames:(NSUInteger)ringFrames captureBytes:(NSUInteger)captureBytes {
    if (!_sink || ringFrames < 8 || ringFrames > VS_HOST_AUDIO_RING_MAX_FRAMES ||
        captureBytes > VS_HOST_AUDIO_CAPTURE_MAX_BYTES) return NO;
    [_engine stop];
    if (ringFrames != _sink->cap_frames) {
        int16_t *ring = calloc(ringFrames*2u,sizeof *ring);
        if (!ring) return NO;
        free(_sink->ring); _sink->ring = NULL;
        if (vs_host_audio_sink_init(_sink,ring,(uint32_t)ringFrames) != VS_OK) { free(ring); return NO; }
    } else vs_host_audio_sink_reset(_sink);
    _engineFrames = _renderCalls = 0;
    return [self bindCaptureBytes:captureBytes];
}
- (BOOL)resume {
    NSError *error = nil;
    if (!_sink || !_engine || ![_engine startAndReturnError:&error]) return NO;
    /* A restarted offline timeline is measured from here. */
    _sampleBase = _engine.isInManualRenderingMode ? _engine.manualRenderingSampleTime : 0;
    return YES;
}
/* Renders every pending frame plus `extra` (once) in requests of at most 512
   frames; each must report Success with frameLength equal to the request. */
- (BOOL)renderPending:(NSUInteger)extra {
    if (!_sink || !_engine || !_buffer) return NO;
    uint64_t remaining = vs_host_audio_pending(_sink) + (uint64_t)extra;
    while (remaining) {
        AVAudioFrameCount n = (AVAudioFrameCount)(remaining < VS_HOST_AUDIO_RENDER_MAX_FRAMES ?
            remaining : VS_HOST_AUDIO_RENDER_MAX_FRAMES);
        NSError *error = nil;
        AVAudioEngineManualRenderingStatus status = [_engine renderOffline:n toBuffer:_buffer error:&error];
        _renderCalls++;
        if (status != AVAudioEngineManualRenderingStatusSuccess || _buffer.frameLength != n) return NO;
        _engineFrames += n;
        [self captureEngineFrames:n];
        remaining -= n;
    }
    return YES;
}
/* Engine output re-quantized exactly (v * 32768, D-02 / A9) on the main thread. */
- (void)captureEngineFrames:(AVAudioFrameCount)frames {
    float *const *channels = _buffer.floatChannelData;
    NSUInteger room = (_captureBytes - MIN(_captureBytes,_enginePCM.length))/4u;
    NSUInteger take = MIN((NSUInteger)frames,room);
    for (NSUInteger k=0; channels && k<take; k++) {
        int16_t frame[2] = {vs_host_audio_s16_from_f32(channels[0][k]),vs_host_audio_s16_from_f32(channels[1][k])};
        [_enginePCM appendBytes:frame length:sizeof frame];
    }
}
/* Offline captures only: a live device thread may still be writing the capture. */
- (NSData *)pulledPCM {
    if (!_sink) return _finalPulled ? _finalPulled : [NSData data];
    if (_live && _engine.running) return [NSData data];
    vs_host_audio_counters c;
    vs_host_audio_get_counters(_sink,&c);
    return [NSData dataWithBytes:_pulledCapture length:(NSUInteger)c.captured_frames*4u];
}
- (NSData *)enginePCM { return _enginePCM ? [_enginePCM copy] : [NSData data]; }
- (NSDictionary *)counters {
    if (!_sink) return _final ? _final : @{};
    vs_host_audio_counters c;
    vs_host_audio_get_counters(_sink,&c);
    AVAudioFramePosition sampleTime = _engine.isInManualRenderingMode ? _engine.manualRenderingSampleTime-_sampleBase : 0;
    return @{@"produced":@(c.produced), @"enqueued":@(c.enqueued), @"overrun_frames":@(c.overrun_frames),
        @"core_not_ready":@(c.core_not_ready), @"pulled":@(c.pulled), @"underrun_frames":@(c.underrun_frames),
        @"underrun_events":@(c.underrun_events), @"source_frames":@(c.source_frames), @"pending":@(c.pending),
        @"core_next_frame_id":@(c.core_next_frame_id), @"engine_frames":@(_engineFrames),
        @"engine_sample_time":@(sampleTime), @"render_calls":@(_renderCalls)};
}
- (void)stop { [_engine stop]; }
/* Stops and releases the engine and its source node, then frees the ring;
   the last counters stay readable. */
- (void)invalidate {
    if (!_sink) return;
    _final = [self counters]; _finalPulled = [self pulledPCM];
    [_engine stop];
    if (_source) [_engine detachNode:_source];
    _buffer = nil; _source = nil; _engine = nil;
    vs_host_audio_sink_set_capture(_sink,NULL,0);
    free(_pulledCapture); _pulledCapture = NULL;
    free(_sink->ring); _sink->ring = NULL;
    free(_scratch); _scratch = NULL;
    free(_sink); _sink = NULL;
}
@end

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
@property(nonatomic) VSAudioOutput *audio;
@property(nonatomic) vs_host_audio_mode audioState;
@property(nonatomic, readwrite) NSString *audioFailure;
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
        _audioRingFrames = VS_HOST_AUDIO_RING_FRAMES;
        if (policy.interval <= 0 || !isfinite(policy.interval) || policy.renderEvery == 0 ||
            (profile!=VS_PROFILE_DIRECT_LOAD && profile!=VS_PROFILE_DIRECT_LOAD_GRAPHICS &&
             profile!=VS_PROFILE_DIRECT_LOAD_AUDIO) ||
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
- (NSDictionary *)audioCounters { return self.audio ? self.audio.counters : @{}; }
- (NSData *)audioPulledPCM { return self.audio ? self.audio.pulledPCM : [NSData data]; }
- (NSData *)audioEnginePCM { return self.audio ? self.audio.enginePCM : [NSData data]; }
- (NSString *)scopeText { return self.view.labels.count>5 ? self.view.labels[5].stringValue : nil; }
- (NSString *)audioMode {
    switch (self.audioState) {
    case VS_HOST_AUDIO_OFFLINE: return @"offline";
    case VS_HOST_AUDIO_LIVE: return @"live";
    case VS_HOST_AUDIO_LIVE_FAILED: return @"live_failed";
    case VS_HOST_AUDIO_NONE: default: return @"none";
    }
}
/* Profile 5 only (D-01): one output whose engine is running before the view or
   timer exists. Profiles 3 and 4 create no output and no engine, and refuse
   live output. Live output (owner-only, D-06) falls back to the offline engine
   with the live-failed text when it does not start; nothing falls back to a
   silent or engine-less path (correction 2). */
- (BOOL)startAudio {
    if (self.profile!=VS_PROFILE_DIRECT_LOAD_AUDIO) return !self.audioLive;
    if (self.audio) return NO;
    self.audioFailure = nil;
    VSAudioOutput *audio = [[VSAudioOutput alloc] initWithRingFrames:self.audioRingFrames captureBytes:self.audioCaptureLimit];
    if (!audio) { self.audioFailure = @"audio_setup_refused"; return NO; }
    vs_host_audio_mode mode = VS_HOST_AUDIO_OFFLINE;
    if (self.audioLive) mode = [audio startLiveEngine] ? VS_HOST_AUDIO_LIVE : VS_HOST_AUDIO_LIVE_FAILED;
    if (mode!=VS_HOST_AUDIO_LIVE && ![audio startOfflineEngine]) {
        [audio invalidate]; self.audioFailure = @"audio_engine_unavailable"; return NO;
    }
    self.audio = audio; self.audioState = mode;
    return YES;
}
- (BOOL)open {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed || self.view || !self.instance || self.background ||
        NSApp.activationPolicy==NSApplicationActivationPolicyProhibited) return NO;
    if (![self startAudio]) return NO;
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
    if (!self.background || self.audioLive || self.closed || self.view || !self.instance ||
        NSApp.activationPolicy!=NSApplicationActivationPolicyProhibited) return NO;
    if (![self startAudio]) return NO;
    [self prepareView];
    [self setStatus:@"Waiting for guest frame" color:NSColor.labelColor];
    [self startTimer];
    return self.view && !self.window && !self.view.window && self.timerActive;
}
- (void)prepareView {
    self.view = [[VSGameView alloc] initWithFrame:NSMakeRect(0,0,800,560)]; self.view.host = self;
    /* Label 5 (D-05): profiles 3/4 keep their bytes from the shared table; profile 5 names its audio mode. */
    const char *scope = vs_host_scope_text(self.profile,self.audioState);
    NSArray *strings = @[@"VirtuaSaturn", @"Collect all three tokens: move to each token, then press Space (A).",
        @"Controls", @"Left / Right: move · Space (A): collect · Return (Start): restart.",
        @"Start or restart: press Return (Start).",
        scope ? @(scope) : @"", @"Starting VirtuaSaturn…"];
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
    [self.audio stop];
    [self setStatus:[NSString stringWithFormat:
        @"Guest stopped: %@. Close and relaunch VirtuaSaturn to start a fresh run.",detail] color:NSColor.systemRedColor];
    self.view.needsLayout = YES; self.view.needsDisplay = YES;
}
- (BOOL)reloadImage:(NSData *)image {
    NSAssert(NSThread.isMainThread, @"Main thread required");
    if (self.closed || !self.instance || image.length==0 || image.length>VS_DIRECT_LOAD_IMAGE_CAPACITY) return NO;
    [self clearInput]; [self.events removeAllObjects]; self.tick = 0;
    self.faulted = NO; self.view.image = nil; self.frameStatus = VS_NOT_READY;
    /* Audio stops rendering and its sink is reset before the instance is (D-02). */
    if (self.audio) {
        self.audioFailure = nil;
        if (![self.audio resetWithRingFrames:self.audioRingFrames captureBytes:self.audioCaptureLimit]) {
            self.audioFailure = @"audio_setup_refused"; [self fail:@"Audio engine unavailable"]; return NO;
        }
    }
    if (vs_instance_reset(self.instance)!=VS_OK || vs_instance_load_direct(self.instance,image.bytes,image.length,
        VS_DIRECT_LOAD_DEFAULT_ADDRESS,VS_DIRECT_LOAD_DEFAULT_ADDRESS)!=VS_OK) { [self fail:@"Image loading failed"]; return NO; }
    if (self.audio && ![self.audio resume]) {
        self.audioFailure = @"audio_engine_unavailable"; [self fail:@"Audio engine unavailable"]; return NO;
    }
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
    VSAudioOutput *audio = self.audio;
    uint64_t remaining = MIN(UINT64_C(65536),self.stopAtTick-self.tick);
    /* Uneven requests still exhaust only one finite callback budget. */
    static const uint64_t chunks[] = {997,4096,211,17}; NSUInteger index=0;
    while (remaining) {
        /* AppKit's MIN macro may evaluate an operand twice. Keep the chunk
           iterator outside it so a final short request cannot underflow. */
        uint64_t limit = self.policy.unevenChunks?chunks[index++%4]:UINT64_C(4096);
        uint64_t n = MIN(remaining,limit);
        vs_advance_result r;
        /* Profile 5 drains after every advance (correction 7); profiles 3/4 keep the bare advance. */
        vs_status status = audio ? vs_host_audio_advance(self.instance,audio.sink,n,&r,audio.scratch,audio.scratchFrames)
                                 : vs_instance_advance(self.instance,n,&r);
        if (audio && status==VS_NOT_READY) { self.audioFailure = @"audio_drain_stalled"; [self fail:@"Audio drain stalled"]; return; }
        if (status!=VS_OK) { [self fail:@"Guest advance refused"]; return; }
        self.tick = r.total_ticks;
        if (r.consumed_ticks!=n || r.stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED || r.fault_kind!=VS_GUEST_FAULT_NONE) {
            [self fail:[NSString stringWithFormat:@"Execution fault %u at synthetic tick %llu (opcode %04x, PC %08x)",
                (unsigned)r.fault_kind,(unsigned long long)self.tick,r.fault_opcode,r.fault_pc]]; return;
        }
        remaining -= n;
    }
    /* One offline render pass per callback, before the frame refresh. */
    if (audio && self.audioState!=VS_HOST_AUDIO_LIVE && ![audio renderPending:self.audioExtraPull]) {
        self.audioFailure = @"audio_render_failed"; [self fail:@"Audio render failed"]; return;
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
        ((self.profile==VS_PROFILE_DIRECT_LOAD_GRAPHICS || self.profile==VS_PROFILE_DIRECT_LOAD_AUDIO) && frame.frame_id==0)) {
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
    /* The engine and its node stop and are released before the ring is freed, then the instance goes. */
    [self.audio invalidate];
    vs_instance *owned=self.instance; self.instance=NULL; vs_instance_destroy(&owned);
    self.window.delegate=nil; [self.window close]; self.view.host=nil;
}
@end
