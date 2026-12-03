// PakStore: random-access sprite pack with a strict RAM budget (LRU texture cache).
#import <Foundation/Foundation.h>
#import <OpenGLES/ES2/gl.h>

typedef struct __attribute__((packed)) {
    uint16_t handle, w, h;
    int16_t  ox, oy;        // trim offset inside the original image
    uint16_t ow, oh;        // original (scaled) size
    int16_t  hx, hy, ax, ay;// hotspot / action point
    uint32_t off, csize;    // zlib blob inside the pack
    uint16_t flags;
} PakEntry;                 // 32 bytes, matches tools/build_pak.py

@interface PakStore : NSObject
- (instancetype)initWithPath:(NSString *)path;
@property (nonatomic, readonly) uint32_t count;
@property (nonatomic, readonly) float scale;     // pak scale from header (0.6 full, lower for lite)
@property (nonatomic) size_t budgetBytes;
@property (nonatomic, readonly) size_t usedBytes;
- (const PakEntry *)entryAtIndex:(uint32_t)i;
- (const PakEntry *)entryForHandle:(uint16_t)handle;
- (void)beginFrame;                              // call once per frame
- (GLuint)textureForEntry:(const PakEntry *)e;   // 0 = not ready yet (per-frame load cap)
- (BOOL)prefetchEntry:(const PakEntry *)e;       // warm a texture ahead of use (own small per-frame budget); NO = retry next frame
- (void)dropAll;                                 // call on memory warning
@end
