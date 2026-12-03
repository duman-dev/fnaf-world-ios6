// Host.m - iOS platform layer: GLES2 batch renderer, CoreText text, AVAudioPlayer audio, file IO.
#import "Host.h"
#import "PakStore.h"
#import <QuartzCore/QuartzCore.h>
#import <OpenGLES/ES2/gl.h>
#import <OpenGLES/ES2/glext.h>
#import <CoreText/CoreText.h>
#import <CoreGraphics/CoreGraphics.h>
#import <AVFoundation/AVFoundation.h>

#define GW 800.0f
#define GH 480.0f
#define MAXQUADS 1500

typedef struct { float x, y, u, v; uint8_t r, g, b, a; } Vtx;

static const char *kVS =
    "attribute vec2 aPos; attribute vec2 aUV; attribute vec4 aCol; uniform vec4 uXf; varying mediump vec2 vUV; varying lowp vec4 vCol;"
    "void main(){ vUV=aUV; vCol=aCol; gl_Position=vec4(aPos.x*uXf.x+uXf.z, aPos.y*uXf.y+uXf.w, 0.0, 1.0);}";
static const char *kFS =
    "precision mediump float; varying mediump vec2 vUV; varying lowp vec4 vCol; uniform sampler2D uTex;"
    "void main(){ gl_FragColor = texture2D(uTex, vUV) * vCol; }";

@interface FWHost ()
- (int)prefetchImage:(int)h;
- (void)drawImage:(const DrawImg *)d;
- (void)fillRectX:(float)x y:(float)y w:(float)w h:(float)h rgb:(uint32_t)rgb alpha:(float)a;
- (void)drawText:(const char *)t x:(float)x y:(float)y w:(float)w h:(float)h font:(const FontDef *)f rgb:(uint32_t)rgb flags:(int)flags alpha:(float)alpha;
- (void)playSound:(int)handle channel:(int)ch loops:(int)loops volume:(int)vol;
- (void)stopChannel:(int)ch; - (void)stopHandle:(int)h; - (void)stopAll;
- (void)pauseChannel:(int)ch pause:(int)pause; - (void)setChannel:(int)ch volume:(int)v; - (void)setMainVolume:(int)v;
- (int)channelPlaying:(int)ch; - (int)channelPaused:(int)ch;
- (void)loadFonts; - (void)dropTextCache; - (void)flush;
@end

static GLuint compileShader(GLenum t, const char *s) { GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &s, NULL); glCompileShader(sh); return sh; }

typedef struct { uint64_t key; GLuint tex; int w, h; uint32_t last; } TextEntry;

static FWHost *gHost;                       // C callbacks need access
static ImgInfo *gInfo; static int gInfoN;

@implementation FWHost {
    EAGLContext *_ctx; CAEAGLLayer *_layer;
    GLuint _fbo, _rbo, _prog, _white, _ibo;
    GLint _uXf, _aPos, _aUV, _aCol;
    int _pw, _ph; float _scale, _sx, _sy, _ox, _oy; int _vx, _vy, _vw, _vh;   // playfield rectangle inside the backbuffer (letterbox on 4:3 screens)
    PakStore *_pak; float _pscale;
    Vtx _vb[MAXQUADS * 4]; int _nq; GLuint _curTex; int _curAdd;
    uint32_t _frame;
    // text
    TextEntry _text[96]; int _nText; size_t _textBytes;
    NSMutableDictionary *_fontCache; CGFontRef _ttf[4]; NSMutableDictionary *_ttfByName;
    // audio
    NSMutableArray *_chan;                   // AVAudioPlayer or NSNull per channel
    NSMutableArray *_pool; NSMutableDictionary *_handleOfPlayer;
    NSMutableDictionary *_pathCache; NSMutableDictionary *_idle; int _idleCount;   // sound path cache + reusable AVAudioPlayers (creating one per shot hitches on old devices)
    float _mainVol; float _chanVol[64]; BOOL _audioPaused;
    Host _h;
}
@synthesize context = _ctx;

// ---------------------------------------------------------------- C callbacks
static int cb_prefetch(int h) { return [gHost prefetchImage:h]; }
static ImgInfo *cb_img_info(int h) { return (h >= 0 && h < gInfoN) ? &gInfo[h] : NULL; }
static void cb_draw_image(const DrawImg *d) { [gHost drawImage:d]; }
static void cb_fill_rect(float x, float y, float w, float h, uint32_t rgb, float a) { [gHost fillRectX:x y:y w:w h:h rgb:rgb alpha:a]; }
static void cb_draw_text(const char *t, float x, float y, float w, float h, const FontDef *f, uint32_t rgb, int flags, float a) { [gHost drawText:t x:x y:y w:w h:h font:f rgb:rgb flags:flags alpha:a]; }
static void cb_play(int handle, int ch, int loops, int vol) { [gHost playSound:handle channel:ch loops:loops volume:vol]; }
static void cb_stop_channel(int ch) { [gHost stopChannel:ch]; }
static void cb_stop_all(void) { [gHost stopAll]; }
static void cb_pause_channel(int ch, int p) { [gHost pauseChannel:ch pause:p]; }
static void cb_set_vol(int ch, int v) { [gHost setChannel:ch volume:v]; }
static int cb_playing(int ch) { return [gHost channelPlaying:ch]; }
static int cb_paused(int ch) { return [gHost channelPaused:ch]; }
static void cb_main_vol(int v) { [gHost setMainVolume:v]; }
static uint32_t cb_ticks(void) { return (uint32_t)(CACurrentMediaTime() * 1000.0); }
static NSString *docPath(const char *name) { NSString *d = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) objectAtIndex:0]; return [d stringByAppendingPathComponent:[NSString stringWithUTF8String:name]]; }
static int cb_read_file(const char *name, uint8_t **data, size_t *n) {
    NSData *d = [NSData dataWithContentsOfFile:docPath(name)]; if (!d) return -1;
    *data = malloc(d.length); memcpy(*data, d.bytes, d.length); *n = d.length; return 0;
}
static int cb_read_asset(const char *name, uint8_t **data, size_t *n) {
    NSString *path = [[NSBundle mainBundle] pathForResource:[NSString stringWithUTF8String:name] ofType:nil]; if (!path) return -1;
    NSData *d = [NSData dataWithContentsOfFile:path]; if (!d) return -1;
    *data = malloc(d.length); memcpy(*data, d.bytes, d.length); *n = d.length; return 0;
}
static int cb_write_file(const char *name, const uint8_t *data, size_t n) { return [[NSData dataWithBytes:data length:n] writeToFile:docPath(name) atomically:YES] ? 0 : -1; }

- (Host *)cHost { return &_h; }

- (instancetype)initWithView:(UIView *)view {
    if ((self = [super init])) {
        gHost = self;
        _layer = (CAEAGLLayer *)view.layer;
        _ctx = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES2];
        [EAGLContext setCurrentContext:_ctx];
        _prog = glCreateProgram();
        glAttachShader(_prog, compileShader(GL_VERTEX_SHADER, kVS)); glAttachShader(_prog, compileShader(GL_FRAGMENT_SHADER, kFS));
        glBindAttribLocation(_prog, 0, "aPos"); glBindAttribLocation(_prog, 1, "aUV"); glBindAttribLocation(_prog, 2, "aCol");
        glLinkProgram(_prog); _uXf = glGetUniformLocation(_prog, "uXf");
        uint8_t px[4] = { 255, 255, 255, 255 };
        glGenTextures(1, &_white); glBindTexture(GL_TEXTURE_2D, _white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        // index buffer for quads
        static uint16_t idx[MAXQUADS * 6];
        for (int i = 0; i < MAXQUADS; i++) { uint16_t b = (uint16_t)(i * 4); idx[i*6+0] = b; idx[i*6+1] = b+1; idx[i*6+2] = b+2; idx[i*6+3] = b+2; idx[i*6+4] = b+1; idx[i*6+5] = b+3; }
        glGenBuffers(1, &_ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof idx, idx, GL_STATIC_DRAW);
        glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND);
        // assets
        NSString *pakPath = [[NSBundle mainBundle] pathForResource:@"assets" ofType:@"pak"];
        _pak = [[PakStore alloc] initWithPath:pakPath];
        NSData *inf = [NSData dataWithContentsOfFile:[[NSBundle mainBundle] pathForResource:@"images" ofType:@"inf"] options:NSDataReadingMappedAlways error:nil];
        [inf retain];
        gInfoN = *(const uint32_t *)inf.bytes; gInfo = (ImgInfo *)((const uint8_t *)inf.bytes + 4);
        _pscale = _pak.scale;
        _fontCache = [[NSMutableDictionary alloc] init]; _ttfByName = [[NSMutableDictionary alloc] init];
        [self loadFonts];
        // audio
        _chan = [[NSMutableArray alloc] init]; for (int i = 0; i < 64; i++) [_chan addObject:[NSNull null]];
        _pool = [[NSMutableArray alloc] init]; _handleOfPlayer = [[NSMutableDictionary alloc] init];
        _pathCache = [[NSMutableDictionary alloc] init]; _idle = [[NSMutableDictionary alloc] init];
        _mainVol = 1.0f; for (int i = 0; i < 64; i++) _chanVol[i] = 1.0f;
        [[AVAudioSession sharedInstance] setCategory:AVAudioSessionCategoryPlayback error:nil];
        [[AVAudioSession sharedInstance] setActive:YES error:nil];
        // C host
        memset(&_h, 0, sizeof _h);
        _h.prefetch = cb_prefetch; _h.img_info = cb_img_info; _h.draw_image = cb_draw_image; _h.fill_rect = cb_fill_rect; _h.draw_text = cb_draw_text;
        _h.play_sound = cb_play; _h.stop_channel = cb_stop_channel; _h.stop_all_sounds = cb_stop_all; _h.pause_channel = cb_pause_channel;
        _h.set_channel_vol = cb_set_vol; _h.channel_playing = cb_playing; _h.channel_paused = cb_paused; _h.set_main_vol = cb_main_vol;
        _h.ticks_ms = cb_ticks; _h.read_file = cb_read_file; _h.read_asset = cb_read_asset; _h.write_file = cb_write_file;
    }
    return self;
}

// ---------------------------------------------------------------- GL framebuffer
- (void)setViewSize:(CGSize)px {
    [EAGLContext setCurrentContext:_ctx];
    if (_fbo) { glDeleteFramebuffers(1, &_fbo); glDeleteRenderbuffers(1, &_rbo); }
    glGenFramebuffers(1, &_fbo); glGenRenderbuffers(1, &_rbo);
    glBindFramebuffer(GL_FRAMEBUFFER, _fbo); glBindRenderbuffer(GL_RENDERBUFFER, _rbo);
    [_ctx renderbufferStorage:GL_RENDERBUFFER fromDrawable:_layer];
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, _rbo);
    GLint w, h; glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &w); glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &h);
    _pw = w; _ph = h;
    // 16:9-ish screens (iPod/iPhone): stretch to fill (5:3 game, ~7% off). Squarer screens (iPad 4:3): keep the aspect, black bars top and bottom.
    _vx = 0; _vy = 0; _vw = _pw; _vh = _ph;      // letterbox below applies to iPad ONLY: iPod/iPhone are never touched by it
    if (UI_USER_INTERFACE_IDIOM() == UIUserInterfaceIdiomPad && (float)_pw / _ph < 1.5f) { _vh = (int)(_pw * GH / GW + 0.5f); if (_vh > _ph) _vh = _ph; _vy = (_ph - _vh) / 2; }
    _sx = _vw / GW; _sy = _vh / GH; _scale = fmaxf(_sx, _sy); _ox = 0; _oy = 0;
}
- (CGPoint)gameFromView:(CGPoint)p {                      // p in view points; layer is rendered at contentScaleFactor
    CGFloat sc = _layer.contentsScale ?: 1.0f;
    float gx = (p.x * sc - _vx) / _sx, gy = (p.y * sc - _vy) / _sy;          // view y runs top-down, like _vy (symmetric bars)
    if (gy < 0) gy = 0; if (gy > GH - 1) gy = GH - 1;                      // a drag that slid into a bar sticks to the edge
    return CGPointMake(gx, gy);
}
- (BOOL)inPlayfield:(CGPoint)p {                          // view points; NO when the point is in a letterbox bar
    CGFloat sc = _layer.contentsScale ?: 1.0f; float y = p.y * sc;
    return y >= _vy && y < _vy + _vh;
}

- (void)beginFrame {
    [EAGLContext setCurrentContext:_ctx];
    if (!_fbo) return;
    [_pak beginFrame]; _frame++;
    glBindFramebuffer(GL_FRAMEBUFFER, _fbo);
    glViewport(0, 0, _pw, _ph);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    glViewport(_vx, _vy, _vw, _vh);
    glUseProgram(_prog);
    // game (x right, y down) -> NDC
    float sx = 2.0f / GW, sy = -2.0f / GH, ox = -1.0f, oy = 1.0f;
    glUniform4f(_uXf, sx, sy, ox, oy);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _ibo);
    glActiveTexture(GL_TEXTURE0);
    _nq = 0; _curTex = 0; _curAdd = 0;
}
- (void)flush {
    if (!_nq) return;
    glBindTexture(GL_TEXTURE_2D, _curTex);
    if (_curAdd) glBlendFunc(GL_ONE, GL_ONE); else glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vtx), &_vb[0].x);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vtx), &_vb[0].u);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vtx), &_vb[0].r);
    glDrawElements(GL_TRIANGLES, _nq * 6, GL_UNSIGNED_SHORT, 0);
    _nq = 0;
}
- (void)endFrame {
    if (!_fbo) return;
    [self flush];
    glBindRenderbuffer(GL_RENDERBUFFER, _rbo);
    [_ctx presentRenderbuffer:GL_RENDERBUFFER];
}
- (int)prefetchImage:(int)h { const PakEntry *e = (h >= 0 && h < 65536) ? [_pak entryForHandle:(uint16_t)h] : NULL; return e ? ([_pak prefetchEntry:e] ? 1 : 0) : 1; }
- (void)memoryWarning { [_idle removeAllObjects]; _idleCount = 0; [EAGLContext setCurrentContext:_ctx]; [_pak dropAll]; [self dropTextCache]; }

- (void)pushQuad:(const float *)p uv:(const float *)uv tex:(GLuint)tex add:(int)add r:(float)r g:(float)g b:(float)b a:(float)a {
    if (_nq && (tex != _curTex || add != _curAdd)) [self flush];
    if (_nq >= MAXQUADS) [self flush];
    _curTex = tex; _curAdd = add;
    uint8_t cr = (uint8_t)(fminf(r, 1) * 255), cg = (uint8_t)(fminf(g, 1) * 255), cb = (uint8_t)(fminf(b, 1) * 255), ca = (uint8_t)(fminf(a, 1) * 255);
    Vtx *v = &_vb[_nq * 4];
    for (int i = 0; i < 4; i++) { v[i].x = p[i*2]; v[i].y = p[i*2+1]; v[i].u = uv[i*2]; v[i].v = uv[i*2+1]; v[i].r = cr; v[i].g = cg; v[i].b = cb; v[i].a = ca; }
    _nq++;
}

- (void)drawImage:(const DrawImg *)d {
    const PakEntry *e = [_pak entryForHandle:(uint16_t)d->image];
    if (!e) return;
    ImgInfo *ii = cb_img_info(d->image); if (!ii) return;
    GLuint tex = [_pak textureForEntry:e]; if (!tex) return;
    float inv = 1.0f / _pscale;
    float cs = 1, sn = 0; if (d->angle != 0) { float a = d->angle * 0.01745329252f; cs = cosf(a); sn = sinf(a); }
    float lx0 = (e->ox * inv - ii->hx) * d->scaleX, ly0 = (e->oy * inv - ii->hy) * d->scaleY;
    float lx1 = lx0 + e->w * inv * d->scaleX, ly1 = ly0 + e->h * inv * d->scaleY;
    float xs[4] = { lx0, lx1, lx0, lx1 }, ys[4] = { ly0, ly0, ly1, ly1 }, p[8];
    for (int i = 0; i < 4; i++) { p[i*2] = xs[i] * cs + ys[i] * sn + d->x; p[i*2+1] = -xs[i] * sn + ys[i] * cs + d->y; }
    // cull against game window
    float minx = p[0], maxx = p[0], miny = p[1], maxy = p[1];
    for (int i = 1; i < 4; i++) { if (p[i*2] < minx) minx = p[i*2]; if (p[i*2] > maxx) maxx = p[i*2]; if (p[i*2+1] < miny) miny = p[i*2+1]; if (p[i*2+1] > maxy) maxy = p[i*2+1]; }
    if (maxx < 0 || maxy < 0 || minx > GW || miny > GH) return;
    static const float uv[8] = { 0, 0, 1, 0, 0, 1, 1, 1 };
    float a = d->alpha; float tr = ((d->tint >> 16) & 255) / 255.0f, tg = ((d->tint >> 8) & 255) / 255.0f, tb = (d->tint & 255) / 255.0f;
    [self pushQuad:p uv:uv tex:tex add:(d->ink == 9) r:tr * a g:tg * a b:tb * a a:a];
}
- (void)fillRectX:(float)x y:(float)y w:(float)w h:(float)h rgb:(uint32_t)rgb alpha:(float)a {
    float r = ((rgb >> 16) & 255) / 255.0f, g = ((rgb >> 8) & 255) / 255.0f, b = (rgb & 255) / 255.0f;
    float p[8] = { x, y, x + w, y, x, y + h, x + w, y + h }; static const float uv[8] = { 0, 0, 1, 0, 0, 1, 1, 1 };
    [self pushQuad:p uv:uv tex:_white add:0 r:r * a g:g * a b:b * a a:a];
}

// ---------------------------------------------------------------- text (CoreText -> cached white-on-clear textures)
- (void)loadFonts {
    NSArray *files = @[ @"lcd solid regular", @"ocr a extended", @"tahoma", @"times new roman" ];
    NSArray *families = @[ @"LCD Solid", @"OCR A Extended", @"Tahoma", @"Times New Roman" ];
    for (int i = 0; i < 4; i++) {
        NSString *p = [[NSBundle mainBundle] pathForResource:files[i] ofType:@"ttf"]; if (!p) continue;
        CGDataProviderRef prov = CGDataProviderCreateWithFilename([p fileSystemRepresentation]);
        if (!prov) continue; _ttf[i] = CGFontCreateWithDataProvider(prov); CGDataProviderRelease(prov);
        if (_ttf[i]) [_ttfByName setObject:[NSValue valueWithPointer:_ttf[i]] forKey:[families[i] lowercaseString]];
    }
}
- (CTFontRef)fontFor:(const FontDef *)f scale:(float)s {
    NSString *face = f && f->face ? [NSString stringWithUTF8String:f->face] : @"Helvetica";
    float size = (f ? f->height : 20) * 0.88f * s;
    NSString *key = [NSString stringWithFormat:@"%@|%d|%d", face, (int)(size * 10), f ? f->weight >= 600 : 0];
    NSValue *cached = [_fontCache objectForKey:key]; if (cached) return (CTFontRef)[cached pointerValue];
    NSValue *cg = [_ttfByName objectForKey:[face lowercaseString]];
    CTFontRef font;
    if (cg) font = CTFontCreateWithGraphicsFont((CGFontRef)[cg pointerValue], size, NULL, NULL);
    else font = CTFontCreateWithName((CFStringRef)(f && f->weight >= 600 ? @"Helvetica-Bold" : @"Helvetica"), size, NULL);
    [_fontCache setObject:[NSValue valueWithPointer:font] forKey:key];
    return font;
}
- (void)dropTextCache { for (int i = 0; i < _nText; i++) glDeleteTextures(1, &_text[i].tex); _nText = 0; _textBytes = 0; }

- (void)drawText:(const char *)t x:(float)x y:(float)y w:(float)w h:(float)h font:(const FontDef *)f rgb:(uint32_t)rgb flags:(int)flags alpha:(float)alpha {
    if (!t || !t[0] || w < 1 || h < 1) return;
    float s = _scale; int pw = (int)ceilf(w * s), ph = (int)ceilf(h * s);
    if (pw > 1024) pw = 1024; if (ph > 1024) ph = 1024;
    uint64_t key = 1469598103934665603ULL;
    for (const char *c = t; *c; c++) { key ^= (uint8_t)*c; key *= 1099511628211ULL; }
    key ^= (uint64_t)(f ? f->handle + 1 : 0) * 0x9E3779B97F4A7C15ULL; key ^= (uint64_t)(pw * 4099 + ph) * 0xC2B2AE3D27D4EB4FULL; key ^= (uint64_t)(flags & 0x3f) << 56; key ^= (uint64_t)(int)(s * 100);
    TextEntry *te = NULL;
    for (int i = 0; i < _nText; i++) if (_text[i].key == key) { te = &_text[i]; break; }
    if (!te) {
        if (_nText >= 96 || _textBytes > 6 * 1024 * 1024) { // evict oldest quarter
            for (int k = 0; k < 24 && _nText > 0; k++) { int o = 0; for (int i = 1; i < _nText; i++) if (_text[i].last < _text[o].last) o = i; glDeleteTextures(1, &_text[o].tex); _textBytes -= (size_t)_text[o].w * _text[o].h * 4; _text[o] = _text[--_nText]; }
        }
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        uint8_t *buf = calloc((size_t)pw * ph, 4);
        CGContextRef cg = CGBitmapContextCreate(buf, pw, ph, 8, pw * 4, cs, kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(cs);
        // bitmap rows are top-down in memory; CoreText draws y-up in the default context, so no flipping is needed
        CTFontRef font = [self fontFor:f scale:s];
        CTTextAlignment al = (flags & 1) ? kCTCenterTextAlignment : ((flags & 2) ? kCTRightTextAlignment : kCTLeftTextAlignment);
        CTLineBreakMode lb = (flags & 32) ? kCTLineBreakByClipping : kCTLineBreakByWordWrapping;
        CTParagraphStyleSetting ps[2] = { { kCTParagraphStyleSpecifierAlignment, sizeof al, &al }, { kCTParagraphStyleSpecifierLineBreakMode, sizeof lb, &lb } };
        CTParagraphStyleRef style = CTParagraphStyleCreate(ps, 2);
        CGColorSpaceRef wcs = CGColorSpaceCreateDeviceRGB(); CGFloat wc[4] = { 1, 1, 1, 1 }; CGColorRef white = CGColorCreate(wcs, wc); CGColorSpaceRelease(wcs);
        NSDictionary *attrs = @{ (id)kCTFontAttributeName: (id)font, (id)kCTParagraphStyleAttributeName: (id)style, (id)kCTForegroundColorAttributeName: (id)white };
        CFRelease(white);
        NSString *str = [NSString stringWithUTF8String:t]; if (!str) str = @"";
        NSAttributedString *as = [[[NSAttributedString alloc] initWithString:str attributes:attrs] autorelease];
        CTFramesetterRef fs = CTFramesetterCreateWithAttributedString((CFAttributedStringRef)as);
        CGSize sug = CTFramesetterSuggestFrameSizeWithConstraints(fs, CFRangeMake(0, 0), NULL, CGSizeMake(pw, ph * 4), NULL);
        float oy = 0; if (flags & 8) oy = ph - sug.height; else if (flags & 4) oy = (ph - sug.height) * 0.5f; if (oy < 0) oy = 0;
        CGMutablePathRef path = CGPathCreateMutable(); CGPathAddRect(path, NULL, CGRectMake(0, -oy, pw, ph));   // frame top sits oy below the bitmap top
        CTFrameRef frame = CTFramesetterCreateFrame(fs, CFRangeMake(0, 0), path, NULL);
        CGContextSetTextMatrix(cg, CGAffineTransformIdentity);
        CTFrameDraw(frame, cg);
        CFRelease(frame); CFRelease(path); CFRelease(fs); CFRelease(style); CGContextRelease(cg);
        GLuint tex; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, pw, ph, 0, GL_RGBA, GL_UNSIGNED_BYTE, buf);
        free(buf);
        te = &_text[_nText++]; te->key = key; te->tex = tex; te->w = pw; te->h = ph; _textBytes += (size_t)pw * ph * 4;
    }
    te->last = _frame;
    float r = ((rgb >> 16) & 255) / 255.0f, g = ((rgb >> 8) & 255) / 255.0f, b = (rgb & 255) / 255.0f;
    float p[8] = { x, y, x + pw / s, y, x, y + ph / s, x + pw / s, y + ph / s }; static const float uv[8] = { 0, 0, 1, 0, 0, 1, 1, 1 };
    [self pushQuad:p uv:uv tex:te->tex add:0 r:r * alpha g:g * alpha b:b * alpha a:alpha];
}

// ---------------------------------------------------------------- audio
- (NSString *)soundPath:(int)handle {
    NSNumber *key = [NSNumber numberWithInt:handle];
    id c = [_pathCache objectForKey:key]; if (c) return c == [NSNull null] ? nil : c;
    NSString *n = [NSString stringWithFormat:@"s%04d", handle];
    NSString *p = [[NSBundle mainBundle] pathForResource:n ofType:@"caf" inDirectory:@"audio"];
    if (!p) p = [[NSBundle mainBundle] pathForResource:n ofType:@"m4a" inDirectory:@"audio"];
    [_pathCache setObject:(p ? (id)p : (id)[NSNull null]) forKey:key];
    return p;
}
// take a ready player for this sound (reused when possible, otherwise created); autoreleased
- (AVAudioPlayer *)takePlayer:(int)handle {
    NSMutableArray *list = [_idle objectForKey:[NSNumber numberWithInt:handle]];
    if (list.count) { AVAudioPlayer *pl = [[list lastObject] retain]; [list removeLastObject]; _idleCount--; pl.currentTime = 0; return [pl autorelease]; }
    NSString *p = [self soundPath:handle]; if (!p) return nil;
    AVAudioPlayer *pl = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (!pl) return nil;
    [pl prepareToPlay];
    return [pl autorelease];
}
// stop a player and keep it around for reuse (small cap), forgetting its channel/pool slot
- (void)recycle:(AVAudioPlayer *)pl {
    NSValue *pk = [NSValue valueWithPointer:pl]; NSNumber *h = [[_handleOfPlayer objectForKey:pk] retain];
    [_handleOfPlayer removeObjectForKey:pk]; [pl stop];
    if (h && _idleCount < 24) {
        NSMutableArray *list = [_idle objectForKey:h]; if (!list) { list = [NSMutableArray array]; [_idle setObject:list forKey:h]; }
        if (list.count < 3 && pl.duration < 6.0) { pl.currentTime = 0; pl.numberOfLoops = 0; [list addObject:pl]; _idleCount++; }
    }
    [h release];
}
- (void)playSound:(int)handle channel:(int)ch loops:(int)loops volume:(int)vol {
    AVAudioPlayer *pl = [self takePlayer:handle]; if (!pl) return;
    pl.numberOfLoops = loops <= 0 ? -1 : loops - 1;
    float cv = (ch >= 0 && ch < 64) ? _chanVol[ch] : 1.0f;
    pl.volume = cv * _mainVol * (vol / 100.0f);
    [_handleOfPlayer setObject:[NSNumber numberWithInt:handle] forKey:[NSValue valueWithPointer:pl]];
    if (ch >= 0 && ch < 64) {
        id old = [[_chan objectAtIndex:ch] retain];                       // keep it alive until recycled (the array held the only reference)
        [_chan replaceObjectAtIndex:ch withObject:pl];
        if (old != [NSNull null]) [self recycle:(AVAudioPlayer *)old];
        [old release];
    } else {
        for (int i = (int)_pool.count - 1; i >= 0; i--) { AVAudioPlayer *o = [[_pool objectAtIndex:i] retain]; if (!o.playing) { [_pool removeObjectAtIndex:i]; [self recycle:o]; } [o release]; }
        while (_pool.count >= 10) { AVAudioPlayer *o = [[_pool objectAtIndex:0] retain]; [_pool removeObjectAtIndex:0]; [self recycle:o]; [o release]; }
        [_pool addObject:pl];
    }
    if (!_audioPaused) [pl play];
}
- (void)stopChannel:(int)ch {
    if (ch <= -1000) { int h = -1000 - ch; [self stopHandle:h]; return; }
    if (ch < 0 || ch >= 64) return;
    id o = [_chan objectAtIndex:ch]; if (o != [NSNull null]) { [o retain]; [_chan replaceObjectAtIndex:ch withObject:[NSNull null]]; [self recycle:(AVAudioPlayer *)o]; [o release]; }
}
- (void)stopHandle:(int)h {
    NSMutableArray *all = [NSMutableArray arrayWithArray:_pool];
    for (id o in _chan) if (o != [NSNull null]) [all addObject:o];
    for (AVAudioPlayer *p in all) { NSNumber *n = [_handleOfPlayer objectForKey:[NSValue valueWithPointer:p]]; if (n && [n intValue] == h) [p stop]; }
}
- (void)stopAll { for (int i = 0; i < 64; i++) [self stopChannel:i]; for (AVAudioPlayer *p in _pool) [p stop]; [_pool removeAllObjects]; }
- (void)pauseChannel:(int)ch pause:(int)pause {
    if (ch == -1) { for (id o in _chan) if (o != [NSNull null]) { if (pause) [(AVAudioPlayer *)o pause]; else [(AVAudioPlayer *)o play]; } return; }
    if (ch < 0 || ch >= 64) return;
    id o = [_chan objectAtIndex:ch]; if (o == [NSNull null]) return;
    if (pause) [(AVAudioPlayer *)o pause]; else [(AVAudioPlayer *)o play];
}
- (void)setChannel:(int)ch volume:(int)v {
    if (ch < 0 || ch >= 64) return; _chanVol[ch] = v / 100.0f;
    id o = [_chan objectAtIndex:ch]; if (o != [NSNull null]) ((AVAudioPlayer *)o).volume = _chanVol[ch] * _mainVol;
}
- (void)setMainVolume:(int)v { _mainVol = v / 100.0f; for (int i = 0; i < 64; i++) { id o = [_chan objectAtIndex:i]; if (o != [NSNull null]) ((AVAudioPlayer *)o).volume = _chanVol[i] * _mainVol; } }
- (int)channelPlaying:(int)ch {
    if (ch <= -1000) { int h = -1000 - ch; NSMutableArray *all = [NSMutableArray arrayWithArray:_pool]; for (id o in _chan) if (o != [NSNull null]) [all addObject:o];
        for (AVAudioPlayer *p in all) { NSNumber *n = [_handleOfPlayer objectForKey:[NSValue valueWithPointer:p]]; if (n && [n intValue] == h && p.playing) return 1; } return 0; }
    if (ch < 0 || ch >= 64) return 0; id o = [_chan objectAtIndex:ch]; return o != [NSNull null] && ((AVAudioPlayer *)o).playing;
}
- (int)channelPaused:(int)ch {
    if (ch < 0 || ch >= 64) return 0; id o = [_chan objectAtIndex:ch]; if (o == [NSNull null]) return 0;
    AVAudioPlayer *p = o; return !p.playing && p.currentTime > 0.0;
}
- (void)pauseAudio:(BOOL)pause {
    _audioPaused = pause;
    for (id o in _chan) if (o != [NSNull null]) { if (pause) [(AVAudioPlayer *)o pause]; else if (((AVAudioPlayer *)o).currentTime > 0 || 1) [(AVAudioPlayer *)o play]; }
}
@end

// PakStore access from category code (Host.m only needs these)
