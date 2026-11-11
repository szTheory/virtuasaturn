#ifndef VS_APPKIT_HOST_H
#define VS_APPKIT_HOST_H
#import <AppKit/AppKit.h>
#include <virtuasaturn/core.h>

/* Host policy only: none of these values denotes Saturn timing. */
typedef struct {
    NSTimeInterval interval;
    NSUInteger renderEvery;
    BOOL unevenChunks;
} VSHostPolicy;
NSData *VSReadImage(NSString *path, NSString **error);

@interface VSAppKitHost : NSObject <NSWindowDelegate>
@property(nonatomic, readonly) NSWindow *window;
@property(nonatomic, readonly) NSView *gameView;
@property(nonatomic, readonly) vs_instance *instance;
@property(nonatomic, readonly) uint64_t tick;
@property(nonatomic, readonly) uint32_t heldButtons;
@property(nonatomic, readonly) NSUInteger timerCallbacks;
@property(nonatomic, readonly) BOOL closed;
@property(nonatomic, readonly) BOOL faulted;
@property(nonatomic, readonly) BOOL timerActive;
@property(nonatomic, readonly) NSString *statusText;
@property(nonatomic, readonly) NSRect rasterRect;
@property(nonatomic, readonly) NSArray<NSDictionary *> *admittedEvents;
@property(nonatomic, readonly) vs_profile_id profile;
@property(nonatomic, readonly) BOOL background;
@property(nonatomic, readonly) vs_status frameStatus;
/* Finite external guest-time ceiling, used by software automation. Default UINT64_MAX. */
@property(nonatomic) uint64_t stopAtTick;
- (instancetype)initWithImage:(NSData *)image policy:(VSHostPolicy)policy;
- (instancetype)initWithImage:(NSData *)image policy:(VSHostPolicy)policy profile:(vs_profile_id)profile background:(BOOL)background;
- (BOOL)open;
- (BOOL)openBackground;
- (BOOL)reloadImage:(NSData *)image;
- (BOOL)refreshFrame;
- (BOOL)copyRawFrame:(uint8_t *)bytes capacity:(size_t)capacity info:(vs_video_frame_info *)info;
- (void)close;
@end
#endif
