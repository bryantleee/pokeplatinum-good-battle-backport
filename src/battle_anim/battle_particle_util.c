#include "battle_anim/battle_particle_util.h"

#include <nitro.h>
#include <string.h>

#include "battle_anim/emitter_callbacks.h"
#include "battle_anim/generic_emitter_callback.h"
#include "overlay011/particle_helper.h"

#ifdef CFRU
#include "heap.h"
#endif
#include "narc.h"
#include "particle_system.h"
#include "spl.h"

static void BattleAnimEmitterCb_Nop(SPLEmitter *emitter);

static const SPLEmitterCallback sEmitterCallbackTable[] = {
    BattleAnimEmitterCb_Nop,
    BattleAnimEmitterCb_SetPosToEnemy1, // Unused
    BattleAnimEmitterCb_SetPosToPlayer1, // Unused
    BattleAnimEmitterCb_SetPosToAttacker,
    BattleAnimEmitterCb_SetPosToDefender,
    BattleAnimEmitterCb_SetAxisAndPos, // Attacker -> Defender
    BattleAnimEmitterCb_SetAxisAndPosReverse, // Defender -> Attacker
    BattleAnimEmitterCb_SetAxisAndPos_ConvergeDefault,
    BattleAnimEmitterCb_SetAxisAndPos_ConvergeCenter,
    BattleAnimEmitterCb_SetAxisAndPos_ConvergeDefender,
    BattleAnimEmitterCb_SetAxisAndPos_ConvergeAttacker,
    BattleAnimEmitterCb_SetAxisAndPos_ConvergeExplicit,
    BattleAnimEmitterCb_SetAxisAndPos_MagnetDefault,
    BattleAnimEmitterCb_SetAxisAndPos_MagnetCenter,
    BattleAnimEmitterCb_SetAxisAndPos_MagnetDefender,
    BattleAnimEmitterCb_SetAxisAndPos_MagnetAttacker,
    BattleAnimEmitterCb_SetAxisAndPos_MagnetExplicit,
    BattleAnimEmitterCb_Generic,
    BattleAnimEmitterCb_SetPosBasedOnBattlers,
    BattleAnimEmitterCb_SetPosToAttackerSide,
    BattleAnimEmitterCb_SetPosToDefenderSide,
    BattleAnimEmitterCb_SetPosToAttacker2, // Equivalent to BattleAnimEmitterCb_SetPosToAttacker
    BattleAnimEmitterCb_Nop2
};

static void BattleAnimEmitterCb_Nop(SPLEmitter *emitter)
{
    return;
}

#ifdef CFRU
// Converted OBJs use one billboard per emitter. OAM source scripts can address
// up to 64 sprites, while ordinary Platinum SPAs use the stock emitter pool.
static u32 CfruParticleTexVram(u32 size, BOOL compressed)
{
    NNSGfdTexKey key = NNS_GfdAllocTexVram(size, compressed, 0);
    ParticleSystem_RegisterTextureKey(key);
    return NNS_GfdGetTexKeyAddr(key);
}

static u32 CfruParticlePalVram(u32 size, BOOL is4Pal)
{
    NNSGfdPlttKey key = NNS_GfdAllocPlttVram(size, is4Pal, 0);
    ParticleSystem_RegisterPaletteKey(key);
    return NNS_GfdGetPlttKeyAddr(key);
}

static ParticleSystem *CfruAnimationParticles(enum HeapID heapID, SPLFileHeader *file)
{
    int slots = file->reserved1;
    int extra = file->texCount > MAX_TEXTURE_KEYS ? file->texCount - MAX_TEXTURE_KEYS : 0;
    GF_ASSERT(file->texCount <= CFRU_MAX_PARTICLE_TEXTURES && slots > 0 && slots <= 64);
    int bytes = sizeof(SPLManager) + slots * (sizeof(SPLEmitter) + sizeof(SPLParticle))
        + file->resCount * sizeof(SPLResource) + file->texCount * sizeof(SPLTexture)
        + extra * (sizeof(NNSGfdTexKey) + sizeof(NNSGfdPlttKey)) + 32;
    void *work = Heap_Alloc(heapID, bytes);
    ParticleSystem *ps = Cfru_ParticleSystemNew(CfruParticleTexVram, CfruParticlePalVram,
        work, bytes, TRUE, heapID, slots, slots, extra);
    Camera_SetClipping(FX32_ONE, FX32_CONST(900), ParticleSystem_GetCamera(ps));
    return ps;
}
#endif

ParticleSystem *BattleParticleUtil_CreateParticleSystem(enum HeapID heapID, int narcMemberIndex, BOOL uploadResImmediately)
{
#ifdef CFRU
    SPLFileHeader *resource = ParticleSystem_LoadResourceFromNARC(NARC_INDEX_WAZAEFFECT__EFFECTDATA__WAZA_PARTICLE, narcMemberIndex, heapID);
    ParticleSystem *ps = resource->reserved0 == CFRU_PARTICLE_BANK_MAGIC
        ? CfruAnimationParticles(heapID, resource) : ParticleHelper_CreateParticleSystem(heapID);
#else
    ParticleSystem *ps = ParticleHelper_CreateParticleSystem(heapID);
    void *resource = ParticleSystem_LoadResourceFromNARC(NARC_INDEX_WAZAEFFECT__EFFECTDATA__WAZA_PARTICLE, narcMemberIndex, heapID);
#endif
    ParticleSystem_SetResource(ps, resource, VRAM_AUTO_RELEASE_TEXTURE_LNK | VRAM_AUTO_RELEASE_PALETTE_LNK, uploadResImmediately);

    return ps;
}

ParticleSystem *BattleParticleUtil_CreateParticleSystemEx(enum HeapID heapID, enum NarcID narcID, int memberIndex, BOOL uploadResImmediately)
{
    ParticleSystem *ps = ParticleHelper_CreateParticleSystem(heapID);
    void *resource = ParticleSystem_LoadResourceFromNARC(narcID, memberIndex, heapID);
    ParticleSystem_SetResource(ps, resource, VRAM_AUTO_RELEASE_TEXTURE_LNK | VRAM_AUTO_RELEASE_PALETTE_LNK, uploadResImmediately);

    return ps;
}

void *BattleParticleUtil_ReadMemberFromNARC(NARC *narc, int memberIdx, enum HeapID heapID)
{
    return NARC_AllocAndReadWholeMember(narc, memberIdx, heapID);
}

ParticleSystem *BattleParticleUtil_CreateParticleSystemFromOpenNarc(NARC *narc, enum HeapID heapID, int memberIdx, BOOL uploadImmediately)
{
    ParticleSystem *particleSys = ov11_0221F888(heapID);

    if (particleSys == NULL) {
        return NULL;
    }

    void *resource = BattleParticleUtil_ReadMemberFromNARC(narc, memberIdx, heapID);
    ParticleSystem_SetResource(particleSys, resource, VRAM_AUTO_RELEASE_TEXTURE_LNK | VRAM_AUTO_RELEASE_PALETTE_LNK, uploadImmediately);

    return particleSys;
}

SPLEmitter *BattleParticleUtil_CreateEmitter(ParticleSystem *ps, int resourceID, int callbackID, void *battleAnimSystemPtr)
{
    return ParticleSystem_CreateEmitterWithCallback(ps, resourceID, sEmitterCallbackTable[callbackID], battleAnimSystemPtr);
}

void BattleParticleUtil_FreeParticleSystem(ParticleSystem *ps)
{
    ParticleHelper_FreeParticleSystem(ps);
}
