// Host.h - iOS platform layer for the Fusion engine (OpenGL ES 2 renderer, CoreText text, AVAudioPlayer audio).
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
#include "fw_run.h"

@interface FWHost : NSObject
- (instancetype)initWithView:(UIView *)view;
- (Host *)cHost;
- (void)setViewSize:(CGSize)px;                   // drawable size in pixels
- (void)beginFrame;
- (void)endFrame;
- (BOOL)inPlayfield:(CGPoint)p;                      // NO inside a letterbox bar (touches there are ignored)
- (CGPoint)gameFromView:(CGPoint)p;               // view points -> game coordinates (800x480)
- (void)memoryWarning;
- (void)pauseAudio:(BOOL)pause;
@property (nonatomic, readonly) EAGLContext *context;
@end
