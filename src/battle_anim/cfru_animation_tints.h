// OBJ palette effects use each imported PLTT16 texture's own original BGR555
// colors. A single VBlank callback uploads dirty palettes for the current move.
typedef struct CfruPaletteFrame {
    u16 colors[16];
    u32 address;
    u32 signature;
    BOOL initialized;
} CfruPaletteFrame;

typedef struct CfruTagTint {
    struct CfruTagTint *next;
    u16 tag, color;
    u8 strength;
} CfruTagTint;

typedef struct CfruParticlePalettes {
    CfruTagTint *tags;
    SysTask *vblank;
    u32 dirty[2]; // the compiler and the extended particle loader allow 64 frames
    CfruPaletteFrame frames[CFRU_MAX_PARTICLE_TEXTURES];
} CfruParticlePalettes;

static void CfruUploadTintedFrames(SysTask *task, void *param)
{
    CfruParticlePalettes *palettes = param;
    if (!(palettes->dirty[0] | palettes->dirty[1])) {
        return;
    }
    GX_BeginLoadTexPltt();
    for (int group = 0; group < 2; group++) {
        u32 dirty = palettes->dirty[group];
        for (int bit = 0; dirty; bit++, dirty >>= 1) {
            if (dirty & 1) {
                CfruPaletteFrame *frame = &palettes->frames[group * 32 + bit];
                DC_FlushRange(frame->colors, sizeof(frame->colors));
                GX_LoadTexPltt(frame->colors, frame->address, sizeof(frame->colors));
            }
        }
        palettes->dirty[group] = 0;
    }
    GX_EndLoadTexPltt();
}

static CfruTagTint *CfruFindTagTint(CfruParticlePalettes *palettes, u16 tag)
{
    for (CfruTagTint *entry = palettes->tags; entry != NULL; entry = entry->next) {
        if (entry->tag == tag) {
            return entry;
        }
    }
    return NULL;
}

static void CfruSetTagTint(BattleAnimSystem *system, u16 tag, int strength, int color)
{
    CfruParticlePalettes *palettes = system->cfruAnimTints;
    if (palettes == NULL) {
        palettes = Heap_Alloc(system->heapID, sizeof(*palettes));
        if (palettes == NULL) {
            return;
        }
        memset(palettes, 0, sizeof(*palettes));
        palettes->vblank = SysTask_ExecuteOnVBlank(CfruUploadTintedFrames, palettes, 6);
        system->cfruAnimTints = palettes;
    }
    CfruTagTint *entry = CfruFindTagTint(palettes, tag);
    if (entry == NULL) {
        entry = Heap_Alloc(system->heapID, sizeof(*entry));
        if (entry == NULL) {
            return;
        }
        entry->next = palettes->tags;
        palettes->tags = entry;
        entry->tag = tag;
    }
    entry->strength = strength;
    entry->color = color;
}

static void CfruTintParticle(BattleAnimSystem *system, SPLEmitter *emitter)
{
    CfruParticlePalettes *palettes = system->cfruAnimTints;
    if (palettes == NULL || emitter->particles.first == NULL) {
        return;
    }
    u16 tag = *(const u32 *)&emitter->resource->header->userData;
    CfruTagTint *tint = CfruFindTagTint(palettes, tag);
    if (tint == NULL) {
        return;
    }
    SPLManager *manager = system->context->particleSystems[0]->manager;
    for (SPLParticle *particle = emitter->particles.first; particle != NULL; particle = particle->next) {
        unsigned id = particle->texture;
        if (id >= manager->texCount || id >= CFRU_MAX_PARTICLE_TEXTURES) {
            continue;
        }
        SPLTexture *texture = &manager->textures[id];
        const SPLTextureResource *resource = texture->resource;
        if (resource->paletteSize != 16 * sizeof(u16)) {
            continue;
        }
        CfruPaletteFrame *frame = &palettes->frames[id];
        u32 signature = ((u32)tint->strength << 16) | tint->color;
        if (frame->initialized && frame->address == texture->palAddr && frame->signature == signature) {
            continue;
        }
        const u16 *original = (const u16 *)((const u8 *)resource + resource->paletteOffset);
        u16 colors[16];
        BlendPalette(original, colors, NELEMS(colors), tint->strength, tint->color);

        // A previous dirty palette for the same texture might already be queued.
        OSIntrMode previous = OS_DisableInterrupts();
        memcpy(frame->colors, colors, sizeof(colors));
        frame->address = texture->palAddr;
        frame->signature = signature;
        frame->initialized = TRUE;
        palettes->dirty[id >> 5] |= 1u << (id & 31);
        OS_RestoreInterrupts(previous);
    }
}

static void CfruFreeTagTints(BattleAnimSystem *system)
{
    CfruParticlePalettes *palettes = system->cfruAnimTints;
    if (palettes == NULL) {
        return;
    }
    // The bank is about to release its VRAM. Cancel pending uploads first.
    OSIntrMode previous = OS_DisableInterrupts();
    SysTask_Done(palettes->vblank);
    system->cfruAnimTints = NULL;
    OS_RestoreInterrupts(previous);
    CfruTagTint *entry = palettes->tags;
    while (entry != NULL) {
        CfruTagTint *next = entry->next;
        Heap_Free(entry);
        entry = next;
    }
    Heap_Free(palettes);
}
