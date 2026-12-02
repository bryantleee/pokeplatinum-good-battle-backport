#include "rtc.h"

// Compiled GBA OBJ cues. The script stays resident until every emitter finishes.
// Layout after opcode: resource, flags, startXY, endXY, curveXY, lifetime,
// frame count and (cumulative end tick << 8 | texture index) per keyframe.
typedef struct CfruParticleCue {
    u32 resource, flags, start, end, curve, duration, count;
    u32 frames[1];
} CfruParticleCue;

static u32 CfruParticleCueWords(const CfruParticleCue *cue)
{
    return 7 + cue->count + ((cue->flags >> 14) & 1);
}

typedef struct CfruCueInit {
    BattleAnimSystem *system;
    const CfruParticleCue *cue;
} CfruCueInit;

static int CfruAnimBattler(BattleAnimSystem *system, int role)
{
    int battler = (role & 1) ? system->context->defender : system->context->attacker;
    if (role >= 2 && (system->context->battleType & BATTLE_TYPE_DOUBLES)) {
        battler ^= 2;
    }
    return battler;
}

#include "cfru_sprite_motion.h"

static void CfruSpotlightWindow(BattleAnimSystem *system, BOOL enable);
static void CfruStopPaletteCycle(BattleAnimSystem *system);
static void CfruTintParticle(BattleAnimSystem *system, SPLEmitter *emitter);

static void CfruParticleUpdate(SPLEmitter *emitter, enum SPLUpdateCallbackType type)
{
    const CfruParticleCue *cue = emitter->userDataPtr;
    BattleAnimSystem *system = (BattleAnimSystem *)emitter->userData.u32;
    if ((cue->flags & (1 << 14)) && !system->isContest) {
        CfruSampleSpriteTrack(emitter, system, cue, type == SPL_CALLBACK_POST_UPDATE);
        if (type == SPL_CALLBACK_PRE_UPDATE) {
            return;
        }
    }
    if (type == SPL_CALLBACK_POST_UPDATE) {
        SPLParticle *particle = emitter->particles.first;
        if (particle != NULL && cue->count != 0) {
            int tick = emitter->age - 1;
            int period = cue->frames[cue->count - 1] >> 8;
            if (cue->flags & (1 << 12)) {
                tick %= period;
            }
            for (u32 i = 0; i < cue->count; i++) {
                if (tick < (int)(cue->frames[i] >> 8) || i + 1 == cue->count) {
                    particle->texture = cue->frames[i] & 0xff;
                    break;
                }
            }
        }
        if (particle && system->cfruObjAlphaActive) {
            int alpha = emitter->misc.baseAlpha;
            if ((cue->flags & (1 << 14)) && !system->isContest && particle->visibility.baseAlpha == 0) {
                alpha = 0;
            }
            particle->visibility.baseAlpha = alpha * system->cfruObjAlpha / 31;
        }
        CfruTintParticle(system, emitter);
        return;
    }

    VecFx32 from, to;
    BattleAnimUtil_GetBattlerWorldPos_Normal(system, CfruAnimBattler(system, cue->flags & 3), &from);
    BattleAnimUtil_GetBattlerWorldPos_Normal(system, CfruAnimBattler(system, (cue->flags >> 2) & 3), &to);
    int mirror = BattleAnimUtil_GetBattlerSide(system, system->context->attacker) == BTLSCR_PLAYER ? 1 : -1;
    int progress = emitter->age < cue->duration ? emitter->age * 256 / cue->duration : 256;
    int anchor = (cue->flags & (1 << 13)) ? (cue->flags >> 16) & 255 : progress;
    int x = (s16)cue->start + (((s16)cue->end - (s16)cue->start) * progress >> 8);
    int y = (s16)(cue->start >> 16) + (((s16)(cue->end >> 16) - (s16)(cue->start >> 16)) * progress >> 8);
    int wave = progress * (256 - progress) >> 6;
    int phase = (cue->flags >> 8) & 7;
    int angle = (progress * (phase ? phase : 1)) << 8;

    switch ((cue->flags >> 4) & 7) {
    case 1: // arc
        x += (s16)cue->curve * wave >> 8;
        y += (s16)(cue->curve >> 16) * wave >> 8;
        break;
    case 2: // orbit
    case 3: // wave
        x += (s16)cue->curve * FX_SinIdx(angle) >> FX32_SHIFT;
        y += (s16)(cue->curve >> 16) * FX_CosIdx(angle) >> FX32_SHIFT;
        break;
    }
    // The native battle camera projects roughly 30 screen pixels per world unit.
    emitter->position.x = from.x + ((to.x - from.x) * anchor >> 8) + x * mirror * 144;
    emitter->position.y = from.y + ((to.y - from.y) * anchor >> 8) - y * 144;
    emitter->position.z = from.z + ((to.z - from.z) * anchor >> 8);
}

static void CfruParticleInit(SPLEmitter *emitter)
{
    const CfruCueInit *init = ParticleSystem_GetEmitterCallbackParam();
    emitter->userDataPtr = (void *)init->cue;
    emitter->userData.u32 = (u32)init->system;
    emitter->particleLifeTime = init->cue->duration;
    emitter->updateCallback = CfruParticleUpdate;
    CfruParticleUpdate(emitter, SPL_CALLBACK_PRE_UPDATE);
}

static void CfruEmitCue(BattleAnimSystem *system, const CfruParticleCue *cue)
{
    CfruCueInit init = { system, cue };
    system->context->currentParticleSystem = 0;
    ParticleSystem *particles = system->context->particleSystems[0];
    ParticleSystem_SetCameraProjection(particles, system->cameraProjections[0]);
    ParticleSystem_CreateEmitterWithCallback(particles, cue->resource, CfruParticleInit, &init);
}

static void BattleAnimScriptCmd_CfruParticle(BattleAnimSystem *system)
{
    const CfruParticleCue *cue = (const CfruParticleCue *)(system->scriptPtr + 1);
    system->scriptPtr += 1 + CfruParticleCueWords(cue);
    CfruEmitCue(system, cue);
}

// A visual task can keep producing new OBJs while the main animation script
// continues. Queue them against the same frame counter as native animation tasks.
typedef struct CfruParticleBurst {
    BattleAnimSystem *system;
    const u32 *next;
    u16 tick, remaining;
} CfruParticleBurst;

static void CfruParticleBurstUpdate(SysTask *task, void *param)
{
    CfruParticleBurst *burst = param;
    while (burst->remaining && burst->next[0] <= burst->tick) {
        const CfruParticleCue *cue = (const CfruParticleCue *)(burst->next + 1);
        CfruEmitCue(burst->system, cue);
        burst->next += 1 + CfruParticleCueWords(cue);
        burst->remaining--;
    }
    if (burst->remaining == 0) {
        BattleAnimSystem_EndAnimTask(burst->system, task);
        Heap_Free(burst);
        return;
    }
    burst->tick++;
}

static void BattleAnimScriptCmd_CfruBurst(BattleAnimSystem *system)
{
    u32 count = system->scriptPtr[1];
    system->scriptPtr += 2;
    if (count == 0) {
        return;
    }
    CfruParticleBurst *burst = Heap_Alloc(system->heapID, sizeof(CfruParticleBurst));
    burst->system = system;
    burst->next = system->scriptPtr;
    burst->tick = 0;
    burst->remaining = count;
    for (u32 i = 0; i < count; i++) {
        const CfruParticleCue *cue = (const CfruParticleCue *)(system->scriptPtr + 1);
        system->scriptPtr += 1 + CfruParticleCueWords(cue);
    }
    BattleAnimSystem_StartAnimTask(system, CfruParticleBurstUpdate, burst);
}

static void BattleAnimScriptCmd_CfruSound(BattleAnimSystem *system)
{
    int action = system->scriptPtr[1];
    int battler = CfruAnimBattler(system, system->scriptPtr[2]);
    if (action == 0) {
        Sound_StopAllEffects(0);
    } else if (action == 1) {
        if (Sound_IsPokemonCryPlaying()) {
            system->scriptDelay = 1;
            return;
        }
    } else {
        u16 species = system->context->battlerSpecies[battler];
        u8 form = system->context->battlerForms[battler];
        int pan = BattleAnimUtil_GetBattlerSide(system, battler) == BTLSCR_PLAYER ? -40 : 40;
        Sound_PlayPokemonCryEx(action == 2 ? POKECRY_NORMAL : POKECRY_HYPERVOICE_1,
            species, pan, 115, system->heapID, form);
        if (action == 4) {
            Sound_PlayDelayedPokemonCryEx(POKECRY_HYPERVOICE_2, species, pan, 90, system->heapID, 8, form);
        }
    }
    system->scriptPtr += 3;
}

// Branch displacements count signed words from the displacement operand.
static void BattleAnimScriptCmd_CfruBranch(BattleAnimSystem *system)
{
    int kind = system->scriptPtr[1];
    int value = system->scriptPtr[2];
    int actual = 0;
    switch (kind) {
    case 0: actual = system->context->unk_01; break;
    case 1: actual = BattleAnimUtil_GetBattlerSide(system, system->context->defender) == BTLSCR_PLAYER; break;
    case 2: actual = BattleAnimUtil_GetBattlerSide(system, system->context->attacker) == BTLSCR_PLAYER; break;
    case 3: actual = !!(system->context->battleType & BATTLE_TYPE_DOUBLES); break;
    case 4: actual = system->isContest; break;
    case 5: actual = (system->context->attacker & 1) == (system->context->defender & 1); break;
    case 6: actual = (system->context->attacker ^ 2) == system->context->defender; break;
    case 7: {
        RTCTime time;
        RTC_GetCurrentTime(&time);
        actual = time.hour >= 20 || time.hour < 4 ? 1 : time.hour >= 17 ? 2 : 0;
        break;
    }
    case 8: actual = system->context->battlerForms[system->context->attacker]; break;
    case 9: actual = (system->context->fieldConditions >> 19) & 15; break;
    case 10: actual = BattleAnimUtil_GetBattlerSide(system, system->context->attacker) != BTLSCR_PLAYER; break;
    case 11: actual = system->context->battlerSpecies[system->context->attacker]; break;
    case 12: {
        int partner = system->context->defender ^ 2;
        PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, partner);
        actual = (system->context->battleType & BATTLE_TYPE_DOUBLES) && sprite != NULL
            && system->context->battlerSpecies[partner] && !PokemonSprite_GetAttribute(sprite, MON_SPRITE_HIDE);
        break;
    }
    }
    system->scriptPtr += 3;
    system->scriptPtr += (actual == value) ? (s32)*system->scriptPtr : 1;
}

static void BattleAnimScriptCmd_CfruVisible(BattleAnimSystem *system)
{
    int battler = CfruAnimBattler(system, system->scriptPtr[1]);
    PokemonSprite *sprite = BattleAnimSystem_GetBattlerSprite(system, battler);
    if (sprite != NULL) {
        u8 bit = 1 << battler;
        if (!(system->cfruVisibilityMask & bit)) {
            system->cfruVisibilityMask |= bit;
            if (PokemonSprite_GetAttribute(sprite, MON_SPRITE_HIDE)) {
                system->cfruHiddenActors |= bit;
            }
        }
        PokemonSprite_SetAttribute(sprite, MON_SPRITE_HIDE, !system->scriptPtr[2]);
    }
    system->scriptPtr += 3;
}

static void BattleAnimScriptCmd_CfruRestore(BattleAnimSystem *system)
{
    for (int i = 0; i < MAX_BATTLERS; i++) {
        if (system->cfruVisibilityMask & (1 << i)) {
            PokemonSprite_SetAttribute(BattleAnimSystem_GetBattlerSprite(system, i), MON_SPRITE_HIDE,
                !!(system->cfruHiddenActors & (1 << i)));
        }
    }
    system->cfruVisibilityMask = system->cfruHiddenActors = 0;
    system->cfruObjAlphaActive = 0;
    CfruStopPaletteCycle(system);
    CfruSpotlightWindow(system, FALSE);
    system->scriptPtr++;
}
