#import "appkit_host.h"
#import <AVFAudio/AVFAudio.h>
#import <objc/runtime.h>
#include <CommonCrypto/CommonDigest.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "audio_sink.h"
#include "audio_reference.h"

/* Background-only AppKit offline-render host test (Phase 18 D-02, D-03, D-07, D-14).
   Two controls, one JSON line each (schema 1, component appkit-audio):
     --control probe  one offline engine with its own source node and no host,
                      run loop, window or timer: call order, per-render status
                      and frameLength, sample time vs frames vs block frames,
                      main-thread split, leading offset, int16 round trip over
                      all 65,536 values, a 513-frame and a never-started render.
     --control main   the fork image on the Phase 17 schedule through the
                      production host (profile 5, offline engine), a test-owned
                      reference instance (tests/audio_reference.h), the
                      underrun/overrun controls and the profile 3/4 scope text.
   Observe only this process. Unsafe requests are counted AND refused, as in
   appkit_background_smoke.m (copied, not shared: that file is pinned). */
static NSUInteger activationRequests, windowRequests, keyRequests, orderRequests, responderRequests;
static NSUInteger activeNotifications, keyNotifications, mainNotifications, policyRequests;
/* Engine observation (D-07): inits, offline manual enables, starts outside
   manual mode (refused), mixer/output/input getters before enable. Getter
   calls nested inside the framework's own init/enable are counted apart. */
static NSUInteger engineInits, enableCalls, manualEnables, realtimeStarts, touchedBeforeEnable;
static NSUInteger touchedInsideSetup, inputTouches, configChanges, insideSetup;
static atomic_ulong offMainTouches;
static NSMutableArray *engineEvents;
static NSTimeInterval started;
static NSMutableArray *safety;
static NSMutableDictionary *record;
static NSString *failure=@"none", *control=@"none";
static NSUInteger callbacks;
static NSInteger policyBefore=-1, policyAfter=-1;
static BOOL policyRequestReturned;
static char enabledKey;
/* Host captures are bounded at 65,536 bytes (16,384 stereo frames). */
#define SMOKE_CAPTURE_BYTES 65536u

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

static void engineEvent(NSString *name) {
    if (!pthread_main_np()) { atomic_fetch_add(&offMainTouches,1); return; }
    if (engineEvents.count<64) [engineEvents addObject:name];
}
static BOOL engineEnabled(AVAudioEngine *engine) { return objc_getAssociatedObject(engine,&enabledKey)!=nil; }
static void touched(AVAudioEngine *engine, NSString *name) {
    engineEvent(name);
    if (!pthread_main_np()) return;
    if (insideSetup) touchedInsideSetup++;
    else if (!engineEnabled(engine)) touchedBeforeEnable++;
}
@interface AVAudioEngine (VSObservation)
- (instancetype)vs_init __attribute__((objc_method_family(init)));
- (BOOL)vs_enableManualRenderingMode:(AVAudioEngineManualRenderingMode)mode format:(AVAudioFormat *)format
                  maximumFrameCount:(AVAudioFrameCount)maximum error:(NSError **)error;
- (BOOL)vs_startAndReturnError:(NSError **)error;
- (AVAudioMixerNode *)vs_mainMixerNode;
- (AVAudioOutputNode *)vs_outputNode;
- (AVAudioInputNode *)vs_inputNode;
@end
@implementation AVAudioEngine (VSObservation)
- (instancetype)vs_init {
    engineInits++; engineEvent(@"init"); insideSetup++;
    self = [self vs_init];
    insideSetup--;
    return self;
}
- (BOOL)vs_enableManualRenderingMode:(AVAudioEngineManualRenderingMode)mode format:(AVAudioFormat *)format
                  maximumFrameCount:(AVAudioFrameCount)maximum error:(NSError **)error {
    enableCalls++; insideSetup++;
    BOOL ok = [self vs_enableManualRenderingMode:mode format:format maximumFrameCount:maximum error:error];
    insideSetup--;
    if (ok && mode==AVAudioEngineManualRenderingModeOffline) {
        manualEnables++; objc_setAssociatedObject(self,&enabledKey,@YES,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    engineEvent(!ok?@"enable_failed":mode==AVAudioEngineManualRenderingModeOffline?@"enable_offline":@"enable_realtime");
    return ok;
}
/* A start outside offline manual mode is counted and refused before the
   framework sees it, so no realtime (device-driven) engine ever starts here. */
- (BOOL)vs_startAndReturnError:(NSError **)error {
    if (!engineEnabled(self) || !self.isInManualRenderingMode ||
        self.manualRenderingMode!=AVAudioEngineManualRenderingModeOffline) {
        realtimeStarts++; engineEvent(@"start_refused");
        if (error) *error=[NSError errorWithDomain:@"VSAudioSmoke" code:1 userInfo:nil];
        return NO;
    }
    engineEvent(@"start_offline");
    return [self vs_startAndReturnError:error];
}
- (AVAudioMixerNode *)vs_mainMixerNode { touched(self,@"mainMixerNode"); return [self vs_mainMixerNode]; }
- (AVAudioOutputNode *)vs_outputNode { touched(self,@"outputNode"); return [self vs_outputNode]; }
- (AVAudioInputNode *)vs_inputNode { inputTouches++; touched(self,@"inputNode"); return [self vs_inputNode]; }
@end

/* Every boolean record field is a JSON boolean: a boxed C comparison would be
   an integer, which the runner's `is True` gates refuse (first N-a run). */
static NSNumber *flag(BOOL value) { return value?@YES:@NO; }
static BOOL check(BOOL value, NSString *detail) { if (!value && [failure isEqual:@"none"]) failure=detail; return value; }
static NSTimeInterval uptime(void) { return NSProcessInfo.processInfo.systemUptime; }
static double ms(NSTimeInterval since) { return round((uptime()-since)*1e6)/1e3; }
static void exchange(SEL original, SEL replacement) {
    method_exchangeImplementations(class_getInstanceMethod(NSWindow.class,original),class_getInstanceMethod(NSWindow.class,replacement));
}
/* Swizzles only AVAudioEngine's own entry, adding one first if the selector is inherited. */
static void swizzleEngine(SEL original, SEL replacement) {
    Class cls=AVAudioEngine.class;
    Method o=class_getInstanceMethod(cls,original), r=class_getInstanceMethod(cls,replacement);
    if (class_addMethod(cls,original,method_getImplementation(r),method_getTypeEncoding(r)))
        class_replaceMethod(cls,replacement,method_getImplementation(o),method_getTypeEncoding(o));
    else method_exchangeImplementations(o,r);
}
static BOOL safe(VSAppKitHost *host, NSString *stage) {
    BOOL ok=NSApp.activationPolicy==NSApplicationActivationPolicyProhibited && !NSApp.active &&
        NSApp.windows.count==0 && !host.window && !host.gameView.window &&
        !(activationRequests|windowRequests|keyRequests|orderRequests|responderRequests|policyRequests|
          activeNotifications|keyNotifications|mainNotifications);
    /* Bounded evidence: transitions plus the first unsafe observation. */
    if (![stage isEqual:@"pump"] || !ok) {
        if (safety.count<32) [safety addObject:@{@"stage":stage,@"seconds":@(uptime()-started),
            @"policy":@(NSApp.activationPolicy),@"active":flag(NSApp.active),@"windows":@(NSApp.windows.count),
            @"has_responder":flag(host.window.firstResponder!=nil),@"safe":flag(ok)}];
    }
    return check(ok,@"background_safety");
}
static NSDictionary *counters(void) {
    return @{@"activation_requests":@(activationRequests),@"window_requests":@(windowRequests),
        @"key_requests":@(keyRequests),@"order_requests":@(orderRequests),@"responder_requests":@(responderRequests),
        @"policy_requests":@(policyRequests),@"active_notifications":@(activeNotifications),
        @"key_notifications":@(keyNotifications),@"main_notifications":@(mainNotifications)};
}
static NSDictionary *engineRecord(void) {
    return @{@"engine_inits":@(engineInits),@"enable_calls":@(enableCalls),@"manual_enables":@(manualEnables),
        @"realtime_starts":@(realtimeStarts),@"touched_before_enable":@(touchedBeforeEnable),
        @"touched_inside_setup":@(touchedInsideSetup),@"input_touches":@(inputTouches),
        @"off_main_touches":@(atomic_load(&offMainTouches)),@"config_changes":@(configChanges),
        @"live_engine_constructed":@((NSInteger)engineInits-(NSInteger)manualEnables),
        @"events":[engineEvents copy]};
}
static NSDictionary *policyRecord(void) {
    return @{@"before":@(policyBefore),@"request_returned":flag(policyRequestReturned),@"after":@(policyAfter),
        @"end":@(NSApp?NSApp.activationPolicy:-1)};
}

/* A fatal signal (abort, alarm, trap) after a stage boundary still yields one
   JSON line: the record so far, pre-serialized, plus the signal number. */
static char abortPrefix[32768];
static volatile sig_atomic_t abortLength;
static void onFatal(int sig) {
    if (abortLength>0) {
        char digits[8]; int n=0; unsigned v=(unsigned)sig;
        do { digits[sizeof digits-1-(unsigned)n++]=(char)('0'+v%10); v/=10; } while (v && n<7);
        (void)!write(STDOUT_FILENO,abortPrefix,(size_t)abortLength);
        (void)!write(STDOUT_FILENO,digits+sizeof digits-n,(size_t)n);
        (void)!write(STDOUT_FILENO,"}\n",2);
    }
    _exit(1);
}
static void stage(NSString *name) {
    @autoreleasepool {
        NSMutableDictionary *partial=[record mutableCopy];
        [partial addEntriesFromDictionary:@{@"schema_version":@1,@"component":@"appkit-audio",@"control":control,
            @"status":@"fail",@"detail":@"child_aborted",@"stage":name,@"first_failure":failure,
            @"policy":policyRecord(),@"counters":counters(),@"engine":engineRecord(),
            @"safety":[safety copy],@"elapsed_seconds":@(uptime()-started)}];
        NSData *json=[NSJSONSerialization dataWithJSONObject:partial options:0 error:NULL];
        abortLength=0;
        if (json.length>1 && json.length+16<sizeof abortPrefix) {
            memcpy(abortPrefix,json.bytes,json.length-1);
            memcpy(abortPrefix+json.length-1,",\"signal\":",10);
            abortLength=(sig_atomic_t)(json.length-1+10);
        }
    }
}

/* ---- probe (correction 1): the manual-rendering facts, no host ---- */
#define PROBE_FRAMES 32768u
typedef struct { uint64_t position, frames, calls, main_calls, other_calls, bad_buffers, overflow; } probe_source;
static probe_source probeState, unstartedState;
/* C only (A6): every int16 value in order, -32768..32767, as stereo frames; past the end, zeros. */
static OSStatus probeRender(probe_source *s, AVAudioFrameCount frames, AudioBufferList *out) {
    if (pthread_main_np()) s->main_calls++; else s->other_calls++;
    s->calls++; s->frames+=frames;
    if (!out || out->mNumberBuffers!=2 || !out->mBuffers[0].mData || !out->mBuffers[1].mData ||
        out->mBuffers[0].mDataByteSize<frames*sizeof(float) || out->mBuffers[1].mDataByteSize<frames*sizeof(float)) {
        s->bad_buffers++; return kAudio_ParamError;
    }
    float *left=out->mBuffers[0].mData, *right=out->mBuffers[1].mData;
    for (AVAudioFrameCount k=0;k<frames;k++) {
        if (s->position<PROBE_FRAMES) {
            left[k]=(float)((int32_t)(2*s->position)-32768)/VS_HOST_AUDIO_SCALE;
            right[k]=(float)((int32_t)(2*s->position)-32767)/VS_HOST_AUDIO_SCALE;
            s->position++;
        } else { left[k]=right[k]=0; s->overflow++; }
    }
    return noErr;
}
static AVAudioSourceNode *probeNode(AVAudioFormat *format, probe_source *state) {
    return [[AVAudioSourceNode alloc] initWithFormat:format renderBlock:^OSStatus(BOOL *isSilence,
            const AudioTimeStamp *timestamp, AVAudioFrameCount frameCount, AudioBufferList *outputData) {
        (void)isSilence; (void)timestamp;
        return probeRender(state,frameCount,outputData);
    }];
}
static id errorCode(NSError *error) { return error?@(error.code):(id)NSNull.null; }
/* Offset search: the first o in [0, limit] minimizing the mismatch count of
   engine frame i+o vs expected frame i (the leading offset, A11). */
static void bestOffset(const int16_t *engine, const int16_t *expected, uint64_t frames, uint64_t limit,
                       uint64_t *offset, uint32_t *error, uint64_t *mismatches) {
    *offset=0; vs_audio_compare_offset(engine,expected,frames,0,error,mismatches);
    for (uint64_t o=1;o<=limit && *mismatches;o++) {
        uint32_t e; uint64_t m;
        vs_audio_compare_offset(engine,expected,frames,o,&e,&m);
        if (m<*mismatches) { *offset=o; *error=e; *mismatches=m; }
    }
}
static AVAudioEngine *offlineEngine(AVAudioFormat *format, AVAudioSourceNode *source, NSMutableDictionary *steps,
                                    NSMutableDictionary *errors, NSString *prefix, BOOL start) {
    NSError *error=nil; NSTimeInterval t=uptime();
    AVAudioEngine *engine=[[AVAudioEngine alloc] init];
    steps[[prefix stringByAppendingString:@"init"]]=@(ms(t));
    if (!check(engine!=nil,@"audio_engine_unavailable")) return nil;
    t=uptime();
    BOOL enabled=[engine enableManualRenderingMode:AVAudioEngineManualRenderingModeOffline format:format
        maximumFrameCount:VS_HOST_AUDIO_RENDER_MAX_FRAMES error:&error];
    steps[[prefix stringByAppendingString:@"enable"]]=@(ms(t)); errors[[prefix stringByAppendingString:@"enable"]]=errorCode(error);
    if (!check(enabled && !error,@"audio_engine_unavailable")) return nil;
    t=uptime(); [engine attachNode:source]; engineEvent(@"attach");
    steps[[prefix stringByAppendingString:@"attach"]]=@(ms(t));
    t=uptime(); [engine connect:source to:engine.mainMixerNode format:format]; engineEvent(@"connect");
    steps[[prefix stringByAppendingString:@"connect"]]=@(ms(t));
    if (!start) return engine;
    t=uptime(); error=nil;
    BOOL running=[engine startAndReturnError:&error];
    steps[[prefix stringByAppendingString:@"start"]]=@(ms(t)); errors[[prefix stringByAppendingString:@"start"]]=errorCode(error);
    if (!check(running && !error,@"audio_engine_unavailable")) { [engine detachNode:source]; return nil; }
    return engine;
}
static BOOL probe(NSMutableDictionary *facts) {
    NSTimeInterval wall=uptime(), t;
    NSMutableDictionary *steps=[NSMutableDictionary dictionary], *errors=[NSMutableDictionary dictionary];
    facts[@"step_ms"]=steps; facts[@"errors"]=errors;
    AVAudioFormat *format=[[AVAudioFormat alloc] initStandardFormatWithSampleRate:VS_HOST_AUDIO_RATE_LABEL_HZ channels:2];
    if (!check(format!=nil,@"audio_engine_unavailable")) return NO;
    t=uptime(); AVAudioSourceNode *source=probeNode(format,&probeState); engineEvent(@"source_node");
    steps[@"source_node"]=@(ms(t));
    if (!check(source!=nil,@"audio_engine_unavailable")) return NO;
    AVAudioEngine *engine=offlineEngine(format,source,steps,errors,@"",YES);
    if (!engine) return NO;
    AVAudioFormat *rendered=engine.manualRenderingFormat;
    facts[@"manual_format"]=@{@"common_format":@(rendered.commonFormat),@"channels":@(rendered.channelCount),
        @"interleaved":flag(rendered.isInterleaved),@"sample_rate":@(rendered.sampleRate),
        @"maximum_frames":@(engine.manualRenderingMaximumFrameCount),@"manual":flag(engine.isInManualRenderingMode),
        @"mode":@(engine.manualRenderingMode)};
    AVAudioPCMBuffer *buffer=[[AVAudioPCMBuffer alloc] initWithPCMFormat:rendered frameCapacity:1024];
    int16_t *captured=calloc(2u*PROBE_FRAMES,sizeof *captured), *expected=calloc(2u*PROBE_FRAMES,sizeof *expected);
    if (!check(buffer && buffer.floatChannelData && captured && expected,@"audio_engine_unavailable")) {
        free(captured); free(expected); [engine stop]; [engine detachNode:source]; return NO;
    }
    for (uint32_t i=0;i<2u*PROBE_FRAMES;i++) expected[i]=(int16_t)((int32_t)i-32768);
    static const AVAudioFrameCount sizes[]={1,2,7,8,17,128,512};
    uint64_t frames=0, calls=0, statusFailures=0, lengthMismatches=0; id firstRenderError=NSNull.null;
    AVAudioFramePosition sampleStart=engine.manualRenderingSampleTime;
    stage(@"probe_render");
    t=uptime();
    while (frames<PROBE_FRAMES && calls<2u*PROBE_FRAMES) {
        AVAudioFrameCount n=(AVAudioFrameCount)MIN((uint64_t)sizes[calls%7],(uint64_t)PROBE_FRAMES-frames);
        NSError *error=nil;
        AVAudioEngineManualRenderingStatus status=[engine renderOffline:n toBuffer:buffer error:&error];
        calls++;
        if (status!=AVAudioEngineManualRenderingStatusSuccess) {
            statusFailures++; if (firstRenderError==NSNull.null) firstRenderError=@{@"status":@(status),@"error":errorCode(error)};
            break;
        }
        AVAudioFrameCount got=buffer.frameLength;
        if (got!=n) lengthMismatches++;
        if (got==0) break;
        for (AVAudioFrameCount k=0;k<got && frames+k<PROBE_FRAMES;k++) {
            captured[2u*(frames+k)]=vs_host_audio_s16_from_f32(buffer.floatChannelData[0][k]);
            captured[2u*(frames+k)+1u]=vs_host_audio_s16_from_f32(buffer.floatChannelData[1][k]);
        }
        frames+=got;
    }
    steps[@"render"]=@(ms(t));
    AVAudioFramePosition sampleEnd=engine.manualRenderingSampleTime;
    probe_source block=probeState;
    uint64_t offset=0, mismatches=0; uint32_t maxError=0; int64_t firstEqual=-1;
    for (uint64_t k=0;k<MIN(frames,(uint64_t)PROBE_FRAMES) && firstEqual<0;k++)
        if (captured[2u*k]==expected[0] && captured[2u*k+1u]==expected[1]) firstEqual=(int64_t)k;
    bestOffset(captured,expected,MIN(frames,(uint64_t)PROBE_FRAMES),512,&offset,&maxError,&mismatches);
    free(captured); free(expected);
    facts[@"renders"]=@{@"sizes":@[@1,@2,@7,@8,@17,@128,@512],@"calls":@(calls),@"status_failures":@(statusFailures),
        @"length_mismatches":@(lengthMismatches),@"first_error":firstRenderError,@"frames":@(frames),
        @"sample_time":@(sampleEnd-sampleStart),@"sample_time_start":@(sampleStart),@"block_frames":@(block.frames),
        @"block_calls":@(block.calls),@"block_main_thread_calls":@(block.main_calls),
        @"block_other_thread_calls":@(block.other_calls),@"block_bad_buffers":@(block.bad_buffers),
        @"block_overflow_frames":@(block.overflow),@"expected_frames":@(PROBE_FRAMES)};
    facts[@"round_trip"]=@{@"leading_offset":@(offset),@"first_equal_index":@(firstEqual),
        @"max_error_lsb":@(maxError),@"mismatch_frames":@(mismatches),@"values":@(2u*PROBE_FRAMES)};
    check(statusFailures==0 && lengthMismatches==0,@"audio_render_failed");
    check(frames==PROBE_FRAMES && sampleEnd-sampleStart==(AVAudioFramePosition)PROBE_FRAMES &&
        block.frames==PROBE_FRAMES && block.bad_buffers==0,@"audio_counter_identity");
    /* Refusal controls: more than the enabled maximum, and an engine never started. */
    stage(@"probe_oversize");
    { AVAudioPCMBuffer *big=[[AVAudioPCMBuffer alloc] initWithPCMFormat:rendered frameCapacity:1024];
      NSError *error=nil; NSString *exception=nil; NSInteger status=-1000; t=uptime();
      @try { status=[engine renderOffline:VS_HOST_AUDIO_RENDER_MAX_FRAMES+1 toBuffer:big error:&error]; }
      @catch (NSException *thrown) { exception=thrown.name?thrown.name:@"exception"; }
      steps[@"oversize"]=@(ms(t));
      BOOL refused=exception!=nil || status!=AVAudioEngineManualRenderingStatusSuccess;
      facts[@"oversize"]=@{@"frames":@(VS_HOST_AUDIO_RENDER_MAX_FRAMES+1),@"refused":flag(refused),@"status":@(status),
          @"error":errorCode(error),@"exception":exception?exception:(id)NSNull.null,@"frame_length":@(big.frameLength)};
      check(refused,@"audio_control"); }
    [engine stop]; [engine detachNode:source]; engine=nil;
    stage(@"probe_unstarted");
    { AVAudioSourceNode *idle=probeNode(format,&unstartedState);
      AVAudioEngine *second=idle?offlineEngine(format,idle,steps,errors,@"unstarted_",NO):nil;
      NSError *error=nil; NSString *exception=nil; NSInteger status=-1000; t=uptime();
      if (second) {
          AVAudioPCMBuffer *small=[[AVAudioPCMBuffer alloc] initWithPCMFormat:second.manualRenderingFormat frameCapacity:8];
          @try { status=[second renderOffline:8 toBuffer:small error:&error]; }
          @catch (NSException *thrown) { exception=thrown.name?thrown.name:@"exception"; }
          [second detachNode:idle];
      }
      steps[@"unstarted"]=@(ms(t));
      BOOL refused=second && (exception!=nil || status!=AVAudioEngineManualRenderingStatusSuccess);
      facts[@"unstarted"]=@{@"refused":flag(refused),@"status":@(status),@"error":errorCode(error),
          @"exception":exception?exception:(id)NSNull.null,@"block_calls":@(unstartedState.calls)};
      check(refused,@"audio_control"); }
    facts[@"wall_ms"]=@(ms(wall));
    return [failure isEqual:@"none"];
}

/* ---- main: the production host on the Phase 17 schedule ---- */
static NSString *hostFailure(VSAppKitHost *host) {
    NSString *f=host.audioFailure;
    if ([f isEqual:@"audio_render_failed"] || [f isEqual:@"audio_drain_stalled"] || [f isEqual:@"audio_engine_unavailable"]) return f;
    if ([f isEqual:@"audio_setup_refused"]) return @"audio_engine_unavailable";
    return @"guest_time_or_fault";
}
static VSAppKitHost *openHost(NSData *image, vs_profile_id profile, NSUInteger ring, NSUInteger extra, NSUInteger capture) {
    VSAppKitHost *host=[[VSAppKitHost alloc] initWithImage:image policy:(VSHostPolicy){1.0/1000,1,YES} profile:profile background:YES];
    if (!check(host!=nil,@"host_open")) return nil;
    host.stopAtTick=0;
    if (ring) host.audioRingFrames=ring;
    host.audioExtraPull=extra; host.audioCaptureLimit=capture;
    if (![host openBackground]) {
        check(NO,profile==VS_PROFILE_DIRECT_LOAD_AUDIO && host.audioFailure?hostFailure(host):@"host_open");
        [host close]; return nil;
    }
    if (!safe(host,@"open")) { [host close]; return nil; }
    return host;
}
/* One boundary at a time with its own bound (research B3; no whole-run deadline). */
static BOOL stepTo(VSAppKitHost *host, uint64_t end, NSTimeInterval budget) {
    host.stopAtTick=end;
    NSTimeInterval deadline=uptime()+budget;
    while (host.tick<end && !host.faulted && uptime()<deadline) {
        @autoreleasepool {
            [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.001]];
            if (!safe(host,@"pump")) return NO;
        }
    }
    if (host.faulted) return check(NO,hostFailure(host));
    return check(host.tick==end,@"guest_time_or_fault");
}
static BOOL closeHost(VSAppKitHost *host) {
    callbacks+=host.timerCallbacks; [host close];
    return check(host.closed && !host.instance && !host.timerActive,@"host_open") && safe(nil,@"close");
}
static uint64_t u64(NSDictionary *d, NSString *key) { return [d[key] unsignedLongLongValue]; }
static NSString *sha256(const void *bytes, size_t length) {
    unsigned char digest[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(bytes,(CC_LONG)length,digest);
    NSMutableString *hex=[NSMutableString string];
    for (unsigned i=0;i<CC_SHA256_DIGEST_LENGTH;i++) [hex appendFormat:@"%02x",digest[i]];
    return hex;
}
static NSDictionary *controlRun(NSData *image, NSUInteger ring, NSUInteger extra, uint64_t ticks, NSString *name) {
    stage(name);
    VSAppKitHost *host=openHost(image,VS_PROFILE_DIRECT_LOAD_AUDIO,ring,extra,0);
    if (!host) return @{@"opened":@NO};
    BOOL reached=stepTo(host,ticks,1.0);
    NSDictionary *c=host.audioCounters; NSUInteger cb=host.timerCallbacks; NSString *mode=host.audioMode;
    BOOL closed=closeHost(host);
    return @{@"opened":@YES,@"reached":flag(reached),@"closed":flag(closed),@"ring_frames":@(ring?ring:VS_HOST_AUDIO_RING_FRAMES),
        @"extra_pull":@(extra),@"ticks":@(ticks),@"timer_callbacks":@(cb),@"audio_mode":mode,@"audio":c};
}
static BOOL runMain(NSData *image, uint64_t start, uint64_t step, uint64_t end, const uint32_t buttons[16]) {
    stage(@"main_open");
    VSAppKitHost *host=openHost(image,VS_PROFILE_DIRECT_LOAD_AUDIO,0,0,SMOKE_CAPTURE_BYTES);
    if (!host) return NO;
    record[@"audio_mode"]=host.audioMode;
    /* Input order (first N-a run): the core holds VS_SHARED_INPUT_CAPACITY (16)
       pending events and the host's first pace: admits its own {tick 0, buttons 0}
       (reloadImage clears input), so pre-scheduling all 16 here made that 17th
       admission fail. The host's event equals the reset state and is consumed at
       tick 0; the host therefore runs to boundary 0 (the schedule start, > 0, with
       no schedule event before it) and only then are the 16 events admitted, at
       their exact Phase 17 timestamps, the first at the current tick. Headless
       replica: host_audio_sink_contract case host_input_order. */
    vs_input_event events[16];
    for (unsigned k=0;k<16;k++) { events[k].timestamp=start+(uint64_t)k*step; events[k].buttons=buttons[k]; }
    BOOL ok=YES;
    NSMutableArray *boundaries=[NSMutableArray array];
    for (unsigned k=0;ok && k<=16;k++) {
        uint64_t boundary=k<16?start+(uint64_t)k*step:end;
        stage([NSString stringWithFormat:@"main_boundary_%u",k]);
        NSTimeInterval t=uptime();
        ok=stepTo(host,boundary,k==0?2.0:1.0);
        [boundaries addObject:@{@"tick":@(host.tick),@"ms":@(ms(t)),@"produced":host.audioCounters[@"produced"]?host.audioCounters[@"produced"]:@0}];
        if (ok && k==0) {
            NSArray *before=host.admittedEvents;
            vs_status admitted=vs_instance_schedule_input(host.instance,events,16);
            record[@"input_admission"]=@{@"tick":@(host.tick),@"status":@(admitted),@"events":@16,
                @"host_events_before":before?before:@[]};
            ok=check(admitted==VS_OK,@"guest_time_or_fault");
        }
    }
    record[@"host_events"]=host.admittedEvents?host.admittedEvents:@[];
    NSDictionary *audio=host.audioCounters;
    record[@"audio"]=audio; record[@"boundaries"]=boundaries; record[@"ticks"]=@(host.tick);
    record[@"status_text"]=host.statusText; record[@"audio_failure"]=host.audioFailure?host.audioFailure:(id)NSNull.null;
    record[@"host_timer_callbacks"]=@(host.timerCallbacks);
    NSString *scope5=host.scopeText?host.scopeText:@"", *mode5=host.audioMode;
    NSData *pulled=host.audioPulledPCM, *enginePCM=host.audioEnginePCM;
    ok=closeHost(host) && ok;
    if ([failure isEqual:@"background_safety"]) return NO;
    /* Identities (D-03): every frame count is exact. */
    uint64_t frames=end/VS_AUDIO_TICKS_PER_FRAME, produced=u64(audio,@"produced");
    check(produced==u64(audio,@"enqueued")+u64(audio,@"overrun_frames") && produced==u64(audio,@"pulled") &&
        u64(audio,@"overrun_frames")==0 && u64(audio,@"underrun_frames")==0 && u64(audio,@"core_not_ready")==0 &&
        u64(audio,@"pending")==0 && u64(audio,@"engine_frames")==produced && u64(audio,@"engine_sample_time")==produced &&
        u64(audio,@"source_frames")==produced && produced==frames && u64(audio,@"core_next_frame_id")==frames,
        @"audio_counter_identity");
    /* Test-owned reference instance on a regular 4096-tick partition (D-03). */
    stage(@"main_reference");
    const uint64_t cap=SMOKE_CAPTURE_BYTES/4u;
    int16_t *reference=calloc(2u*cap,sizeof *reference);
    vs_audio_reference_stats stats={0,0,0};
    NSTimeInterval t=uptime();
    vs_status rs=reference?vs_audio_reference_run(image.bytes,image.length,start,step,end,buttons,reference,cap,&stats):VS_LIMIT_EXCEEDED;
    record[@"reference"]=@{@"status":@(rs),@"frames":@(stats.frames),@"nonzero_frames":@(stats.nonzero_frames),
        @"peak":@(stats.peak),@"bytes":@(stats.frames*4u),
        @"sha256":rs==VS_OK?sha256(reference,(size_t)stats.frames*4u):@"",@"ms":@(ms(t))};
    BOOL same=rs==VS_OK && pulled.length==stats.frames*4u && memcmp(pulled.bytes,reference,pulled.length)==0;
    int64_t firstMismatch=-1;
    if (rs==VS_OK && !same) {
        const int16_t *p=pulled.bytes; uint64_t n=MIN((uint64_t)pulled.length/4u,stats.frames);
        for (uint64_t k=0;k<n && firstMismatch<0;k++) if (p[2u*k]!=reference[2u*k] || p[2u*k+1u]!=reference[2u*k+1u]) firstMismatch=(int64_t)k;
        if (firstMismatch<0) firstMismatch=(int64_t)n;
    }
    free(reference);
    check(rs==VS_OK && stats.frames==produced,@"audio_counter_identity");
    check(same,@"audio_digest_mismatch");
    /* Engine output after its measured leading offset vs pulled: recorded; the runner bounds it with the probe. */
    uint64_t offset=0, mismatches=0; uint32_t maxError=0;
    uint64_t engineFrames=enginePCM.length/4u, pulledFrames=pulled.length/4u;
    if (engineFrames==pulledFrames && pulledFrames>0)
        bestOffset(enginePCM.bytes,pulled.bytes,pulledFrames,16,&offset,&maxError,&mismatches);
    record[@"capture"]=@{@"pulled_bytes":@(pulled.length),@"pulled_sha256":sha256(pulled.bytes,pulled.length),
        @"pulled_equals_reference":flag(same),@"first_mismatch_frame":@(firstMismatch),@"engine_bytes":@(enginePCM.length),
        @"engine_offset":@(offset),@"engine_max_error_lsb":@(maxError),@"engine_mismatch_frames":@(mismatches),
        @"engine_frames_equal_pulled":flag(engineFrames==pulledFrames)};
    check(engineFrames==pulledFrames && engineFrames==produced,@"audio_counter_identity");
    /* Counter controls on fresh hosts (D-03): the counters must move. */
    NSDictionary *under=controlRun(image,0,16,65536,@"control_underrun");
    if ([failure isEqual:@"background_safety"]) return NO;
    NSDictionary *over=controlRun(image,64,0,131072,@"control_overrun");
    if ([failure isEqual:@"background_safety"]) return NO;
    NSDictionary *u=under[@"audio"], *o=over[@"audio"];
    BOOL underMoved=[under[@"reached"] boolValue] && u64(u,@"underrun_frames")>0 && u64(u,@"underrun_events")>0 &&
        u64(u,@"source_frames")==u64(u,@"pulled")+u64(u,@"underrun_frames");
    BOOL overMoved=[over[@"reached"] boolValue] && u64(o,@"overrun_frames")>0 &&
        u64(o,@"produced")==u64(o,@"enqueued")+u64(o,@"overrun_frames") &&
        u64(o,@"enqueued")==u64(o,@"pulled")+u64(o,@"pending");
    record[@"controls"]=@{@"underrun":under,@"overrun":over,@"underrun_moved":flag(underMoved),@"overrun_moved":flag(overMoved)};
    check(underMoved && overMoved,@"audio_counter_identity");
    /* Profile 3/4 scope text at runtime (correction 3): byte-identical, no engine. */
    stage(@"control_scope");
    NSMutableDictionary *scopes=[NSMutableDictionary dictionaryWithObject:scope5 forKey:@"5"];
    NSMutableDictionary *modes=[NSMutableDictionary dictionaryWithObject:mode5 forKey:@"5"];
    NSUInteger initsBefore=engineInits;
    const vs_profile_id silent[]={VS_PROFILE_DIRECT_LOAD,VS_PROFILE_DIRECT_LOAD_GRAPHICS};
    for (unsigned k=0;k<2;k++) {
        vs_profile_id p=silent[k];
        VSAppKitHost *other=openHost(image,p,0,0,0);
        if (!other) return NO;
        NSString *key=[NSString stringWithFormat:@"%d",(int)p];
        scopes[key]=other.scopeText?other.scopeText:@""; modes[key]=other.audioMode;
        record[[NSString stringWithFormat:@"audio_counters_profile_%d",(int)p]]=@(other.audioCounters.count);
        if (!closeHost(other)) return NO;
    }
    record[@"scope_texts"]=scopes; record[@"audio_modes"]=modes;
    record[@"engine_inits_profile34"]=@{@"before":@(initsBefore),@"after":@(engineInits)};
    check([scopes[@"3"] isEqual:scopes[@"4"]] && [scopes[@"3"] length]>0 && [modes[@"3"] isEqual:@"none"] &&
        [modes[@"4"] isEqual:@"none"] && engineInits==initsBefore && [mode5 isEqual:@"offline"] &&
        scope5.length>0 && ![scope5 isEqual:scopes[@"3"]],@"audio_scope_text");
    return ok && [failure isEqual:@"none"];
}
static BOOL parseU64List(const char *text, uint64_t *out, unsigned count) {
    const char *p=text;
    for (unsigned i=0;i<count;i++) {
        char *end=NULL;
        if (*p<'0' || *p>'9') return NO;
        unsigned long long v=strtoull(p,&end,10);
        if (end==p || v>UINT64_C(0xffffffffffff)) return NO;
        out[i]=v; p=end;
        if (i+1<count) { if (*p!=',') return NO; p++; }
    }
    return *p=='\0';
}

int main(int argc, char **argv) {
    @autoreleasepool {
        BOOL ok=NO; NSString *imagePath=nil; NSData *image=nil;
        uint64_t schedule[3]={0,0,0}, buttons64[16]={0}; BOOL haveSchedule=NO, haveButtons=NO;
        record=[NSMutableDictionary dictionary]; safety=[NSMutableArray array]; engineEvents=[NSMutableArray array];
        started=uptime();
        for (int i=1;i<argc;i++) {
            if (!strcmp(argv[i],"--control") && i+1<argc) control=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--image") && i+1<argc) imagePath=[NSString stringWithUTF8String:argv[++i]];
            else if (!strcmp(argv[i],"--schedule") && i+1<argc) haveSchedule=parseU64List(argv[++i],schedule,3);
            else if (!strcmp(argv[i],"--buttons") && i+1<argc) haveButtons=parseU64List(argv[++i],buttons64,16);
            else { failure=@"arguments"; goto done; }
        }
        if (![control isEqual:@"probe"] && ![control isEqual:@"main"]) { failure=@"arguments"; goto done; }
        /* Each control's own bound is one second below its runner deadline (probe 3 s, main 6 s). */
        alarm([control isEqual:@"probe"]?2:5);
        { struct sigaction action; memset(&action,0,sizeof action); action.sa_handler=onFatal; sigemptyset(&action.sa_mask);
          const int signals[]={SIGABRT,SIGALRM,SIGTRAP,SIGILL};
          for (unsigned k=0;k<sizeof signals/sizeof signals[0];k++) sigaction(signals[k],&action,NULL); }
        exchange(@selector(initWithContentRect:styleMask:backing:defer:),@selector(vs_initWithContentRect:styleMask:backing:defer:));
        exchange(@selector(orderWindow:relativeTo:),@selector(vs_orderWindow:relativeTo:));
        exchange(@selector(makeKeyWindow),@selector(vs_makeKeyWindow));
        exchange(@selector(makeKeyAndOrderFront:),@selector(vs_makeKeyAndOrderFront:));
        exchange(@selector(makeFirstResponder:),@selector(vs_makeFirstResponder:));
        swizzleEngine(@selector(init),@selector(vs_init));
        swizzleEngine(@selector(enableManualRenderingMode:format:maximumFrameCount:error:),
            @selector(vs_enableManualRenderingMode:format:maximumFrameCount:error:));
        swizzleEngine(@selector(startAndReturnError:),@selector(vs_startAndReturnError:));
        swizzleEngine(@selector(mainMixerNode),@selector(vs_mainMixerNode));
        swizzleEngine(@selector(outputNode),@selector(vs_outputNode));
        swizzleEngine(@selector(inputNode),@selector(vs_inputNode));
        { NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
          [center addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; activeNotifications++; }];
          [center addObserverForName:NSWindowDidBecomeKeyNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; keyNotifications++; }];
          [center addObserverForName:NSWindowDidBecomeMainNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; mainNotifications++; }];
          [center addObserverForName:AVAudioEngineConfigurationChangeNotification object:nil queue:nil usingBlock:^(NSNotification *note) { (void)note; configChanges++; }];
        }
        /* D-14: the actual Prohibited/inactive/windowless postcondition comes
           before any host or engine exists; without it nothing is created. */
        [VSBackgroundApplication sharedApplication];
        policyBefore=NSApp.activationPolicy;
        policyRequestReturned=[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
        policyAfter=NSApp.activationPolicy;
        if (!check(policyAfter==NSApplicationActivationPolicyProhibited && !NSApp.active && NSApp.windows.count==0,
                   @"background_policy_unavailable")) goto done;
        if (!safe(nil,@"before_engine")) goto done;
        stage(@"start");
        if ([control isEqual:@"probe"]) {
            NSMutableDictionary *facts=[NSMutableDictionary dictionary];
            record[@"probe"]=facts;
            ok=probe(facts);
        } else {
            uint32_t buttons[16];
            /* start > 0: the host's own tick-0 input is consumed before the schedule is admitted. */
            if (!check(haveSchedule && haveButtons && imagePath && schedule[0]>0 && schedule[1]>0 && schedule[2]%VS_AUDIO_TICKS_PER_FRAME==0 &&
                       schedule[2]>=schedule[0]+15*schedule[1] && schedule[2]/VS_AUDIO_TICKS_PER_FRAME<=SMOKE_CAPTURE_BYTES/4u,
                       @"arguments")) goto done;
            for (unsigned k=0;k<16;k++) {
                if (!check(buttons64[k]<=UINT32_MAX,@"arguments")) goto done;
                buttons[k]=(uint32_t)buttons64[k];
            }
            NSString *error=nil; image=VSReadImage(imagePath,&error);
            if (!check(image!=nil,@"image_admission")) goto done;
            record[@"schedule"]=@{@"start":@(schedule[0]),@"step":@(schedule[1]),@"end":@(schedule[2])};
            ok=runMain(image,schedule[0],schedule[1],schedule[2],buttons);
        }
        ok=safe(nil,@"end") && ok && [failure isEqual:@"none"];
done:;
        abortLength=0;
        [record addEntriesFromDictionary:@{@"schema_version":@1,@"component":@"appkit-audio",@"control":control,
            @"status":ok?@"pass":@"fail",@"detail":failure,@"policy":policyRecord(),@"counters":counters(),
            @"engine":engineRecord(),@"safety":safety,@"timer_callbacks":@(callbacks),
            @"elapsed_seconds":@(uptime()-started)}];
        NSData *json=[NSJSONSerialization dataWithJSONObject:record options:0 error:NULL];
        puts(json?[[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding].UTF8String:"{}");
        fflush(stdout);
        return ok?0:1;
    }
}
