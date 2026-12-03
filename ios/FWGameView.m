// FWGameView.m - hosts the Fusion engine: CADisplayLink loop, touch input, lifecycle.
#import "FWGameView.h"
#import "Host.h"
#import <QuartzCore/QuartzCore.h>
#include "fw.h"
#include "fw_run.h"

@implementation FWGameView {
    FWHost *_host; Run *_run; Game *_game; NSData *_ccn;
    CADisplayLink *_link; CFTimeInterval _last; CGSize _lastSize;
    UITouch *_slots[5]; BOOL _ended; double _acc;
}
+ (Class)layerClass { return [CAEAGLLayer class]; }

- (instancetype)initWithFrame:(CGRect)f {
    if ((self = [super initWithFrame:f])) {
        self.multipleTouchEnabled = YES;
        self.opaque = YES;
        CGFloat native = [UIScreen mainScreen].scale;
        CGFloat want = 800.0f / MAX(f.size.width, f.size.height); if (want < 1.0f) want = 1.0f; if (want > native) want = native;
        self.contentScaleFactor = want;
        CAEAGLLayer *l = (CAEAGLLayer *)self.layer; l.opaque = YES;
        l.drawableProperties = @{ kEAGLDrawablePropertyRetainedBacking: @NO, kEAGLDrawablePropertyColorFormat: kEAGLColorFormatRGB565 };
        _host = [[FWHost alloc] initWithView:self];
        NSString *p = [[NSBundle mainBundle] pathForResource:@"game" ofType:@"ccn"];
        _ccn = [[NSData dataWithContentsOfFile:p options:NSDataReadingMappedAlways error:nil] retain];
        _game = fw_load(_ccn.bytes, _ccn.length);
        _run = run_create(_game, [_host cHost]);
        run_begin(_run, 0);
    }
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    CGSize s = self.bounds.size;
    if (!CGSizeEqualToSize(s, _lastSize)) { _lastSize = s; [_host setViewSize:s]; }
}
- (void)start {
    if (_link) return;
    _last = CACurrentMediaTime();
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
    _link.frameInterval = 2;                         // 30 fps
    [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    [_host pauseAudio:NO];
}
- (void)stop { [_link invalidate]; _link = nil; [_host pauseAudio:YES]; }
- (void)memoryWarning { [_host memoryWarning]; }

- (void)tick {
    CFTimeInterval now = CACurrentMediaTime(); double dt = (now - _last) * 1000.0; _last = now;
    if (dt > 100) dt = 100;
    // Fixed 33 ms logic step: the game's counters/loops/timers misbehave with variable steps (enemies lost all HP before arriving when frames took
    // 50-100 ms). On a slow frame the logic runs a second step to catch up (max 2); beyond that the game simply slows down.
    _acc += dt; if (_acc > 66) _acc = 66;
    int steps = 0;
    while (_acc >= 28.0 && steps < 2 && !_ended) { if (run_step(_run, 33) == -2) _ended = YES; _acc -= 33.0; if (_acc < 0) _acc = 0; steps++; }   // 28 ms tolerance absorbs vsync jitter
    [_host beginFrame];
    run_draw(_run);
    [_host endFrame];
}

- (int)slotFor:(UITouch *)t create:(BOOL)create {
    for (int i = 0; i < 5; i++) if (_slots[i] == t) return i;
    if (!create) return -1;
    for (int i = 0; i < 5; i++) if (!_slots[i]) { _slots[i] = t; return i; }
    return -1;
}
- (void)touch:(NSSet *)ts down:(int)down {
    for (UITouch *t in ts) {
        int s = [self slotFor:t create:(down == 1 || down == 2)]; if (s < 0) continue;
        CGPoint lp = [t locationInView:self];
        if (down == 1 && ![_host inPlayfield:lp]) { int k = [self slotFor:t create:NO]; if (k >= 0) _slots[k] = nil; continue; }   // new touch on a black bar: ignore
        CGPoint g = [_host gameFromView:lp];
        int isDown = (down == 3) ? 0 : 1;
        run_touch(_run, s, (int)g.x, (int)g.y, isDown);
        if (down == 3) _slots[s] = nil;
    }
}
- (void)touchesBegan:(NSSet *)t withEvent:(UIEvent *)e { [self touch:t down:1]; }
- (void)touchesMoved:(NSSet *)t withEvent:(UIEvent *)e { [self touch:t down:2]; }
- (void)touchesEnded:(NSSet *)t withEvent:(UIEvent *)e { [self touch:t down:3]; }
- (void)touchesCancelled:(NSSet *)t withEvent:(UIEvent *)e { [self touch:t down:3]; }
@end
