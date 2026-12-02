// Each key positions a source OBJ relative to the current DS battlers.
typedef struct CfruSpriteKey {
    u8 tick;
    u8 hidden;
    s8 weightX;
    s8 weightY;
    s16 pixelX;
    s16 pixelY;
} CfruSpriteKey;

typedef struct CfruAffineSpriteKey {
    CfruSpriteKey position;
    u16 scale;
    u16 rotation;
} CfruAffineSpriteKey;

typedef struct CfruSpriteTrack {
    u8 count[2];
    u8 lifetime[2];
} CfruSpriteTrack;

static int CfruInterpolate(int start, int end, int fraction)
{
    return start + ((end - start) * fraction >> 8);
}

static void CfruSampleSpriteTrack(SPLEmitter *emitter, BattleAnimSystem *system, const CfruParticleCue *cue, BOOL afterUpdate)
{
    const u32 *offset = cue->frames + cue->count;
    const CfruSpriteTrack *track = (const CfruSpriteTrack *)(offset + *offset);
    // Normal tracks start with a nonzero key count. Affine tracks prepend
    // one marker word and append scale/rotation to each position key.
    BOOL affine = track->count[0] == 0;
    if (affine) {
        track++;
    }
    int stride = affine ? sizeof(CfruAffineSpriteKey) : sizeof(CfruSpriteKey);
    int side = BattleAnimUtil_GetBattlerSide(system, system->context->attacker) != BTLSCR_PLAYER;
    int tick = afterUpdate && emitter->age > 0 ? emitter->age - 1 : emitter->age;
    const u8 *keys = (const u8 *)(track + 1) + (side ? track->count[0] * stride : 0);
    int low = 0;
    int high = track->count[side] - 1;
    while (low < high) {
        int mid = (low + high + 1) / 2;
        if (keys[mid * stride] <= tick) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    const CfruSpriteKey *a = (const CfruSpriteKey *)(keys + low * stride);
    const CfruSpriteKey *b = low + 1 < track->count[side] ? (const CfruSpriteKey *)(keys + (low + 1) * stride) : a;
    int fraction = b == a ? 0 : ((tick - a->tick) << 8) / (b->tick - a->tick);
    if (afterUpdate) {
        SPLParticle *particle = emitter->particles.first;
        if (particle != NULL) {
            particle->visibility.baseAlpha = (a->hidden || tick >= track->lifetime[side]) ? 0 : 31;
            if (affine) {
                const CfruAffineSpriteKey *from = (const CfruAffineSpriteKey *)a;
                const CfruAffineSpriteKey *to = (const CfruAffineSpriteKey *)b;
                particle->animScale = CfruInterpolate(from->scale, to->scale, fraction) << 4;
                particle->rotation = from->rotation + (((s16)(to->rotation - from->rotation) * fraction) >> 8);
            }
        }
        return;
    }

    int wx = CfruInterpolate(a->weightX, b->weightX, fraction);
    int wy = CfruInterpolate(a->weightY, b->weightY, fraction);
    int px = CfruInterpolate(a->pixelX, b->pixelX, fraction);
    int py = CfruInterpolate(a->pixelY, b->pixelY, fraction);
    VecFx32 attacker, target;
    BattleAnimUtil_GetBattlerWorldPos_Normal(system, system->context->attacker, &attacker);
    BattleAnimUtil_GetBattlerWorldPos_Normal(system, system->context->defender, &target);
    emitter->position.x = attacker.x + ((target.x - attacker.x) * wx >> 6) + px * 144;
    emitter->position.y = attacker.y + ((target.y - attacker.y) * wy >> 6) - py * 144;
    emitter->position.z = attacker.z + ((target.z - attacker.z) * wx >> 6);
}
