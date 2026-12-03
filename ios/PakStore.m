#import "PakStore.h"
#import <zlib.h>

#define MAX_LOADS_PER_FRAME 10  // CPU cap: never stall a frame decoding too many textures

typedef struct { GLuint tex; uint32_t bytes; uint32_t lastUse; } Slot;

@implementation PakStore {
    NSData *_map;
    const uint8_t *_base;
    const PakEntry *_index;
    const uint8_t *_data;
    uint32_t _count;
    uint16_t *_byHandle;     // handle -> index+1
    Slot *_slots;            // per index
    uint32_t _frame, _loadsThisFrame;
    size_t _used;
    uint8_t *_scratch; size_t _scratchCap;
}
@synthesize count = _count;
@synthesize scale = _scale;
@synthesize usedBytes = _used;

- (instancetype)initWithPath:(NSString *)path {
    if ((self = [super init])) {
        _map = [[NSData dataWithContentsOfFile:path options:NSDataReadingMappedAlways error:nil] retain];
        if (_map.length < 20 || memcmp(_map.bytes, "FW6P", 4) != 0) { [self release]; return nil; }
        _base = _map.bytes;
        uint32_t hdr[4]; memcpy(hdr, _base + 4, 16);   // version, count, scale*1000, indexOffset
        _count = hdr[1]; _scale = hdr[2] > 0 ? hdr[2] / 1000.0f : 0.6f;
        _index = (const PakEntry *)(_base + hdr[3]);
        _data = _base + hdr[3] + 32 * (size_t)_count;
        _byHandle = calloc(65536, sizeof(uint16_t));
        _slots = calloc(_count, sizeof(Slot));
        for (uint32_t i = 0; i < _count; i++) _byHandle[_index[i].handle] = (uint16_t)(i + 1);
        // 20% of physical RAM, clamped to 24..64 MB
        unsigned long long phys = [NSProcessInfo processInfo].physicalMemory;
        size_t b = (size_t)(phys / 5);
        _budgetBytes = b < (24u << 20) ? (24u << 20) : (b > (64u << 20) ? (64u << 20) : b);
    }
    return self;
}

- (void)dealloc { [_map release]; free(_byHandle); free(_slots); free(_scratch); [super dealloc]; }

- (const PakEntry *)entryAtIndex:(uint32_t)i { return i < _count ? &_index[i] : NULL; }
- (const PakEntry *)entryForHandle:(uint16_t)h { uint16_t k = _byHandle[h]; return k ? &_index[k - 1] : NULL; }
- (void)beginFrame { _frame++; _loadsThisFrame = 0; }

- (void)evictUntilFits:(size_t)need {
    while (_used + need > _budgetBytes) {
        int victim = -1; uint32_t oldest = _frame;
        for (uint32_t i = 0; i < _count; i++)
            if (_slots[i].tex && _slots[i].lastUse < oldest) { oldest = _slots[i].lastUse; victim = (int)i; }
        if (victim < 0) return;                       // everything is in use this frame
        glDeleteTextures(1, &_slots[victim].tex);
        _used -= _slots[victim].bytes;
        _slots[victim] = (Slot){0, 0, 0};
    }
}

- (GLuint)textureForEntry:(const PakEntry *)e {
    uint32_t i = (uint32_t)(e - _index);
    Slot *s = &_slots[i];
    if (s->tex) { s->lastUse = _frame; return s->tex; }
    if (_loadsThisFrame >= MAX_LOADS_PER_FRAME) return 0;
    _loadsThisFrame++;

    size_t raw = (size_t)e->w * e->h * 2;
    if (_scratchCap < raw) { free(_scratch); _scratch = malloc(raw); _scratchCap = raw; }
    uLongf out = raw;
    if (uncompress(_scratch, &out, _data + e->off, e->csize) != Z_OK || out != raw) return 0;

    [self evictUntilFits:raw];
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);            // rows are w*2 bytes, not 4-aligned
    glGenTextures(1, &s->tex);
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);   // no mipmaps (NPOT-safe)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, e->w, e->h, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, _scratch);
    s->bytes = (uint32_t)raw; s->lastUse = _frame; _used += raw;
    return s->tex;
}

- (BOOL)prefetchEntry:(const PakEntry *)e {
    uint32_t i = (uint32_t)(e - _index); Slot *s = &_slots[i];
    if (s->tex) { s->lastUse = _frame; return YES; }
    if (_loadsThisFrame >= 2) return NO;                      // leave the rest of the per-frame budget to on-demand loads
    return [self textureForEntry:e] != 0;
}

- (void)dropAll {
    for (uint32_t i = 0; i < _count; i++)
        if (_slots[i].tex) { glDeleteTextures(1, &_slots[i].tex); _slots[i] = (Slot){0, 0, 0}; }
    _used = 0;
    free(_scratch); _scratch = NULL; _scratchCap = 0;
}
@end
