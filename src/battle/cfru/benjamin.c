#ifdef CFRU
#include "battle/cfru/engine.h"
#include "benjamin.inc"

int Cfru_PersonalIndex(int species, int form);
extern const u32 gCfruBattleContextSize;
extern Pokemon *BattleSystem_GetPartyPokemon(void *system, int battler, int slot);
extern void Cfru_InitRetailMon(void *system, u8 *ctx, int battler, int slot);
extern void Cfru_LoadScript(u8 *ctx, int archive, int script);
extern void Cfru_CallScript(u8 *ctx, int archive, int script);
extern int BattleSystem_TriggerEffectOnSwitch(void *system, u8 *ctx);

int Cfru_PreviousBattleStage(int species, int form) {
    if ((unsigned)species > CFRU_LAST_BASE_SPECIES) return 0;
    int record = Cfru_PersonalIndex(species,form);
    return (unsigned)record < NELEMS(sPreviousStage) ? sPreviousStage[record] : 0;
}

static BOOL CanKeep(int record, unsigned move) {
    if (move >= CFRU_FIRST_MOVE && move <= CFRU_LAST_MOVE) move = 468 + move - CFRU_FIRST_MOVE;
    else if (!move || move >= 468) return FALSE;
    return (sCompatibleMoves[sMoveMaskIndex[record]][move / 8] & (1 << (move % 8))) != 0;
}

static void FilterMoves(Pokemon *mon, int record) {
    u16 moves[4] = {0};
    u8 pp[4] = {0}, boosts[4] = {0};
    int kept = 0;
    for (int slot = 0; slot < 4; ++slot) {
        u16 move = (u16)GetMonData(mon,MON_DATA_MOVE1+slot,NULL);
        if (CanKeep(record,move)) {
            moves[kept] = move;
            pp[kept] = (u8)GetMonData(mon,MON_DATA_MOVE1_PP+slot,NULL);
            boosts[kept++] = (u8)GetMonData(mon,MON_DATA_MOVE1_PP_UPS+slot,NULL);
        }
    }
    for (int slot = 0; slot < 4; ++slot) {
        SetMonData(mon,MON_DATA_MOVE1+slot,&moves[slot]);
        SetMonData(mon,MON_DATA_MOVE1_PP+slot,&pp[slot]);
        SetMonData(mon,MON_DATA_MOVE1_PP_UPS+slot,&boosts[slot]);
    }
}

static int FindSlot(const BattleMoveMon *mon, u16 move) {
    if (move) for (int slot = 0; slot < 4; ++slot) if (mon->moves[slot] == move) return slot;
    return -1;
}

static void RemapSelection(u8 *ctx, int battler, BattleMoveMon *mon) {
    u8 *data = (u8 *)mon;
    u16 encore = *(u16 *)(data+0xAC);
    if (encore) {
        int pos = FindSlot(mon,encore);
        if (pos < 0) *(u16 *)(data+0xAC) = 0;
        *(u16 *)(data+0xAE) = pos < 0 ? 0 : (u16)pos;
    }
    int *command = (int *)(ctx+0x21A8+16*battler);
    if (*command != 13 || (*(u32 *)(ctx+0x1D4+0x40*battler) & 1)) return;
    u16 chosen = *(u16 *)(ctx+0x30B4+2*battler);
    u32 *locked = (u32 *)(ctx+0x304C+4*battler);
    if ((mon->volatileStatus & 0x1F70) && *locked) chosen = (u16)*locked;
    int slot = FindSlot(mon,chosen);
    if (slot >= 0) {
        *(u16 *)(ctx+0x30BC+2*battler) = (u16)slot;
        command[2] = slot+1;
    } else if (chosen) {
        *(u16 *)(ctx+0x30BC+2*battler) = 0;
        *command = 39; // This turn's selected move was forgotten.
        if (*locked == chosen) {
            *locked = 0;
            mon->volatileStatus &= ~0x1F70u;
        }
    }
}

static CfruMegaState *State(u8 *ctx) {
    return (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
}

BOOL Cfru_TryDevolve(void *system, u8 *ctx, int battler) {
    BattleMoveMon *battle = (BattleMoveMon *)(ctx+0x2D40) + battler;
    if (Cfru_MineRule() != MINE_BENJAMIN || battle->hp != 0 || (battle->volatileStatus & (1u<<21))) return FALSE;
    int slot = ctx[0x219C+battler];
    // The facility owns this BattleSetup party, independently of the player's saved team.
    Pokemon *mon = BattleSystem_GetPartyPokemon(system,battler,slot);
    int parent = Cfru_PreviousBattleStage((int)GetMonData(mon,MON_DATA_SPECIES,NULL),
                                          (int)GetMonData(mon,MON_DATA_FORM,NULL));
    if (!parent) return FALSE;
    u16 species = (u16)(parent >> 5), form = (u16)(parent & 31);
    int record = Cfru_PersonalIndex(species,form);
    BOOL nickname = (BOOL)GetMonData(mon,MON_DATA_HAS_NICKNAME,NULL);
    SetMonData(mon,MON_DATA_SPECIES,&species);
    Cfru_SetPartyForm(mon,species,form);
    if (!nickname) SetMonData(mon,MON_DATA_SPECIES_NAME,NULL);
    FilterMoves(mon,record);
    u16 hp = (u16)GetMonData(mon,MON_DATA_MAX_HP,NULL);
    u32 status = 0;
    SetMonData(mon,MON_DATA_HP,&hp);
    SetMonData(mon,MON_DATA_STATUS,&status);
    // Refresh only the native party-derived fields. Existing traps and other battle volatiles persist.
    Cfru_InitRetailMon(system,ctx,battler,slot);
    for (int i = 0; i < 8; ++i) battle->stages[i] = 6;
    battle->volatileStatus &= ~7u;
    RemapSelection(ctx,battler,battle);
    CfruMegaState *state = State(ctx);
    for (int i=0; i<NELEMS(state->used); ++i) {
        if (state->used[i].mon==mon) state->used[i].mon=NULL;
    }
    for (int i=0; i<NELEMS(state->persistentForm); ++i) {
        if (state->persistentForm[i].mon==mon) state->persistentForm[i].mon=NULL;
    }
    state->copiedAbility[battler] = 0;
    state->illusion[battler].species = 0;
    state->formHpBonus[battler] = 0;
    state->maxTurns[battler] = state->hpMultiplier[battler] = 0;
    Cfru_SetMaxArtwork(battler,0,0,0);
    state->pendingForm &= ~(1<<battler);
    state->mimicryMask &= ~(1<<battler);
    state->endMaxMask &= ~(1<<battler);
    state->devolutionPending |= 1<<battler;
    return TRUE;
}

static void DescribeDevolution(u8 *ctx, int battler) {
    CfruMegaState *state = State(ctx);
    state->devolutionPending &= ~(1<<battler);
    state->devolutionOldTemp = *(int *)(ctx+0x118);
    state->devolutionOldAttacker = *(int *)(ctx+0x64);
    state->devolutionOldTarget = *(int *)(ctx+0x6C);
    *(int *)(ctx+0x118) = battler;
}

BOOL Cfru_DevolveSelfDestruct(void *system, u8 *ctx) {
    // Explosion, Self-Destruct and their derivatives bypass Diamond's regular faint opcode.
    int battler = *(int *)(ctx+0x74);
    if (!Cfru_TryDevolve(system,ctx,battler)) return FALSE;
    DescribeDevolution(ctx,battler);
    *(int *)(ctx+0x74) = 255;
    return TRUE;
}

BOOL Cfru_ShowDevolution(u8 *ctx, int nextCommand) {
    CfruMegaState *state = State(ctx);
    if (!state->devolutionPending) return FALSE;
    for (int i=0; i<4; ++i) {
        int battler=ctx[0x21EC+i];
        if (!(state->devolutionPending & (1<<battler))) continue;
        DescribeDevolution(ctx,battler);
        Cfru_LoadScript(ctx,1,373);
        *(int *)(ctx+0xC)=nextCommand;
        *(int *)(ctx+8)=21;
        return TRUE;
    }
    return FALSE;
}

BOOL Cfru_DevolutionAbility(void *system, u8 *ctx) {
    // The faint controller is between move scripts; native entry abilities may nest safely.
    int script = BattleSystem_TriggerEffectOnSwitch(system,ctx);
    if (script) {
        Cfru_CallScript(ctx,1,script);
        return TRUE;
    }
    CfruMegaState *state = State(ctx);
    *(int *)(ctx+0x118) = state->devolutionOldTemp;
    *(int *)(ctx+0x64) = state->devolutionOldAttacker;
    *(int *)(ctx+0x6C) = state->devolutionOldTarget;
    return FALSE;
}
#endif
