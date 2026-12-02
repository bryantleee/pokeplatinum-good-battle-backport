// Each track animates one battler channel independently. After the opcode come
// flags, key count with repeat count, and pairs of (duration, signed X/Y).
// A zero-duration key sets an initial pose. Source affine matrices store the
// reciprocal of displayed size, so scale interpolation happens before inversion.
#include "cfru_animation_tints.h"

enum CfruMotionChannel {
    CFRU_MOTION_RESTORE,
    CFRU_MOTION_POSITION,
    CFRU_MOTION_SCALE,
    CFRU_MOTION_ROTATE,
    CFRU_MOTION_TINT,
    CFRU_MOTION_BACKGROUND,
    CFRU_MOTION_FLOOR = 8,
    CFRU_MOTION_TAG_TINT = 9,
    CFRU_MOTION_ALPHA = 10,
};

enum CfruMotionFlags {
    CFRU_MOTION_MIRROR_X = 1 << 8,
    CFRU_MOTION_MIRROR_Y = 1 << 9,
    CFRU_MOTION_ATTACKER_FACING = 1 << 10,
    CFRU_MOTION_RELATIVE = 1 << 11,
    CFRU_MOTION_X_ONLY = 1 << 12,
    CFRU_MOTION_Y_ONLY = 1 << 13,
    CFRU_MOTION_RESTORE_END = 1 << 14,
    CFRU_MOTION_ANCHOR_FEET = 1 << 15,
};

typedef struct CfruMotionTrack {
    BattleAnimSystem *system;
    PokemonSprite *sprite;
    const u32 *keys;
    u32 flags;
    u16 frame, index, keyCount, repeats;
    s16 fromX, fromY, relativeX, relativeY;
    u8 battler, channel;
    int facing;
} CfruMotionTrack;

static const enum PokemonSpriteAttribute sCfruMotionAttributes[] = {
    MON_SPRITE_X_CENTER, MON_SPRITE_Y_CENTER, MON_SPRITE_SCALE_X, MON_SPRITE_SCALE_Y,
    MON_SPRITE_Y_OFFSET, MON_SPRITE_ROTATION_Z, MON_SPRITE_Y_PIVOT
};

static void CfruTintBackground(BattleAnimSystem *system, u16 palettes, int fraction, int color)
{
    PaletteData *palette = BattleAnimSystem_GetPaletteData(system);
    if (palette == NULL || !palettes) {
        return;
    }

    PaletteData_BlendMulti(palette, PLTTBUF_MAIN_BG, palettes, fraction, color);
    // Request the main BG buffer's next normal VBlank transfer.
    palette->selectedFlag = 1;
    palette->fadedBuffers |= PLTTBUF_MAIN_BG_F;
}

// Source task StartSlidingBg is detached so waitforvisualfinish can proceed
// while the backdrop scrolls. Its argument-7 signal or final cleanup stops it.
typedef struct CfruBgScroll {
    BattleAnimSystem *system;
    SysTask *task;
    int baseX, baseY, stepX, stepY, x, y, signal;
} CfruBgScroll;

static void CfruScrollTick(SysTask *task, void *param)
{
    CfruBgScroll *scroll = param;
    scroll->x += scroll->stepX;
    scroll->y += scroll->stepY;
    Bg_ScheduleScroll(scroll->system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_X, scroll->baseX + (scroll->x >> 8));
    Bg_ScheduleScroll(scroll->system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_Y, scroll->baseY + (scroll->y >> 8));
}

static void CfruStopScroll(BattleAnimSystem *system)
{
    CfruBgScroll *scroll = system->cfruAnimScroll;
    if (scroll != NULL) {
        Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_X, scroll->baseX);
        Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_Y, scroll->baseY);
        if (scroll->task != NULL) {
            SysTask_Done(scroll->task);
        }
        Heap_Free(scroll);
        system->cfruAnimScroll = NULL;
    }
}

enum CfruAnimExtras {
    CFRU_EXTRA_REFRESH = 1,
    CFRU_EXTRA_FACE = 2,
    CFRU_EXTRA_EXTRASENSORY = 4,
    CFRU_EXTRA_HIDE_SIGNAL = 8,
    CFRU_EXTRA_HIDDEN_BEFORE = 16,
};

#define CFRU_ANIM_END 0xffffffff

// These are stock Platinum animation commands. Run setup and teardown without
// replacing the imported program or blocking its overlapping sound and sprites.
static void CfruStockCommands(BattleAnimSystem *system, const u32 *commands)
{
    u32 *saved = system->scriptPtr;
    system->scriptPtr = (u32 *)commands;
    while (*system->scriptPtr != CFRU_ANIM_END) {
        BattleAnimScriptCmd execute = BattleAnimSystem_GetScriptCmd(*system->scriptPtr);
        execute(system);
    }
    system->scriptPtr = saved;
}

static void CfruReleaseSignalHide(BattleAnimSystem *system)
{
    if (system->cfruAnimExtras & CFRU_EXTRA_HIDE_SIGNAL) {
        PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, system->context->attacker);
        if (sprite != NULL) {
            PokemonSprite_SetAttribute(sprite, MON_SPRITE_HIDE, !!(system->cfruAnimExtras & CFRU_EXTRA_HIDDEN_BEFORE));
        }
        system->cfruAnimExtras &= ~(CFRU_EXTRA_HIDE_SIGNAL | CFRU_EXTRA_HIDDEN_BEFORE);
    }
}

static void CfruExtraVisual(BattleAnimSystem *system, int action, int argument)
{
    // Scary Face's char/palette/cell/animation are all stock resource 8.
    static const u32 eyes[] = {
        73, 2, 1, 1, 1, 1, 1, 0, 0,
        74, 2, 8, 75, 2, 8, 1, 76, 2, 8, 77, 2, 8,
        78, 2, SPRITE_FUNC_SCARY_FACE, 8, 8, 8, 8, 0, 0, 0, CFRU_ANIM_END
    };
    static const u32 refreshLoad[] = { 51, 1, 304, CFRU_ANIM_END };
    static const u32 refreshEmit[] = {
        46, 1, 1, EMITTER_CB_SET_POS_TO_ATTACKER, 46, 1, 0, EMITTER_CB_SET_POS_TO_ATTACKER, CFRU_ANIM_END
    };
    static const u32 distort[] = { 31, BATTLER_ROLE_DEFENDER, FALSE, 45, 37, 0, CFRU_ANIM_END };
    PokemonSprite *sprite;

    switch (action) {
    case 0: // Match the temporary battle-object visibility flag used by False Surrender.
        sprite = BattleAnimSystem_GetBattlerSprite(system, system->context->attacker);
        if (!system->isContest && sprite != NULL && !(system->cfruAnimExtras & CFRU_EXTRA_HIDE_SIGNAL)) {
            system->cfruAnimExtras |= CFRU_EXTRA_HIDE_SIGNAL;
            if (PokemonSprite_GetAttribute(sprite, MON_SPRITE_HIDE)) {
                system->cfruAnimExtras |= CFRU_EXTRA_HIDDEN_BEFORE;
            }
            PokemonSprite_SetAttribute(sprite, MON_SPRITE_HIDE, TRUE);
        }
        break;
    case 1: // Let the stock upload yield two frames before creating Refresh's emitters.
        if (system->context->particleSystems[1] == NULL) {
            system->cfruAnimExtras |= CFRU_EXTRA_REFRESH;
            CfruStockCommands(system, refreshLoad);
        }
        break;
    case 2:
        if (system->cfruAnimExtras & CFRU_EXTRA_REFRESH) {
            int actor = system->context->attacker;
            CfruStockCommands(system, refreshEmit);
            if (argument && (system->context->battleType & BATTLE_TYPE_DOUBLES)
                && BattleAnimSystem_GetBattlerSprite(system, actor ^ 2) != NULL) {
                // The stock position callback resolves and copies this anchor as the emitter starts.
                system->context->attacker = actor ^ 2;
                CfruStockCommands(system, refreshEmit);
                system->context->attacker = actor;
            }
        }
        break;
    case 3:
        if (system->spriteManagers[2] == NULL) {
            system->cfruAnimExtras |= CFRU_EXTRA_FACE;
            CfruStockCommands(system, eyes);
        }
        break;
    case 4:
        if (!(system->cfruAnimExtras & CFRU_EXTRA_EXTRASENSORY)
            && BattleAnimSystem_GetBattlerSprite(system, system->context->defender) != NULL) {
            system->cfruAnimExtras |= CFRU_EXTRA_EXTRASENSORY;
            CfruStockCommands(system, distort);
        }
        break;
    case 5: {
        // Fissure's source tilemap places the center of the crack at (32,64).
        int role = argument & 3;
        if (role >= 2 && !(system->context->battleType & BATTLE_TYPE_DOUBLES)) {
            break;
        }
        int battler = CfruAnimBattler(system, role);
        sprite = BattleAnimSystem_GetBattlerSprite(system, battler);
        if (sprite == NULL) {
            break;
        }
        CfruStopScroll(system);
        CfruBgScroll *scroll = Heap_Alloc(system->heapID, sizeof(*scroll));
        if (scroll != NULL) {
            memset(scroll, 0, sizeof(*scroll));
            scroll->system = system;
            scroll->baseX = Bg_GetXOffset(system->bgConfig, BG_LAYER_MAIN_3);
            scroll->baseY = Bg_GetYOffset(system->bgConfig, BG_LAYER_MAIN_3);
            scroll->signal = (s16)(argument >> 16);
            system->cfruAnimScroll = scroll;
            Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_X,
                32 - PokemonSprite_GetAttribute(sprite, MON_SPRITE_X_CENTER));
            Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_3, BG_OFFSET_UPDATE_SET_Y,
                64 - PokemonSprite_GetAttribute(sprite, MON_SPRITE_Y_CENTER));
        }
        break;
    }
    }
}

static void CfruReleaseExtraVisuals(BattleAnimSystem *system)
{
    static const u32 freeRefresh[] = { 53, 1, CFRU_ANIM_END };
    static const u32 freeEyes[] = { 80, 2, CFRU_ANIM_END };
    static const u32 freeDistortion[] = { 32, 0, CFRU_ANIM_END };
    if (system->cfruAnimExtras & CFRU_EXTRA_REFRESH) {
        CfruStockCommands(system, freeRefresh);
    }
    if (system->cfruAnimExtras & CFRU_EXTRA_FACE) {
        CfruStockCommands(system, freeEyes);
    }
    if (system->cfruAnimExtras & CFRU_EXTRA_EXTRASENSORY) {
        CfruStockCommands(system, freeDistortion);
    }
    CfruReleaseSignalHide(system);
    system->cfruAnimExtras = 0;
}

static void CfruRestoreMotion(BattleAnimSystem *system)
{
    CfruStopScroll(system);
    CfruFreeTagTints(system);
    CfruReleaseExtraVisuals(system);
    for (int battler = 0; battler < 4; battler++) {
        u8 mask = system->cfruAnimChannels[battler];
        if (mask == 0) {
            continue;
        }
        PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, battler);
        if (sprite != NULL) {
            const s16 *original = system->cfruAnimOriginal[battler];
            for (int i = 0; i < NELEMS(sCfruMotionAttributes); i++) {
                int channel = i < 2 ? CFRU_MOTION_POSITION : i < 5 ? CFRU_MOTION_SCALE : CFRU_MOTION_ROTATE;
                if (mask & (1 << channel)) {
                    PokemonSprite_SetAttribute(sprite, sCfruMotionAttributes[i], original[i]);
                }
            }
            if (mask & (1 << 6)) {
                Cfru_SetSpritePaletteFilter(sprite, 0);
            }
            if (mask & 1) {
                PokemonSprite_SetAttribute(sprite, MON_SPRITE_ALPHA, system->cfruAnimAlpha[battler]);
            }
            if (mask & (1 << CFRU_MOTION_TINT)) {
                PokemonSprite_ClearFade(sprite);
            }
        }
        system->cfruAnimChannels[battler] = 0;
    }
    if (system->cfruAnimBgPalettes) {
        CfruTintBackground(system, system->cfruAnimBgPalettes, 0, 0);
        system->cfruAnimBgPalettes = 0;
    }
}

static void CfruSetMotionValue(CfruMotionTrack *track, int x, int y)
{
    BattleAnimSystem *system = track->system;
    PokemonSprite *sprite = track->sprite;
    s16 *base = system->cfruAnimOriginal[track->battler];

    switch (track->channel) {
    case CFRU_MOTION_POSITION:
        if (!(track->flags & CFRU_MOTION_Y_ONLY)) {
            PokemonSprite_SetAttribute(sprite, MON_SPRITE_X_CENTER, base[0] + track->relativeX + x);
        }
        if (!(track->flags & CFRU_MOTION_X_ONLY)) {
            PokemonSprite_SetAttribute(sprite, MON_SPRITE_Y_CENTER, base[1] + track->relativeY + y);
        }
        break;
    case CFRU_MOTION_SCALE:
        // Keep the underlying form's sprites and any pre-existing native scale.
        PokemonSprite_SetAttribute(sprite, MON_SPRITE_SCALE_X, base[2] * 256 / (x > 0 ? x : 1));
        PokemonSprite_SetAttribute(sprite, MON_SPRITE_SCALE_Y, base[3] * 256 / (y > 0 ? y : 1));
        if (track->flags & CFRU_MOTION_ANCHOR_FEET) {
            if (y == 256) {
                PokemonSprite_SetAttribute(sprite, MON_SPRITE_Y_OFFSET, base[4]);
            } else {
                PokemonSprite_CalcScaledYOffset(sprite, BattleAnimSystem_GetBattlerSpriteOffset(system, track->battler));
            }
        }
        break;
    case CFRU_MOTION_ROTATE:
        PokemonSprite_SetAttribute(sprite, MON_SPRITE_ROTATION_Z, base[5] + x);
        if (track->flags & CFRU_MOTION_ANCHOR_FEET) {
            int pivot = x ? 40 - BattleAnimSystem_GetBattlerSpriteOffset(system, track->battler) : base[6];
            PokemonSprite_SetAttribute(sprite, MON_SPRITE_Y_PIVOT, pivot);
        }
        break;
    case CFRU_MOTION_TINT:
        PokemonSprite_StartFade(sprite, x, x, 0, y);
        break;
    case CFRU_MOTION_BACKGROUND:
        CfruTintBackground(system, system->cfruAnimBgPalettes, x, y);
        break;
    case CFRU_MOTION_TAG_TINT:
        CfruSetTagTint(system, track->flags >> 16, x, y);
        break;
    case CFRU_MOTION_FLOOR:
        Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_2, BG_OFFSET_UPDATE_SET_X, track->relativeX + x);
        Bg_ScheduleScroll(system->bgConfig, BG_LAYER_MAIN_2, BG_OFFSET_UPDATE_SET_Y, track->relativeY + y);
        break;
    case CFRU_MOTION_ALPHA:
        PokemonSprite_SetAttribute(sprite, MON_SPRITE_ALPHA, x);
        break;
    }
}

static void CfruMotionTick(SysTask *task, void *param)
{
    CfruMotionTrack *track = param;

    for (;;) {
        const u32 *key = track->keys + track->index * 2;
        int duration = key[0];
        int x = (s16)key[1];
        int y = (s16)(key[1] >> 16);
        if (track->channel == CFRU_MOTION_POSITION && (track->flags & (3 << 16))) {
            int value = (track->flags & (2 << 16)) ? track->system->context->damage : track->system->context->power;
            int extent = value / 12;
            extent = extent < 1 ? 1 : extent > 16 ? 16 : extent;
            x = x > 0 ? (extent + 1) / 2 : x < 0 ? -(extent / 2) : 0;
            y = y > 0 ? extent : 0;
        }
        if (track->flags & CFRU_MOTION_MIRROR_X) {
            x *= track->facing;
        }
        if (track->flags & CFRU_MOTION_MIRROR_Y) {
            y *= track->facing;
        }

        if (duration > 0 && ++track->frame < duration) {
            BOOL tint = track->channel == CFRU_MOTION_TINT || track->channel == CFRU_MOTION_BACKGROUND || track->channel == CFRU_MOTION_TAG_TINT;
            CfruSetMotionValue(track, track->fromX + (x - track->fromX) * track->frame / duration,
                tint ? y : track->fromY + (y - track->fromY) * track->frame / duration);
            return;
        }

        CfruSetMotionValue(track, x, y);
        track->fromX = x;
        track->fromY = y;
        track->frame = 0;
        if (++track->index == track->keyCount) {
            if (--track->repeats == 0) {
                if (track->flags & CFRU_MOTION_RESTORE_END) {
                    int neutral = track->channel == CFRU_MOTION_SCALE ? 256 : 0;
                    CfruSetMotionValue(track, neutral, neutral);
                }
                BattleAnimSystem_EndAnimTask(track->system, task);
                Heap_Free(track);
                return;
            }
            track->index = 0;
        }
        if (duration > 0) {
            return;
        }
    }
}

static void BattleAnimScriptCmd_CfruMotion(BattleAnimSystem *system)
{
    u32 flags = system->scriptPtr[1];
    if (!flags) {
        CfruRestoreMotion(system);
        system->scriptPtr += 2;
        return;
    }

    if (flags == 12) {
        CfruExtraVisual(system, system->scriptPtr[2], system->scriptPtr[3]);
        system->scriptPtr += 4;
        return;
    }
    if (flags == 11) {
        u32 mask = system->scriptPtr[2];
        int mode = system->scriptPtr[3]; // 0/1 removes/adds grayscale; 2 toggles inversion
        system->scriptPtr += 4;
        if ((mask & 1) && mode == 2) {
            PaletteData *palette = BattleAnimSystem_GetPaletteData(system);
            u16 selected = BattleAnimSystem_GetBaseBgPalettes(system) | BATTLE_BG_PALETTE_FLAG_EFFECT;
            system->cfruAnimBgPalettes |= selected;
            if (palette != NULL) {
                u16 *colors = PaletteData_GetFadedBuffer(palette, PLTTBUF_MAIN_BG);
                for (int i = 0; selected; selected >>= 1, i++) {
                    if (selected & 1) {
                        for (int j = 0; j < 16; j++) {
                            colors[i * 16 + j] ^= 0x7fff;
                        }
                    }
                }
                palette->selectedFlag = 1;
                palette->fadedBuffers |= PLTTBUF_MAIN_BG_F;
            }
        }
        unsigned touched = 0;
        for (int role = 0; role < 4; role++) {
            if (!(mask & (2 << role)) || (role > 1 && !(system->context->battleType & BATTLE_TYPE_DOUBLES))) {
                continue;
            }
            unsigned battler = CfruAnimBattler(system, role);
            PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, battler);
            if (sprite != NULL && !(touched & (1 << battler))) {
                int filter = sprite->cfruPaletteFilter;
                Cfru_SetSpritePaletteFilter(sprite, mode == 2 ? filter ^ 2 : (filter & 2) | mode);
                system->cfruAnimChannels[battler] |= 1 << 6;
                touched |= 1 << battler;
            }
        }
        return;
    }
    if (flags == 6) {
        const s32 *words = (const s32 *)system->scriptPtr;
        system->scriptPtr += 6;
        CfruStopScroll(system);
        CfruBgScroll *scroll = Heap_Alloc(system->heapID, sizeof(*scroll));
        if (scroll != NULL) {
            int side = BattleAnimUtil_GetBattlerSide(system, system->context->attacker);
            int mirror = words[4] && side != BTLSCR_PLAYER ? -1 : 1;
            scroll->system = system;
            scroll->stepX = words[2] * mirror;
            scroll->stepY = words[3] * mirror;
            scroll->signal = (s16)words[5];
            scroll->baseX = Bg_GetXOffset(system->bgConfig, BG_LAYER_MAIN_3);
            scroll->baseY = Bg_GetYOffset(system->bgConfig, BG_LAYER_MAIN_3);
            scroll->x = scroll->y = 0;
            scroll->task = SysTask_Start(CfruScrollTick, scroll, 1100);
            system->cfruAnimScroll = scroll;
        }
        return;
    }
    if (flags == 7) {
        if (system->scriptPtr[2] == 0x1000) {
            CfruReleaseSignalHide(system);
        }
        CfruBgScroll *scroll = system->cfruAnimScroll;
        if (scroll != NULL && scroll->signal == (s16)system->scriptPtr[2]) {
            CfruStopScroll(system);
        }
        system->scriptPtr += 3;
        return;
    }
    int channel = flags & 15;
    int role = (flags >> 4) & 15;
    const u32 *keys = system->scriptPtr + 3;
    int count = system->scriptPtr[2] & 0xffff;
    int repeats = system->scriptPtr[2] >> 16;
    system->scriptPtr = (u32 *)(keys + count * 2);
    if (!count || !repeats || channel > CFRU_MOTION_ALPHA) {
        return;
    }
    BOOL doubles = system->context->battleType & BATTLE_TYPE_DOUBLES;
    // Source roles 4..7 are player left, foe left, player right, foe right.
    if (!doubles && (role == 2 || role == 3 || role == 6 || role == 7)) {
        return;
    }
    int battler;
    if (role >= 4 && role <= 7) {
        battler = role - 4;
    } else {
        battler = CfruAnimBattler(system, role == 8 ? 0 : role);
    }
    PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, battler);
    BOOL needsSprite = channel <= CFRU_MOTION_TINT || channel == CFRU_MOTION_ALPHA;
    if (needsSprite && sprite == NULL) {
        return;
    }
    CfruMotionTrack *track = Heap_Alloc(system->heapID, sizeof(*track));
    if (track == NULL) {
        return;
    }
    memset(track, 0, sizeof(*track));
    track->system = system;
    track->sprite = sprite;
    track->keys = keys;
    track->flags = flags;
    track->keyCount = count;
    track->repeats = repeats;
    track->battler = battler;
    track->channel = channel;
    int face = (flags & CFRU_MOTION_ATTACKER_FACING) ? system->context->attacker : battler;
    track->facing = BattleAnimUtil_GetBattlerSide(system, face) == BTLSCR_PLAYER ? 1 : -1;

    if (channel == CFRU_MOTION_BACKGROUND) {
        system->cfruAnimBgPalettes |= BattleAnimSystem_GetBaseBgPalettes(system) | BATTLE_BG_PALETTE_FLAG_EFFECT;
    } else if (channel == CFRU_MOTION_FLOOR) {
        track->relativeX = Bg_GetXOffset(system->bgConfig, BG_LAYER_MAIN_2);
        track->relativeY = Bg_GetYOffset(system->bgConfig, BG_LAYER_MAIN_2);
    } else if (needsSprite) {
        s16 *base = system->cfruAnimOriginal[battler];
        if (!(system->cfruAnimChannels[battler] & 0x1f)) {
            for (int i = 0; i < NELEMS(sCfruMotionAttributes); i++) {
                base[i] = PokemonSprite_GetAttribute(sprite, sCfruMotionAttributes[i]);
            }
        }
        if (channel == CFRU_MOTION_ALPHA) {
            if (!(system->cfruAnimChannels[battler] & 1)) {
                system->cfruAnimAlpha[battler] = PokemonSprite_GetAttribute(sprite, MON_SPRITE_ALPHA);
            }
            system->cfruAnimChannels[battler] |= 1;
            track->fromX = PokemonSprite_GetAttribute(sprite, MON_SPRITE_ALPHA);
        } else {
            system->cfruAnimChannels[battler] |= 1 << channel;
        }
        if (channel == CFRU_MOTION_POSITION) {
            track->fromX = PokemonSprite_GetAttribute(sprite, MON_SPRITE_X_CENTER) - base[0];
            track->fromY = PokemonSprite_GetAttribute(sprite, MON_SPRITE_Y_CENTER) - base[1];
            if (flags & CFRU_MOTION_RELATIVE) {
                track->relativeX = track->fromX;
                track->relativeY = track->fromY;
                track->fromX = track->fromY = 0;
            }
        } else if (channel == CFRU_MOTION_SCALE) {
            track->fromX = track->fromY = 256;
        } else if (channel == CFRU_MOTION_ROTATE) {
            track->fromX = PokemonSprite_GetAttribute(sprite, MON_SPRITE_ROTATION_Z) - base[5];
        }
    }
    SysTask *task = BattleAnimSystem_StartAnimTask(system, CfruMotionTick, track);
    // Match GBA controllers which install their first pose in the call frame.
    CfruMotionTick(task, track);
}
