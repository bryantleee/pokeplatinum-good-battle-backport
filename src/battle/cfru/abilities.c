#ifdef CFRU
#include "battle/cfru/engine.h"
#include "constants/charcode.h"
#include "string_gf.h"


// Fields used by these hooks in Diamond's ARM9 battle overlay.
typedef struct {
    u16 species;
    u16 stats[5];
    u16 moves[4];
    u8 beforeStages[0x18 - 0x14];
    u8 stages[8];
    u32 weight;
    u8 types[2];
    u8 form, ability;
    u32 entryFlags;
    u8 pp[4];
    u8 beforeHP[0x4C - 0x30];
    s32 hp;
    u32 maxHp;
    u8 beforeStatus[0x6C - 0x54];
    u32 status;
    u32 status2;
    u32 ot;
    u16 item;
    u8 beforeEffects[0x80 - 0x7A];
    u32 effects;
    u8 beforeTimers[0x88 - 0x84];
    u32 timers;
    u8 beforeFakeOut[0x94 - 0x8C];
    u32 firstTurn;
    u8 beforeDisabledMove[0xA8 - 0x98];
    u16 disabledMove;
    u8 tail[0xC0 - 0xAA];
} CfruBattleMon;

typedef struct {
    s32 physicalDamage;
    int physicalAttacker;
    s32 specialDamage;
    int specialAttacker;
    u8 tail[0x1C - 0x10];
} CfruTurnDamage;

typedef struct {
    u8 beforeAttacker[0x64];
    int attacker;
    int unused68;
    int defender;
    u8 beforeSideEffect[0x88 - 0x70];
    u32 sideEffectType, sideEffectStat;
    u32 unused90;
    int sideEffectBattler;
    u8 beforeMessageMove[0x124 - 0x98];
    u32 messageMove;
    u8 beforeTurns[0x150 - 0x128];
    u32 turns;
    u8 beforeWeather[0x180 - 0x154];
    u32 weather;
    u8 beforeDamage[0x2D8 - 0x184];
    CfruTurnDamage damage[4];
    u8 beforeBattleStatus[0x213C - 0x348];
    u32 battleStatus;
    u32 battleStatus2;
    s32 hpDelta;
    u8 beforeRestore[0x215C - 0x2148];
    s32 hpRestore;
    u32 moveType;
    u8 beforeMoveStatus[0x216C - 0x2164];
    u32 moveStatus;
    u8 beforeMultiHit[0x217C - 0x2170];
    u8 hitsLeft, hitsTotal;
    u8 beforeHitFlags[0x2188 - 0x217E];
    u32 multiHitFlags;
    u8 beforePartySlots[0x219C - 0x218C];
    u8 partySlots[4];
    u8 beforeMons[0x2D40 - 0x21A0];
    CfruBattleMon mons[4];
    u8 beforeCurrentMove[0x3044 - 0x3040];
    u32 currentMove;
} CfruBattleContext;

void BattleMon_CopyToParty(void *system, CfruBattleContext *ctx, int battler);
int Battler_HeldItem(CfruBattleContext *ctx, int battler);
int Battler_HeldItemEffect(CfruBattleContext *ctx, int battler);
int BattleSystem_GetItemData(CfruBattleContext *ctx, int item, int attribute);
int Cfru_HeldProperty(CfruBattleContext *ctx, int battler, int operand);
CfruBattleContext *BattleSystem_GetBattleContext(void *system);
int BattleSystem_GetMaxBattlers(void *system);
u32 *Cfru_ScriptVar(void *bsys, void *ctx, int id);
int BattleMon_Get(CfruBattleContext *ctx, int battler, int field, void *dest);
int Cfru_BasicTypeMulApplies(CfruBattleContext *ctx, int attacker, int target, int row);
extern const u8 gCfruTypeChart[][3];
BOOL Cfru_IsSoundMove(int move);
BOOL Cfru_IsHealingMove(int move);
void Cfru_ParentalBond(CfruBattleContext *ctx);
int Cfru_ReverseStat(CfruBattleContext *ctx, int param);
BOOL Cfru_HitAbility(CfruBattleContext *ctx, int ability, int *script);
BOOL Cfru_SheerForce(CfruBattleContext *ctx);
int Cfru_MovePriority(CfruBattleContext *ctx, int battler, int move);
BOOL Cfru_TryMagicBounce(CfruBattleContext *ctx);
int Cfru_EffectiveAbility(CfruBattleContext *ctx, int battler);
int Cfru_ChangeMoveUserType(CfruBattleContext *ctx);
int Cfru_DamageScript(void *system, CfruBattleContext *ctx);
int Cfru_EndTurnAbility(CfruBattleContext *ctx, int battler, int ability);
BOOL Cfru_LowerMoodyStat(void *context);
int Cfru_DamageNotice(CfruBattleContext *ctx);
BOOL Cfru_KnockoutAbility(void *context, int fainted, int holder);
int Cfru_BerryEffectItem(CfruBattleContext *ctx, int battler, int item);
int Cfru_AIAbilityScore(void *context, int attacker, int target, int move, int score);
extern const u32 gCfruBattleContextSize;
int Cfru_SwitchTerrain(CfruBattleContext *ctx, int battler, int ability);
static CfruMegaState *ExtendedState(CfruBattleContext *ctx);
void Cfru_LoadScript(void *context, int archive, int script);
void Cfru_UpdateGas(void *system, CfruBattleContext *ctx);
int BattleSystem_TriggerEffectOnSwitch(void *system, void *ctx);
BOOL Cfru_SafetyGoggles(CfruBattleContext *ctx, int battler);
BOOL Cfru_VestBlocks(CfruBattleContext *ctx, int battler, int move);
int Cfru_ContactAbility(CfruBattleContext *ctx, int ability);
int Cfru_DefensiveStat(CfruBattleContext *ctx, int attacker, int defender, int stat, int category);
BOOL Battler_SubstituteWasHit(CfruBattleContext *ctx, int battler);
BOOL Cfru_HeldItemAfterHit(CfruBattleContext *ctx, int *script, BOOL substitute);
int Battler_SlotForMove(CfruBattleMon *mon, u16 move);
int Battler_Ability(CfruBattleContext *ctx, int battler);
struct Pokemon *BattleSystem_GetPartyPokemon(void *battleSystem, int battler, int slot);
BOOL Cfru_TryDisableMove(CfruBattleContext *ctx, int battler, u16 move);
BOOL Cfru_TryCursedBody(CfruBattleContext *ctx, u32 *script);
void Cfru_OnSwitchOut(void *battleSystem, CfruBattleContext *ctx, int battler);

BOOL Battler_IgnorableAbility(CfruBattleContext *ctx, int attacker, int target, int ability);
int BattleSystem_CountAbility(void *bsys, CfruBattleContext *ctx, int check, int source, int ability);
int Cfru_MoveType(CfruBattleContext *ctx, int move, int dynamicType, int ability, int attacker);
int Cfru_ActiveMoveType(CfruBattleContext *ctx, int attacker);
int Cfru_AbilityImmunity(CfruBattleContext *ctx, int attacker, int target, int type);
int Cfru_AbilityMovePower(CfruBattleContext *ctx, int move, int power, int type, int attacker, void *bsys);
int Cfru_AbilityDamage(CfruBattleContext *ctx, int attacker, int defender, int damage, int move, int type);
BOOL Cfru_TrySturdy(CfruBattleContext *ctx);

enum {
    TRAIT_PULSE = 1, TRAIT_BITE = 2, TRAIT_BALL = 4, TRAIT_POWDER = 8,
    TRAIT_SOUND = 16, TRAIT_KEEP_TYPE = 32, TRAIT_SHEER_FORCE = 64, TRAIT_TRIAGE = 128, TRAIT_NO_PARENTAL_BOND = 256, TRAIT_SUBSTITUTE_BYPASS = 512
};

static const u16 sMoveTraits[CFRU_LAST_MOVE + 1] = {
#include "cfru_move_traits.inc"
};

static void RevealAbility(CfruBattleContext *ctx, int battler, int ability) {
    Cfru_QueueAbilityPopup(ctx, battler, ability);
    ((u8 *)ctx)[0x390 + battler] = ability > 255 ? ctx->mons[battler].ability : (u8)ability; // Diamond's trainer AI ability history
}

static int MoveTraits(int move) {
    return (u32)move <= CFRU_LAST_MOVE ? sMoveTraits[move] : TRAIT_KEEP_TYPE;
}

BOOL Cfru_IsSoundMove(int move) {
    return (MoveTraits(move) & TRAIT_SOUND) != 0;
}

BOOL Cfru_IsHealingMove(int move) {
    return (MoveTraits(move) & TRAIT_TRIAGE) != 0;
}

static const MoveTable *MoveData(CfruBattleContext *ctx, int move) {
    return &((const MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move];
}

BOOL Cfru_BypassesSubstitute(CfruBattleContext *ctx, int target);
BOOL Cfru_BypassesBarrier(CfruBattleContext *ctx, int target);
u32 Cfru_AbilityScreens(CfruBattleContext *ctx, int defender, u32 screens, int attacker);

BOOL Cfru_BypassesSubstitute(CfruBattleContext *ctx, int target) {
    int move = (int)ctx->currentMove;
    if (!move || ctx->attacker == target || (unsigned)ctx->attacker >= 4) return FALSE;
    if (MoveTraits(move) & (TRAIT_SOUND | TRAIT_SUBSTITUTE_BYPASS)) return TRUE;
    return move != MOVE_TRANSFORM && move != MOVE_SKY_DROP
        && Battler_Ability(ctx, ctx->attacker) == ABILITY_INFILTRATOR;
}

BOOL Cfru_BypassesBarrier(CfruBattleContext *ctx, int target) {
    return (unsigned)target < 4 && (unsigned)ctx->attacker < 4 && ((ctx->attacker ^ target) & 1)
        && Battler_Ability(ctx, ctx->attacker) == ABILITY_INFILTRATOR;
}

u32 Cfru_AbilityScreens(CfruBattleContext *ctx, int defender, u32 screens, int attacker) {
    screens = Cfru_ActiveScreens(ctx, defender, screens);
    if (((defender ^ attacker) & 1) && Battler_Ability(ctx, attacker) == ABILITY_INFILTRATOR)
        screens &= ~3u;
    return screens;
}

static const u8 sCanEvolve[] = {
#include "cfru_eviolite.inc"
};

BOOL Cfru_SheerForce(CfruBattleContext *ctx) {
    return (MoveTraits((int)ctx->currentMove) & TRAIT_SHEER_FORCE)
        && Battler_Ability(ctx, ctx->attacker) == ABILITY_SHEER_FORCE;
}

static int HiddenPowerType(const CfruBattleMon *mon) {
    unsigned ivs = *(const u32 *)((const u8 *)mon + 0x14);
    unsigned bits = 0;
    for (int i = 0; i < 6; ++i) bits |= ((ivs >> (5 * i)) & 1) << i;
    int type = TYPE_FIGHTING + 15 * bits / 63;
    return type >= TYPE_MYSTERY ? type + 1 : type;
}

static BOOL GrassDashMove(CfruBattleContext *ctx, int battler, int move) {
    int type = MoveData(ctx,move)->type;
    if (move == MOVE_HIDDEN_POWER) type = HiddenPowerType(&ctx->mons[battler]);
    if (move == MOVE_JUDGMENT && Battler_HeldItem(ctx,battler) == ITEM_MEADOW_PLATE) type = TYPE_GRASS;
    if (move == MOVE_NATURAL_GIFT) {
        int item = Battler_HeldItem(ctx,battler);
        if (ItemIdIsBerry((u16)item)) type = BattleSystem_GetItemData(ctx,item,ITEMATTR_NATURAL_GIFT_TYPE);
    }
    return Cfru_FieldMoveType(ctx,move,battler,type) == TYPE_GRASS;
}

static BOOL TailMove(int move) {
    switch (move) {
    case MOVE_TAIL_WHIP: case MOVE_IRON_TAIL: case MOVE_TAIL_GLOW: case MOVE_POISON_TAIL:
    case MOVE_AQUA_TAIL: case MOVE_DRAGON_TAIL: case MOVE_TAIL_SLAP: return TRUE;
    default: return FALSE;
    }
}

static BOOL DrillMove(int move) {
    return move == MOVE_DRILL_PECK || move == MOVE_HORN_DRILL || move == MOVE_DRILL_RUN;
}

int Cfru_MovePriority(CfruBattleContext *ctx, int battler, int move) {
    if (!move) return 0;
    const MoveTable *data = MoveData(ctx, move);
    int priority = data->priority;
    switch (Battler_Ability(ctx, battler)) {
    case ABILITY_GRASS_DASH:
        if (GrassDashMove(ctx,battler,move)) ++priority;
        break;
    case ABILITY_SLIPPERY_TAIL:
        if (TailMove(move)) ++priority;
        break;
    case ABILITY_PRANKSTER:
        if (data->class == CLASS_STATUS) ++priority;
        break;
    case ABILITY_GALE_WINGS:
        if (data->type == TYPE_FLYING && (u32)ctx->mons[battler].hp == ctx->mons[battler].maxHp) ++priority;
        break;
    case ABILITY_TRIAGE:
        if (MoveTraits(move) & TRAIT_TRIAGE) priority += 3;
        break;
    }
    if (move == MOVE_GRASSY_GLIDE && (ctx->weather & (1 << 20)) && Cfru_IsGrounded(ctx, battler)) ++priority;
    return priority;
}

BOOL Cfru_TryMagicBounce(CfruBattleContext *ctx) {
    return ctx->defender < 4 && ctx->attacker != ctx->defender && !(ctx->battleStatus & (1 << 20))
        && !(ctx->battleStatus2 & (1 << 3)) && (MoveData(ctx, (int)ctx->currentMove)->flags & 4)
        && Battler_IgnorableAbility(ctx, ctx->attacker, ctx->defender, ABILITY_MAGIC_BOUNCE);
}

static BOOL FixedWeather(CfruBattleContext *ctx) {
    return ExtendedState(ctx)->primalWeather || (Cfru_CircusFlags() & (31u << 4));
}

static void ClearWeather(CfruBattleContext *ctx) {
    ctx->weather &= ~0x80FFu;
    *(u32 *)((u8 *)ctx + 0x184) = 0;
}

static int EvaporateRain(CfruBattleContext *ctx, int battler, BOOL entering) {
    if (!(ctx->weather & 3) || Battler_HeldItem(ctx,battler) == ITEM_UTILITY_UMBRELLA) return 0;
    if (FixedWeather(ctx)) return entering && ExtendedState(ctx)->primalWeather ? 376 : 0;
    ClearWeather(ctx);
    RevealAbility(ctx,battler,ABILITY_EVAPORATE);
    if (ctx->mons[battler].stages[4] >= 12) return 375;
    ++ctx->mons[battler].stages[4];
    return 374;
}

BOOL Cfru_BlockNewRain(void *context) {
    CfruBattleContext *ctx = context;
    if ((ctx->weather & 3) || FixedWeather(ctx)) return FALSE;
    for (int battler = 0; battler < 4; ++battler) {
        if (ctx->mons[battler].hp > 0 && !(((u8 *)ctx)[0x3108] & (1u << battler))
            && Battler_Ability(ctx,battler) == ABILITY_EVAPORATE
            && Battler_HeldItem(ctx,battler) != ITEM_UTILITY_UMBRELLA) {
            ClearWeather(ctx);
            RevealAbility(ctx,battler,ABILITY_EVAPORATE);
            return TRUE;
        }
    }
    return FALSE;
}

int Cfru_StormDrainScan(void *system, CfruBattleContext *ctx, int mode, int source, int ability);
int Cfru_StormDrainScan(void *system, CfruBattleContext *ctx, int mode, int source, int ability) {
    return BattleSystem_CountAbility(system,ctx,mode,source,ability)
        || BattleSystem_CountAbility(system,ctx,mode,source,ABILITY_EVAPORATE);
}

int Cfru_StormDrainAbility(CfruBattleContext *ctx, int battler);
int Cfru_StormDrainAbility(CfruBattleContext *ctx, int battler) {
    int ability = Battler_Ability(ctx,battler);
    return ability == ABILITY_EVAPORATE ? ABILITY_STORM_DRAIN : ability;
}

int Cfru_SwitchTerrain(CfruBattleContext *ctx, int battler, int ability) {
    int type;
    RevealAbility(ctx, battler, ability);
    int formScript = Cfru_FormOnEntry(ctx,battler,ability);
    if (formScript) return formScript;
    switch (ability) {
    case ABILITY_EVAPORATE: return EvaporateRain(ctx,battler,TRUE);
    case ABILITY_CURIOUS_MEDICINE: {
        CfruBattleMon *partner = &ctx->mons[battler ^ 2];
        if (partner->hp <= 0 || (((u8 *)ctx)[0x3108] & (1 << (battler ^ 2)))) return 0;
        for (int stat = 1; stat <= 7; ++stat) partner->stages[stat] = 6;
        return 345;
    }
    case ABILITY_IMPOSTER: {
        int target = battler ^ 1;
        if (!ctx->mons[target].hp || ExtendedState(ctx)->illusion[target].species || (ctx->mons[battler].status2 & (1 << 21))
            || (ctx->mons[target].status2 & ((1 << 21) | (1 << 24)))
            || (ctx->mons[target].effects & 0x200400C0)) return 0;
        CfruMegaState *state = ExtendedState(ctx);
        state->previousAbilityAttacker = (u8)ctx->attacker;
        state->previousAbilityTarget = (u8)ctx->defender;
        ctx->attacker = battler;
        ctx->defender = target;
        return 349;
    }
    case ABILITY_MIMICRY: Cfru_Mimicry(ctx); return 0;
    case ABILITY_SCREEN_CLEANER: Cfru_ClearScreens(ctx); return 345;
    case ABILITY_PASTEL_VEIL: {
        BOOL changed = FALSE;
        for (int target = battler & 1; target < 4; target += 2) {
            if (!ctx->mons[target].hp || !(ctx->mons[target].status & 0x88)) continue;
            ctx->mons[target].status &= ~0xF88u;
            if (ExtendedState(ctx)->system)
                BattleMon_CopyToParty(ExtendedState(ctx)->system,ctx,target);
            changed = TRUE;
        }
        return changed ? 345 : 0;
    }
    case ABILITY_INTREPID_SWORD: case ABILITY_DAUNTLESS_SHIELD:
        ctx->sideEffectType = 3;
        ctx->sideEffectBattler = battler;
        ctx->sideEffectStat = ability == ABILITY_INTREPID_SWORD ? 15 : 16;
        return ctx->mons[battler].stages[ability == ABILITY_INTREPID_SWORD ? 1 : 2] < 12 ? 320 : 0;
    case ABILITY_NEUTRALIZING_GAS:
        ExtendedState(ctx)->gasStage = 1;
        return 334;
    case ABILITY_ELECTRIC_SURGE: type = TYPE_ELECTRIC; break;
    case ABILITY_GRASSY_SURGE: type = TYPE_GRASS; break;
    case ABILITY_MISTY_SURGE: type = TYPE_FAIRY; break;
    case ABILITY_PSYCHIC_SURGE: type = TYPE_PSYCHIC; break;
    default: return 0;
    }
    int turns = Battler_HeldItem(ctx, battler) == ITEM_TERRAIN_EXTENDER ? 8 : 5;
    return Cfru_SetTerrain(ctx, type, turns) ? 317 : 0;
}

static BOOL ActiveGas(CfruBattleContext *ctx) {
    const u8 absent = *((u8 *)ctx + 0x3108);
    for (int i = 0; i < 4; ++i)
        if (!(absent & (1 << i)) && ctx->mons[i].hp > 0 && ctx->mons[i].ability == ABILITY_NEUTRALIZING_GAS
            && !(ctx->mons[i].effects & (1 << 21))) return TRUE;
    return FALSE;
}

static BOOL GasImmune(const CfruBattleMon *mon) {
    switch (mon->ability) {
    case ABILITY_MULTITYPE: case ABILITY_DISGUISE: case ABILITY_RKS_SYSTEM:
    case ABILITY_BATTLE_BOND: case ABILITY_STANCE_CHANGE: case ABILITY_POWER_CONSTRUCT:
    case ABILITY_SCHOOLING: case ABILITY_SHIELDS_DOWN: case ABILITY_GULP_MISSILE:
    case ABILITY_ICE_FACE: case ABILITY_HUNGER_SWITCH: case ABILITY_COMATOSE: return TRUE;
    case ABILITY_UNNERVE: return mon->species == SPECIES_CALYREX && (mon->form & 31);
    default: return FALSE;
    }
}

static int CopiedAbility(CfruBattleContext *ctx, int battler) {
    CfruMegaState *state = ExtendedState(ctx);
    return state->copiedAbilityByte[battler] == ctx->mons[battler].ability ? state->copiedAbility[battler] : 0;
}

int Cfru_RawBattleAbility(void *context, int battler) {
    CfruBattleContext *ctx = context;
    const CfruBattleMon *mon = &ctx->mons[battler];
    int copied = CopiedAbility(ctx,battler);
    return copied ? copied : Cfru_AbilityMessage(mon->species,mon->ability,mon->form & 31);
}

static void SetBattleAbility(CfruBattleContext *ctx, int battler, int message) {
    CfruMegaState *state = ExtendedState(ctx);
    u8 raw = (u8)Cfru_AbilityStorageByte(message);
    state->copiedAbility[battler] = (u16)message;
    state->copiedAbilityByte[battler] = raw;
    ctx->mons[battler].ability = raw;
}

void BattleMon_Set(void *ctx, int battler, int field, int *value);
void Cfru_WriteScriptMonData(void *context, int battler, int field, int *value);
void Cfru_WriteScriptMonData(void *context, int battler, int field, int *value) {
    if (field != 26) {
        BattleMon_Set(context,battler,field,value);
        return;
    }
    CfruBattleContext *ctx = context;
    SetBattleAbility(ctx,battler,*value);
    ((u8 *)ctx)[0x390 + battler] = ctx->mons[battler].ability;
}

// The stock getter also makes Levitate ineffective under Gravity and Ingrain.
int Cfru_EffectiveAbility(CfruBattleContext *ctx, int battler) {
    const CfruBattleMon *mon = &ctx->mons[battler];
    int ability = mon->ability;
    if (!ability || GasImmune(mon)) return ability;
    if (mon->effects & (1 << 21)) return ABILITY_NONE;
    if (ability == ABILITY_NEUTRALIZING_GAS) return ability;
    if (ActiveGas(ctx)) return ABILITY_NONE;
    if (ability == ABILITY_LEVITATE && ((mon->effects & (1 << 10)) || (ctx->weather & 0x7000))) return ABILITY_NONE;
    int copied = CopiedAbility(ctx,battler);
    if (copied) return (copied >= 270 && copied <= 279) ||
        (copied >= ABILITY_SHARPNESS && copied <= ABILITY_PORTAL_POWER) ? copied : ability;
    if (ability == ABILITY_STORM_DRAIN || ability == ABILITY_MERCILESS ||
        ability == ABILITY_GALE_WINGS || ability == ABILITY_FILTER)
        return Cfru_AbilityMessage(mon->species,ability,mon->form & 31);
    if (ability==ABILITY_TOUGH_CLAWS && Cfru_AbilityMessage(mon->species,ability,mon->form & 31)==ABILITY_SHARPNESS)
        return ABILITY_SHARPNESS;
    if (ability == ABILITY_LIGHTNING_ROD || ability == ABILITY_PRESSURE ||
        ability == ABILITY_INNER_FOCUS || ability == ABILITY_GLUTTONY)
        return Cfru_AbilityMessage(mon->species, ability, mon->form & 31);
    return ability;
}

BOOL Cfru_QuickDraw(CfruBattleContext *ctx, int battler, int move);
BOOL Cfru_QuickDraw(CfruBattleContext *ctx, int battler, int move) {
    if (!move || ctx->mons[battler].hp <= 0 || MoveData(ctx,move)->class == CLASS_STATUS ||
        Battler_Ability(ctx,battler) != ABILITY_QUICK_DRAW) return FALSE;
    // Diamond generates one 16-bit roll for each battler each turn. Use the
    // high bits so Quick Draw and the native Quick Claw roll can both activate.
    unsigned roll = ((u16 *)((u8 *)ctx + 0x310C))[battler];
    return (roll >> 3) % 100 < 30;
}

BOOL BattleSystem_AnyReplacementMons(void *system, CfruBattleContext *ctx, int battler); // has an eligible switch-in
int BattleSystem_GetBattleType(void *system);
void Cfru_CheckHealthThreshold(CfruBattleContext *ctx, int battler);
void Cfru_CheckHealthThreshold(CfruBattleContext *ctx, int battler) {
    CfruBattleMon *mon = &ctx->mons[battler];
    int remaining = mon->hp + ctx->hpRestore;
    if (remaining <= 0 || remaining > (int)mon->maxHp / 2 || mon->hp <= (int)mon->maxHp / 2) return;
    int ability = Battler_Ability(ctx,battler);
    if (ability != ABILITY_WIMP_OUT && ability != ABILITY_EMERGENCY_EXIT) return;
    CfruMegaState *state = ExtendedState(ctx);
    if (state->raidStars || state->maxTurns[battler]) return;
    state->emergencyExit |= 1 << battler;
    state->emergencySlot[battler] = ctx->partySlots[battler];
}

struct Party *BattleSystem_GetParty(void *system, int battler);

static BOOL CanUseSwitchItem(CfruBattleContext *ctx, void *system, int holder, int target, int item) {
    if (!ctx->mons[holder].hp || !ctx->mons[target].hp) return FALSE;
    BOOL trainer = (BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER) != 0;
    if (!trainer && (holder & 1)) return FALSE;
    if (item == ITEM_RED_CARD && !trainer && (target & 1)) return TRUE;
    return BattleSystem_AnyReplacementMons(system,ctx,target);
}

static void QueueSwitchItem(CfruBattleContext *ctx, int holder, int item) {
    CfruMegaState *state = ExtendedState(ctx);
    int source = item == ITEM_RED_CARD ? ctx->attacker : holder;
    if (!CanUseSwitchItem(ctx,state->system,holder,source,item)) return;
    state->switchItemMask |= 1 << holder;
    state->switchItemSource[holder] = (u8)source;
    state->switchItemSlot[holder] = ctx->partySlots[holder];
    state->switchItemSourceSlot[holder] = ctx->partySlots[source];
}

static int NextSwitchItem(void *system, CfruBattleContext *ctx) {
    CfruMegaState *state = ExtendedState(ctx);
    int selected = -1, priority = 4, speed = -1;
    const int *speeds = (const int *)((u8 *)ctx + 0x21F0);
    for (int holder = 0; holder < 4; ++holder) {
        if (!(state->switchItemMask & (1 << holder))) continue;
        int target = state->switchItemSource[holder];
        int item = Battler_HeldItem(ctx,holder);
        if (item < ITEM_RED_CARD || item > ITEM_EJECT_PACK || state->switchItemSlot[holder] != ctx->partySlots[holder]
            || state->switchItemSourceSlot[holder] != ctx->partySlots[target]
            || !CanUseSwitchItem(ctx,system,holder,target,item)) continue;
        int order = item == ITEM_EJECT_BUTTON ? 0 : item == ITEM_RED_CARD ? 1 : 2;
        if (order < priority || (order == priority && speeds[holder] > speed)) {
            selected = holder;
            priority = order;
            speed = speeds[holder];
        }
    }
    return selected;
}

static int StartSwitchItem(void *system, CfruBattleContext *ctx) {
    CfruMegaState *state = ExtendedState(ctx);
    int holder = NextSwitchItem(system,ctx);
    state->switchItemMask = 0;
    if (holder < 0) return 0;
    int item = ctx->mons[holder].item;
    state->switchItemHolder = (u8)holder;
    state->switchItemAttacker = (u8)ctx->attacker;
    state->switchItemTarget = (u8)ctx->defender;
    *Cfru_ScriptVar(system,ctx,19) = holder;
    *Cfru_ScriptVar(system,ctx,20) = holder;
    return item == ITEM_RED_CARD ? 372 : 371;
}

BOOL Cfru_SwitchItemAction(void *system, void *context, int action) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    int holder = state->switchItemHolder;
    if (action == 125) {
        // Pivot subscript 175 runs before the normal held-item controller.
        int ignored;
        if (!state->switchItemMask && ctx->defender < 4 && ctx->attacker != ctx->defender) {
            int item = ctx->mons[ctx->defender].item;
            if (item == ITEM_EJECT_BUTTON || item == ITEM_RED_CARD)
                Cfru_HeldItemAfterHit(ctx,&ignored,Battler_SubstituteWasHit(ctx,ctx->defender));
        }
        return state->switchItemMask && NextSwitchItem(system,ctx) >= 0;
    }
    if (action == 127) {
        ctx->attacker = state->switchItemAttacker;
        ctx->defender = state->switchItemTarget;
        return TRUE;
    }
    if (action == 128) return ctx->mons[holder].item == ITEM_EJECT_PACK;
    int target = state->switchItemSource[holder];
    if (state->maxTurns[target] || (target == 1 && state->raidStars) || (ctx->mons[target].effects & (1 << 10))
        || Battler_Ability(ctx,target) == ABILITY_SUCTION_CUPS) return FALSE;
    if (BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER) {
        struct Party *party = BattleSystem_GetParty(system,target);
        int ally = target ^ 2;
        BOOL shared = ally < BattleSystem_GetMaxBattlers(system) && BattleSystem_GetParty(system,ally) == party;
        int slots[PARTY_SIZE], count = 0;
        for (int i = 0; i < Party_GetCount(party); ++i) {
            if (i == ctx->partySlots[target] || (shared && i == ctx->partySlots[ally])) continue;
            struct Pokemon *mon = Party_GetMonByIndex(party,i);
            if (GetMonData(mon,MON_DATA_SPECIES,NULL) && !GetMonData(mon,MON_DATA_IS_EGG,NULL)
                && GetMonData(mon,MON_DATA_HP,NULL)) slots[count++] = i;
        }
        if (!count) return FALSE;
        ((u8 *)ctx)[0x21A0 + target] = (u8)slots[LCRandom() % count];
    }
    ctx->attacker = holder;
    ctx->defender = target;
    return TRUE;
}

void Cfru_UpdateGas(void *system, CfruBattleContext *ctx) {
    CfruMegaState *state = ExtendedState(ctx);
    if (!state->gasStage && !state->cheekPouch && !state->emergencyExit && !state->switchItemMask) return;
    int *controller = (int *)((u8 *)ctx + 8);
    // Run at the boundary between actions, before a new selection or weather
    // step. The rest of a faint/switch script retains its native message data.
    if (*controller != 4 && *controller != 7 && *controller != 8 && *controller != 9) return;
    int script;
    if (state->switchItemMask) {
        script = StartSwitchItem(system,ctx);
        if (!script) return;
    } else if (state->cheekPouch) {
        int holder;
        for (holder = 0; !(state->cheekPouch & (1 << holder)); ++holder) {}
        state->cheekPouch &= ~(1 << holder);
        CfruBattleMon *mon = &ctx->mons[holder];
        if (mon->hp <= 0 || (u32)mon->hp >= mon->maxHp || (mon->effects & (1 << 25))
            || Battler_Ability(ctx,holder) != ABILITY_CHEEK_POUCH) return;
        *(int *)((u8 *)ctx+0x118) = holder;
        ctx->hpRestore = (int)mon->maxHp / 3;
        if (!ctx->hpRestore) ctx->hpRestore = 1;
        RevealAbility(ctx,holder,ABILITY_CHEEK_POUCH);
        script = 355;
    } else if (state->emergencyExit) {
        int holder;
        for (holder = 0; !(state->emergencyExit & (1 << holder)); ++holder) {}
        state->emergencyExit &= ~(1 << holder);
        CfruBattleMon *mon = &ctx->mons[holder];
        int ability = Battler_Ability(ctx,holder);
        if (!mon->hp || mon->hp > (int)mon->maxHp / 2 || state->emergencySlot[holder] != ctx->partySlots[holder]
            || (ability != ABILITY_WIMP_OUT && ability != ABILITY_EMERGENCY_EXIT)) return;
        BOOL trainer = (BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER) != 0;
        if (trainer && !BattleSystem_AnyReplacementMons(system,ctx,holder)) return;
        *Cfru_ScriptVar(system,ctx,19) = (u32)holder;
        RevealAbility(ctx,holder,ability);
        script = trainer ? 362 : 363;
    } else if (state->gasStage == 1) {
        if (ActiveGas(ctx)) return;
        for (int i = 0; i < 4; ++i) {
            CfruBattleMon *mon = &ctx->mons[i];
            if (mon->hp > 0 && !GasImmune(mon) && mon->ability != ABILITY_UNNERVE && !(mon->effects & (1 << 21)))
                mon->entryFlags &= ~0x7FFU;
        }
        state->gasStage = 2;
        script = 344;
    } else {
        script = BattleSystem_TriggerEffectOnSwitch(system, ctx);
        if (!script) {
            state->gasStage = 0;
            return;
        }
    }
    Cfru_LoadScript(ctx, 1, script);
    controller[1] = *controller;
    *controller = 21;
}

int Cfru_ChangeMoveUserType(CfruBattleContext *ctx) {
    int move = (int)ctx->currentMove;
    if (Cfru_QuickDraw(ctx,ctx->attacker,move)) RevealAbility(ctx,ctx->attacker,ABILITY_QUICK_DRAW);
    int formScript = Cfru_FormBeforeMove(ctx,ctx->attacker,move);
    if (formScript) return formScript;
    if (Battler_Ability(ctx, ctx->attacker) != ABILITY_PROTEAN || (ctx->moveStatus & (1 << 6))) return 0;
    switch (move) {
    case MOVE_NONE: case MOVE_STRUGGLE: case MOVE_ASSIST: case MOVE_COPYCAT:
    case MOVE_ME_FIRST: case MOVE_METRONOME: case MOVE_MIRROR_MOVE: case MOVE_NATURE_POWER:
    case MOVE_SLEEP_TALK: return 0;
    }
    CfruBattleMon *mon = &ctx->mons[ctx->attacker];
    int type = Cfru_ActiveMoveType(ctx, ctx->attacker);
    if (!ctx->moveType && move == MOVE_HIDDEN_POWER) type = HiddenPowerType(mon);
    if (mon->types[0] == type && mon->types[1] == type) return 0;
    RevealAbility(ctx, ctx->attacker, ABILITY_PROTEAN);
    mon->types[0] = mon->types[1] = (u8)type;
    return Cfru_RawBattleAbility(ctx,ctx->attacker) == 256 ? 333 : 332;
}

static CfruMegaState *ExtendedState(CfruBattleContext *ctx) {
    return (CfruMegaState *)((u8 *)ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
}

void Cfru_RestoreDisguise(void *context, int battler, struct Pokemon *mon) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    for (int i = 0; i < NELEMS(state->brokenDisguises); i++) {
        if (!state->brokenDisguises[i]) break;
        if (state->brokenDisguises[i] == mon) {
            ctx->mons[battler].form |= 1;
            break;
        }
    }
}

int Cfru_DamageScript(void *system, CfruBattleContext *ctx) {
    CfruBattleMon *mon = &ctx->mons[ctx->defender];
    if (ctx->hpDelta < 0 && ctx->attacker != ctx->defender &&
        (!(mon->status2 & (1u << 24)) || Cfru_BypassesSubstitute(ctx,ctx->defender)) &&
        Cfru_BreakIllusion(system,(u8 *)ctx,ctx->defender)) ExtendedState(ctx)->illusionNotice = TRUE;
    int formScript = Cfru_BlockFormDamage(ctx,ctx->defender,(int)ctx->currentMove);
    if (formScript) return formScript;
    if (mon->species != SPECIES_MIMIKYU || (mon->form & 31) || (mon->status2 & (1 << 21))
        || ((mon->status2 & (1 << 24)) && !Cfru_BypassesSubstitute(ctx, ctx->defender))
        || ctx->hpDelta >= 0 || ctx->attacker == ctx->defender || mon->hp <= 0
        || !Battler_IgnorableAbility(ctx, ctx->attacker, ctx->defender, ABILITY_DISGUISE)) return 2;
    CfruMegaState *state = ExtendedState(ctx);
    struct Pokemon *original = BattleSystem_GetPartyPokemon(system, ctx->defender, ctx->partySlots[ctx->defender]);
    for (int i = 0; i < NELEMS(state->brokenDisguises); i++) {
        if (!state->brokenDisguises[i]) {
            state->brokenDisguises[i] = original;
            break;
        }
    }
    RevealAbility(ctx, ctx->defender, ABILITY_DISGUISE);
    state->disguiseNotice = TRUE;
    mon->form |= 1;
    // Upstream computes the cost from current non-Dynamax HP.
    int factor = state->hpMultiplier[ctx->defender];
    int hp = factor > 1 ? (mon->hp + factor - 1) / factor : mon->hp;
    ctx->hpDelta = -(hp >= 8 ? hp / 8 : 1);
    return 331;
}

int Cfru_EndTurnAbility(CfruBattleContext *ctx, int battler, int ability) {
    CfruBattleMon *mon = &ctx->mons[battler];
    if (!mon->hp) return 0;
    int formScript = Cfru_FormEndTurn(ctx,battler,ability);
    if (formScript) return formScript;
    switch (ability) {
    case ABILITY_EVAPORATE: return EvaporateRain(ctx,battler,FALSE);
    case ABILITY_ZEN_MODE:
        if (Cfru_UpdateZenMode(ctx,battler)) { RevealAbility(ctx,battler,ability); return 342; }
        return 0;
    case ABILITY_BALL_FETCH: {
        CfruMegaState *state = ExtendedState(ctx);
        if ((battler & 1) || mon->item || !state->failedBall) return 0;
        *(u32 *)((u8 *)ctx+0x128) = state->failedBall;
        *(int *)((u8 *)ctx+0x118) = battler;
        state->failedBall = 0;
        RevealAbility(ctx,battler,ability);
        return 356;
    }
    case ABILITY_HEALER: {
        CfruBattleMon *ally = &ctx->mons[battler ^ 2];
        if (!ally->hp || !(ally->status & 0xFF) || LCRandom() % 100 >= 30) return 0;
        *(int *)((u8 *)ctx + 0x118) = battler ^ 2;
        RevealAbility(ctx, battler, ability);
        return 338;
    }
    case ABILITY_HARVEST: {
        u16 *recycle = (u16 *)((u8 *)ctx + 0x3124) + battler;
        if (mon->item || *recycle < FIRST_BERRY_IDX || *recycle > LAST_BERRY_IDX) return 0;
        BOOL sunny = (ctx->weather & 0x30) != 0;
        for (int i = 0; sunny && i < 4; ++i) {
            if (!ctx->mons[i].hp) continue;
            int suppress = Battler_Ability(ctx, i);
            if (suppress == ABILITY_CLOUD_NINE || suppress == ABILITY_AIR_LOCK) sunny = FALSE;
        }
        if (!sunny && (LCRandom() & 1)) return 0;
        *(u32 *)((u8 *)ctx + 0x128) = *recycle;
        *(int *)((u8 *)ctx + 0x118) = battler;
        *recycle = 0;
        RevealAbility(ctx, battler, ability);
        return 339;
    }
    case ABILITY_MOODY: {
        u8 high[5], low[5];
        int up = 0, down = 0;
        for (int stat = 1; stat <= 5; ++stat) {
            if (mon->stages[stat] < 12) high[up++] = (u8)stat;
            if (mon->stages[stat]) low[down++] = (u8)stat;
        }
        // Preserve the only available decrease when another stat can rise.
        if (down == 1 && up > 1) {
            for (int i = 0; i < up; ++i) {
                if (high[i] == low[0]) { high[i] = high[--up]; break; }
            }
        }
        int raise = up ? high[LCRandom() % up] : 0;
        if (raise) {
            for (int i = 0; i < down; ++i) {
                if (low[i] == raise) { low[i] = low[--down]; break; }
            }
        }
        int lower = down ? 21 + low[LCRandom() % down] : 0;
        ctx->sideEffectType = 3;
        ctx->sideEffectBattler = battler;
        ctx->sideEffectStat = raise ? 38 + raise : lower;
        ExtendedState(ctx)->moodyLower = (u8)(raise ? lower : 0);
        RevealAbility(ctx, battler, ability);
        return 340;
    }
    }
    return 0;
}

BOOL Cfru_LowerMoodyStat(void *context) {
    CfruBattleContext *ctx = context;
    int change = ExtendedState(ctx)->moodyLower;
    if (!change) return FALSE;
    ctx->sideEffectStat = change;
    ExtendedState(ctx)->moodyLower = 0;
    return TRUE;
}

int Cfru_BerryEffectItem(CfruBattleContext *ctx, int battler, int item) {
    if (!ItemIdIsBerry((u16)item)) return item;
    for (int enemy = (battler & 1) ^ 1; enemy < 4; enemy += 2) {
        if (ctx->mons[enemy].hp && Battler_Ability(ctx, enemy) == ABILITY_UNNERVE) return ITEM_NONE;
    }
    return item;
}

BOOL Cfru_KnockoutAbility(void *context, int fainted, int holder) {
    CfruBattleContext *ctx = context;
    CfruBattleMon *mon = &ctx->mons[holder];
    if (!mon->hp || holder == fainted || ctx->mons[fainted].hp) return FALSE;
    int ability = Battler_Ability(ctx, holder);
    int stat = 4;
    if (ability != ABILITY_SOUL_HEART) {
        if (holder != ctx->attacker || fainted != ctx->defender || (ctx->moveStatus & 0x801FDA49)) return FALSE;
        CfruTurnDamage *hit = &ctx->damage[fainted];
        if (!(hit->physicalDamage && hit->physicalAttacker == holder) && !(hit->specialDamage && hit->specialAttacker == holder)) return FALSE;
        if (ability == ABILITY_MOXIE) {
            int name = Cfru_RawBattleAbility(ctx,holder);
            stat = name == 265 || name == 297 ? 4 : 1;
        }
        else if (ability == ABILITY_UNNERVE && mon->species == SPECIES_CALYREX && (mon->form & 31))
            stat = (mon->form & 31) == 1 ? 1 : 4;
        else if (ability == ABILITY_BEAST_BOOST) {
            static const u8 order[] = {1,2,4,5,3};
            stat = order[0];
            for (int i = 1; i < NELEMS(order); ++i)
                if (mon->stats[order[i] - 1] > mon->stats[stat - 1]) stat = order[i];
        } else return FALSE;
    }
    if (mon->stages[stat] >= 12) return FALSE;
    ctx->sideEffectType = 3;
    RevealAbility(ctx, holder, ability);
    ctx->sideEffectBattler = holder;
    ctx->sideEffectStat = 14 + stat;
    return TRUE;
}

int Cfru_DamageNotice(CfruBattleContext *ctx) {
    CfruMegaState *state = ExtendedState(ctx);
    int script = state->disguiseNotice ? 331 : 2;
    if (state->illusionNotice) script = 357;
    state->disguiseNotice = state->illusionNotice = FALSE;
    return script;
}

static BOOL CanFollowUp(CfruBattleContext *ctx, int attacker, int defender, int move) {
    if (!move || move > CFRU_LAST_MOVE || (MoveTraits(move) & TRAIT_NO_PARENTAL_BOND)) return FALSE;
    const MoveTable *data = MoveData(ctx, move);
    if (data->class == CLASS_STATUS || (data->range == 4 && ctx->mons[defender ^ 2].hp)
        || (data->range == 8 && (ctx->mons[attacker ^ 2].hp || ctx->mons[defender ^ 2].hp))) return FALSE;
    return TRUE;
}

void Cfru_ParentalBond(CfruBattleContext *ctx) {
    if (ctx->hitsTotal || ctx->defender >= 4 || (ctx->moveStatus & 0x801FDA49)
        || !ctx->mons[ctx->attacker].hp || !ctx->mons[ctx->defender].hp
        || Battler_Ability(ctx, ctx->attacker) != ABILITY_PARENTAL_BOND
        || !CanFollowUp(ctx, ctx->attacker, ctx->defender, (int)ctx->currentMove)) return;
    CfruTurnDamage *hit = &ctx->damage[ctx->defender];
    if (!(ctx->battleStatus & (1 << 13)) && !hit->physicalDamage && !hit->specialDamage) return;
    ctx->hitsTotal = ctx->hitsLeft = 2;
    ctx->multiHitFlags = 0xFD; // native multi-hit controller rechecks the type chart
}

int Cfru_ReverseStat(CfruBattleContext *ctx, int param) {
    int target = ctx->sideEffectBattler;
    if (target >= 4 || Battler_Ability(ctx, target) != ABILITY_CONTRARY
        || (target != ctx->attacker && !Battler_IgnorableAbility(ctx, ctx->attacker, target, ABILITY_CONTRARY))) return param;
    if ((param >= 15 && param < 22) || (param >= 39 && param < 46)) return param + 7;
    if ((param >= 22 && param < 29) || (param >= 46 && param < 53)) return param - 7;
    return param;
}

void Cfru_QueueStatResponse(void *context, int battler) {
    CfruBattleContext *ctx = context;
    if (ctx->mons[battler].item == ITEM_EJECT_PACK && Battler_HeldItem(ctx,battler) == ITEM_EJECT_PACK)
        QueueSwitchItem(ctx,battler,ITEM_EJECT_PACK);
    if (!((ctx->attacker ^ battler) & 1) || !ctx->mons[battler].hp) return;
    int ability = Battler_Ability(ctx, battler);
    int stat = ability == ABILITY_DEFIANT ? 1 : ability == ABILITY_COMPETITIVE ? 4 : 0;
    if (stat && ctx->mons[battler].stages[stat] < 12)
        ExtendedState(ctx)->statResponse = (u8)(38 + stat);
}

BOOL Cfru_StatResponse(void *context, BOOL restore) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    if (restore) {
        ctx->sideEffectType = state->savedStatEffect;
        ctx->sideEffectStat = state->savedStatChange;
        return TRUE;
    }
    if (!state->statResponse) return FALSE;
    state->savedStatEffect = (u8)ctx->sideEffectType;
    state->savedStatChange = (u8)ctx->sideEffectStat;
    ctx->sideEffectType = 3;
    ctx->sideEffectStat = state->statResponse;
    state->statResponse = 0;
    RevealAbility(ctx, ctx->sideEffectBattler, Battler_Ability(ctx, ctx->sideEffectBattler));
    return TRUE;
}

enum { BAN_ROLE_TARGET=1, BAN_ROLE_USER=2, BAN_SWAP=4, BAN_TRACE=8, BAN_RECEIVER=16 };
static const u8 sCopyRestrictions[268] = {
#include "ability_copy.inc"
};

static int CopyFlags(CfruBattleContext *ctx, int battler) {
    int name = Cfru_RawBattleAbility(ctx,battler);
    int ability = name == 266 || name == 267 ? name : Battler_Ability(ctx,battler);
    return (u32)ability < sizeof(sCopyRestrictions) ? sCopyRestrictions[ability] : 0;
}

int Cfru_TraceTarget(CfruBattleContext *ctx, int first, int second);
int Cfru_TraceTarget(CfruBattleContext *ctx, int first, int second) {
    BOOL valid[2];
    const int targets[] = {first,second};
    for (int i=0; i<2; ++i) {
        int target=targets[i];
        valid[i]=(unsigned)target<4 && ctx->mons[target].hp>0 && Battler_Ability(ctx,target)
            && !(CopyFlags(ctx,target) & BAN_TRACE);
    }
    if (valid[0] && valid[1] && first != second) return (LCRandom() & 1) ? second : first;
    return valid[0] ? first : valid[1] ? second : 255;
}

BOOL Cfru_CanCopyAbility(void *context, BOOL swap) {
    CfruBattleContext *ctx = context;
    int user = CopyFlags(ctx,ctx->attacker), target = CopyFlags(ctx,ctx->defender);
    return swap ? !((user | target) & BAN_SWAP) : !(user & BAN_ROLE_USER) && !(target & BAN_ROLE_TARGET);
}

void Cfru_TransformAbility(CfruBattleContext *ctx);
void Cfru_TransformAbility(CfruBattleContext *ctx) {
    SetBattleAbility(ctx,ctx->attacker,Cfru_RawBattleAbility(ctx,ctx->defender));
}

static BOOL TransferableAbility(int ability) {
    switch (ability) {
    case ABILITY_NONE: case ABILITY_WONDER_GUARD: case ABILITY_MULTITYPE: case ABILITY_ZEN_MODE:
    case ABILITY_DISGUISE: case ABILITY_RKS_SYSTEM: case ABILITY_POWER_OF_ALCHEMY:
    case ABILITY_RECEIVER: case ABILITY_COMATOSE: case ABILITY_BATTLE_BOND: case ABILITY_GULP_MISSILE:
    case ABILITY_ICE_FACE: case ABILITY_SHIELDS_DOWN: case ABILITY_SCHOOLING: case ABILITY_STANCE_CHANGE:
    case ABILITY_HUNGER_SWITCH: case ABILITY_POWER_CONSTRUCT: case ABILITY_IMPOSTER:
    case ABILITY_NEUTRALIZING_GAS: return FALSE;
    }
    return TRUE;
}

static BOOL ProtectedByAbility(CfruBattleContext *ctx, int target, int ability) {
    for (int slot = 0; slot < 2; slot++) {
        int battler = target ^ (slot * 2);
        if (!ctx->mons[battler].hp || !Battler_IgnorableAbility(ctx,ctx->attacker,battler,ability)) continue;
        RevealAbility(ctx,battler,ability);
        return TRUE;
    }
    return FALSE;
}

BOOL Cfru_CanMirror(void *context) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    int source = ctx->attacker, target = ctx->sideEffectBattler, effect = (int)ctx->sideEffectStat;
    if (state->mirrorSource || (u32)source >= 4 || (u32)target >= 4 || source == target ||
        !((effect >= 22 && effect < 29) || (effect >= 46 && effect < 53)) ||
        !ctx->mons[source].hp || !ctx->mons[target].hp ||
        !Battler_IgnorableAbility(ctx,source,target,ABILITY_MIRROR_ARMOR)) return FALSE;
    if (!ctx->mons[target].stages[1 + effect - (effect >= 46 ? 46 : 22)]) return FALSE;
    return TRUE;
}

BOOL Cfru_BeginMirror(void *context) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    int source = ctx->attacker, target = ctx->sideEffectBattler;
    if (!Cfru_CanMirror(ctx)) return FALSE;
    state->mirrorSource = (u8)(source + 1);
    state->mirrorDefender = (u8)ctx->defender;
    state->mirrorStatTarget = (u8)target;
    ctx->attacker = target;
    ctx->defender = source;
    ctx->sideEffectBattler = source;
    RevealAbility(ctx,target,ABILITY_MIRROR_ARMOR);
    return TRUE;
}

void Cfru_EndMirror(void *context) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    if (!state->mirrorSource) return;
    ctx->attacker = state->mirrorSource-1;
    ctx->defender = state->mirrorDefender;
    ctx->sideEffectBattler = state->mirrorStatTarget;
    state->mirrorSource = 0;
}

BOOL Cfru_BlocksMajorStatus(void *context, int target, BOOL sleep) {
    CfruBattleContext *ctx = context;
    if ((u32)target >= 4) return FALSE;
    CfruBattleMon *mon = &ctx->mons[target];
    if (mon->species == SPECIES_MINIOR && !(mon->form & 31) && Battler_Ability(ctx,target) == ABILITY_SHIELDS_DOWN) {
        RevealAbility(ctx,target,ABILITY_SHIELDS_DOWN);
        return TRUE;
    }
    if ((mon->types[0] == TYPE_GRASS || mon->types[1] == TYPE_GRASS) && ProtectedByAbility(ctx,target,ABILITY_FLOWER_VEIL)) return TRUE;
    return sleep && ProtectedByAbility(ctx,target,ABILITY_SWEET_VEIL);
}

BOOL Cfru_FormStatGuard(CfruBattleContext *ctx, int target);
BOOL Cfru_FormStatGuard(CfruBattleContext *ctx, int target) {
    CfruBattleMon *mon = &ctx->mons[target];
    if (Battler_Ability(ctx,target) == ABILITY_FULL_METAL_BODY && Cfru_RawBattleAbility(ctx,target) == 268) {
        RevealAbility(ctx,target,ABILITY_FULL_METAL_BODY);
        return TRUE;
    }
    return (mon->types[0] == TYPE_GRASS || mon->types[1] == TYPE_GRASS) && ProtectedByAbility(ctx,target,ABILITY_FLOWER_VEIL);
}

BOOL Cfru_PastelVeil(void *context, int target) {
    CfruBattleContext *ctx = context;
    if ((u32)target >= 4) return FALSE;
    for (int holder = target & 1; holder < 4; holder += 2) {
        if (ctx->mons[holder].hp && Battler_IgnorableAbility(ctx,ctx->attacker,holder,ABILITY_PASTEL_VEIL)) {
            RevealAbility(ctx,holder,ABILITY_PASTEL_VEIL);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Cfru_InheritPartnerAbility(void *context, int fainted) {
    CfruBattleContext *ctx = context;
    if ((u32)fainted >= 4) return FALSE;
    int holder = fainted ^ 2, inherited = ctx->mons[fainted].ability;
    int own = Battler_Ability(ctx,holder);
    if (!ctx->mons[holder].hp || ctx->mons[fainted].hp || (!inherited || (CopyFlags(ctx,fainted) & BAN_RECEIVER))
        || (own != ABILITY_POWER_OF_ALCHEMY && own != ABILITY_RECEIVER)) return FALSE;
    RevealAbility(ctx,holder,own);
    SetBattleAbility(ctx,holder,Cfru_RawBattleAbility(ctx,fainted));
    ctx->mons[holder].entryFlags &= ~0x7FFu;
    ExtendedState(ctx)->checkEntryAbilities = TRUE;
    Cfru_Mimicry(ctx);
    return TRUE;
}

int Cfru_ChoiceEffect(CfruBattleContext *ctx, int battler);
int Cfru_ChoiceEffect(CfruBattleContext *ctx, int battler) {
    if (Battler_Ability(ctx,battler) == ABILITY_GORILLA_TACTICS && !ExtendedState(ctx)->maxTurns[battler])
        return HOLD_EFFECT_CHOICE_ATK;
    return Battler_HeldItemEffect(ctx,battler);
}

int Cfru_GorillaAttack(CfruBattleContext *ctx, int battler, int attack);
int Cfru_GorillaAttack(CfruBattleContext *ctx, int battler, int attack) {
    return Battler_Ability(ctx,battler) == ABILITY_GORILLA_TACTICS && !ExtendedState(ctx)->maxTurns[battler]
        ? attack*3/2 : attack;
}

static BOOL AvoidsContactEffects(CfruBattleContext *ctx, int battler);
BOOL Cfru_HitAbility(CfruBattleContext *ctx, int ability, int *script) {
    if (ctx->attacker == ctx->defender || (ctx->moveStatus & 0x801FDA49)) return FALSE;
    if (!ctx->mons[ctx->defender].hp && ability != ABILITY_GOOEY && ability != ABILITY_TANGLING_HAIR && ability != ABILITY_WANDERING_SPIRIT
        && ability != ABILITY_COTTON_DOWN && ability != ABILITY_MUMMY && ability != ABILITY_INNARDS_OUT
        && ability != ABILITY_SAND_SPIT && ability != ABILITY_PERISH_BODY && ability != ABILITY_GULP_MISSILE) return FALSE;
    CfruTurnDamage *hit = &ctx->damage[ctx->defender];
    if (!hit->physicalDamage && !hit->specialDamage) return FALSE;
    if ((MoveData(ctx, (int)ctx->currentMove)->flags & 1) && Cfru_BeakBlastReady(ctx, ctx->defender) &&
        !AvoidsContactEffects(ctx, ctx->attacker)) {
        ctx->sideEffectType = 2;
        ctx->sideEffectBattler = ctx->attacker;
        *script = 25;
        return TRUE;
    }
    int change = 0, type = Cfru_ActiveMoveType(ctx, ctx->attacker);
    switch (ability) {
    case ABILITY_GULP_MISSILE:
        *script = Cfru_GulpHit(ctx,ctx->defender);
        if (*script) RevealAbility(ctx,ctx->defender,ability);
        return *script != 0;
    case ABILITY_PICKPOCKET: {
        CfruBattleMon *user = &ctx->mons[ctx->attacker], *holder = &ctx->mons[ctx->defender];
        if (!user->item || holder->item || !(MoveData(ctx,(int)ctx->currentMove)->flags & 1)
            || AvoidsContactEffects(ctx,ctx->attacker) || Battler_Ability(ctx,ctx->attacker) == ABILITY_STICKY_HOLD
            || !Cfru_CanGiveHeldItem(ctx,ctx->attacker,ctx->defender)) return FALSE;
        Cfru_GiveHeldItem(ExtendedState(ctx)->system,ctx,ctx->attacker,ctx->defender);
        RevealAbility(ctx,ctx->defender,ability);
        *script = 350;
        return TRUE;
    }
    case ABILITY_INNARDS_OUT:
        if (ctx->mons[ctx->defender].hp || !ctx->mons[ctx->attacker].hp || Battler_Ability(ctx,ctx->attacker) == ABILITY_MAGIC_GUARD)
            return FALSE;
        ctx->hpRestore = (s32)*Cfru_ScriptVar(NULL,ctx,54);
        if (ctx->hpRestore >= 0) return FALSE;
        *(int *)((u8 *)ctx+0x118) = ctx->attacker;
        *script=189;
        RevealAbility(ctx,ctx->defender,ability);
        return TRUE;
    case ABILITY_SAND_SPIT:
        if ((ctx->weather & 12) || ExtendedState(ctx)->primalWeather) return FALSE;
        *(int *)((u8 *)ctx+0x118) = ctx->defender;
        *script=184;
        RevealAbility(ctx,ctx->defender,ability);
        return TRUE;
    case ABILITY_PERISH_BODY:
        if (!(MoveData(ctx,(int)ctx->currentMove)->flags & 1) || AvoidsContactEffects(ctx,ctx->attacker)
            || (ctx->mons[ctx->attacker].effects & ctx->mons[ctx->defender].effects & 32)) return FALSE;
        *script=351;
        RevealAbility(ctx,ctx->defender,ability);
        return TRUE;
    case ABILITY_COTTON_DOWN:
        ExtendedState(ctx)->previousAbilityAttacker = (u8)ctx->attacker;
        ExtendedState(ctx)->previousAbilityTarget = (u8)ctx->defender;
        *script=352;
        RevealAbility(ctx,ctx->defender,ability);
        return TRUE;
    case ABILITY_MUMMY: case ABILITY_WANDERING_SPIRIT: {
        int old = Battler_Ability(ctx,ctx->attacker);
        if (!old || old == ability || !(MoveData(ctx,(int)ctx->currentMove)->flags & 1)
            || AvoidsContactEffects(ctx,ctx->attacker) || !TransferableAbility(old)) return FALSE;
        RevealAbility(ctx,ctx->defender,ability);
        int ownName = Cfru_RawBattleAbility(ctx,ctx->defender);
        if (ability == ABILITY_WANDERING_SPIRIT) SetBattleAbility(ctx,ctx->defender,Cfru_RawBattleAbility(ctx,ctx->attacker));
        SetBattleAbility(ctx,ctx->attacker,ownName);
        Cfru_Mimicry(ctx);
        *script = 345;
        return TRUE;
    }
    case ABILITY_GOOEY: case ABILITY_TANGLING_HAIR:
        if (!ctx->mons[ctx->attacker].hp || !ctx->mons[ctx->attacker].stages[3]
            || !(MoveData(ctx, (int)ctx->currentMove)->flags & 1) || AvoidsContactEffects(ctx, ctx->attacker)) return FALSE;
        RevealAbility(ctx, ctx->defender, ability);
        ctx->sideEffectBattler = ctx->attacker;
        ctx->sideEffectType = 3;
        ctx->sideEffectStat = 24;
        *script = 343;
        return TRUE;
    case ABILITY_BERSERK: {
        CfruBattleMon *mon = &ctx->mons[ctx->defender];
        int delta = hit->physicalDamage ? hit->physicalDamage : hit->specialDamage;
        if (delta < 0) delta = -delta;
        if ((u32)mon->hp < mon->maxHp / 2 && (u32)(mon->hp + delta) > mon->maxHp / 2
            && mon->stages[4] < 12 && !Cfru_SheerForce(ctx)) change = 18;
        break;
    }
    case ABILITY_JUSTIFIED: if (type == TYPE_DARK) change = 15; break;
    case ABILITY_RATTLED: if (type == TYPE_GHOST || type == TYPE_DARK || type == TYPE_BUG) change = 17; break;
    case ABILITY_STAMINA: change = 16; break;
    case ABILITY_WATER_COMPACTION: if (type == TYPE_WATER) change = 40; break;
    case ABILITY_STEAM_ENGINE: if (type == TYPE_WATER || type == TYPE_FIRE) change = 41; break;
    case ABILITY_WEAK_ARMOR: if (hit->physicalDamage) change = 23; break;
    }
    if (!change) return FALSE;
    RevealAbility(ctx, ctx->defender, ability);
    ctx->sideEffectType = 3;
    ctx->sideEffectBattler = ctx->defender;
    ctx->sideEffectStat = change;
    *script = (ability == ABILITY_WEAK_ARMOR || ability == ABILITY_STEAM_ENGINE) ? 321 : 320;
    return TRUE;
}

void Cfru_QueueBerryHealing(void *context, int holder);
void Cfru_QueueBerryHealing(void *context, int holder) {
    CfruBattleContext *ctx = context;
    if (Battler_Ability(ctx,holder) == ABILITY_CHEEK_POUCH) ExtendedState(ctx)->cheekPouch |= 1 << holder;
}

void Cfru_FirstFailedBall(CfruBattleContext *ctx, int shakes);
void Cfru_FirstFailedBall(CfruBattleContext *ctx, int shakes) {
    CfruMegaState *state=ExtendedState(ctx);
    if (shakes < 4 && !state->firstBallFailed) {
        state->firstBallFailed=TRUE;
        state->failedBall=(u16)*(u32 *)((u8 *)ctx+0x128);
    }
}

void Cfru_RipenBerry(void *system,void *context);
void Cfru_RipenBerry(void *system,void *context) {
    CfruBattleContext *ctx=context;
    int script=*(int *)((u8 *)ctx+0xb0);
    int holder=(script == 264 || script == 266) ? ctx->defender : *(int *)((u8 *)ctx+0x118);
    if ((unsigned)holder >= 4) return;
    CfruBattleMon *mon=&ctx->mons[holder];
    int item=mon->item;
    if (!item) item=*(u32 *)((u8 *)ctx+0x128); // Pluck supplies the consumed Berry.
    BOOL ripen = Battler_Ability(ctx,holder) == ABILITY_RIPEN && ItemIdIsBerry((u16)item);
    if (script == 264) {
        int damage=ctx->hpRestore;
        ctx->hpRestore = damage / (ripen ? 4 : 2);
        if (!ctx->hpRestore && damage) ctx->hpRestore = damage < 0 ? -1 : 1;
    } else if (ripen) {
        switch (script) {
        case 198: case 266: ctx->hpRestore *= 2; break;
        case 208: ctx->sideEffectStat += 24; break;
        case 210: {
            int stat=1 + (int)*Cfru_ScriptVar(system,ctx,22);
            if (stat >= 1 && stat <= 7 && mon->stages[stat] <= 10) mon->stages[stat] += 2;
            break;
        }
        case 204: {
            int move=ctx->messageMove;
            int slot=Battler_SlotForMove(mon,(u16)move);
            if (slot >= 4 || !move) break;
            int base=MoveData(ctx,move)->pp;
            int max=base + base*((u8 *)mon)[0x30+slot]/5;
            int pp=mon->pp[slot]+10;
            mon->pp[slot]=(u8)(pp<max?pp:max);
            if (system) BattleMon_CopyToParty(system,ctx,holder);
            break;
        }
        }
    }
    if (ripen) RevealAbility(ctx,holder,ABILITY_RIPEN);
}

BOOL Cfru_AbilityScriptTarget(void *context, int action);
BOOL Cfru_AbilityScriptTarget(void *context, int action) {
    CfruBattleContext *ctx = context;
    CfruMegaState *state = ExtendedState(ctx);
    if (action == 115) {
        ctx->attacker = state->previousAbilityAttacker;
        ctx->defender = state->previousAbilityTarget;
        return TRUE;
    }
    int target = action - 116;
    if ((unsigned)target >= 4 || target == state->previousAbilityTarget || !ctx->mons[target].hp
        || !ctx->mons[target].stages[3]) return FALSE;
    ctx->attacker = state->previousAbilityTarget;
    ctx->defender = ctx->sideEffectBattler = target;
    ctx->sideEffectType = 3;
    ctx->sideEffectStat = 24;
    return TRUE;
}

int Cfru_HeldProperty(CfruBattleContext *ctx, int battler, int operand) {
    // Retail byte-sized operands identify a hold effect. Higher operands identify an item.
    return operand >= 512 ? Battler_HeldItem(ctx, battler) : Battler_HeldItemEffect(ctx, battler);
}

BOOL Cfru_SafetyGoggles(CfruBattleContext *ctx, int battler) {
    return Battler_HeldItem(ctx, battler) == ITEM_SAFETY_GOGGLES;
}

BOOL Cfru_VestBlocks(CfruBattleContext *ctx, int battler, int move) {
    return MoveData(ctx, move)->class == CLASS_STATUS && Battler_HeldItem(ctx, battler) == ITEM_ASSAULT_VEST;
}

static BOOL AvoidsContactEffects(CfruBattleContext *ctx, int battler) {
    return Battler_Ability(ctx, battler) == ABILITY_LONG_REACH
        || Battler_HeldItem(ctx, battler) == ITEM_PROTECTIVE_PADS;
}

static BOOL MoveMakesContact(CfruBattleContext *ctx, int attacker, int defender, int move) {
    BOOL contact = move == MOVE_SHELL_SIDE_ARM
        ? Cfru_AdaptiveCategory(ctx,move,attacker,defender,CLASS_SPECIAL) == CLASS_PHYSICAL
        : (MoveData(ctx,move)->flags & 1) != 0;
    return contact && !AvoidsContactEffects(ctx,attacker);
}

BOOL Cfru_Rainbow(void *context);
BOOL Cfru_PoisonTouch(CfruBattleContext *ctx);
BOOL Cfru_PoisonTouch(CfruBattleContext *ctx) {
    int attacker = ctx->attacker, target = ctx->defender;
    u8 *raw = (u8 *)ctx;
    if (*(int *)(raw + 0x3C) == 255 || (unsigned)target >= 4 || attacker == target
        || Battler_Ability(ctx, attacker) != ABILITY_POISON_TOUCH
        || (ctx->moveStatus & 0x801FDA49) || !ctx->mons[target].hp || ctx->mons[target].status
        || (!ctx->damage[target].physicalDamage && !ctx->damage[target].specialDamage)
        || !(MoveData(ctx, (int)ctx->currentMove)->flags & 1) || AvoidsContactEffects(ctx, attacker)
        || Battler_SubstituteWasHit(ctx, target) || Cfru_TerrainBlocksStatus(ctx, target, FALSE)) return FALSE;
    int ability = Battler_Ability(ctx, target);
    if (ability == ABILITY_SHIELD_DUST || ability == ABILITY_IMMUNITY) return FALSE;
    for (int i = 0; i < 2; ++i) {
        int type = BattleMon_Get(ctx, target, 27 + i, NULL);
        if (type == TYPE_POISON || type == TYPE_STEEL) return FALSE;
    }
    if (LCRandom() % 100 >= (Cfru_Rainbow(ctx) ? 60 : 30)) return FALSE;
    ctx->sideEffectType = 2; // move secondary: native Leaf Guard and Safeguard checks apply
    ctx->sideEffectBattler = target;
    RevealAbility(ctx, attacker, ABILITY_POISON_TOUCH);
    *(int *)(raw + 0x3C) = 255;
    Cfru_LoadScript(ctx, 1, 22);
    *(int *)(raw + 12) = *(int *)(raw + 8);
    *(int *)(raw + 8) = 21;
    return TRUE;
}

int Cfru_ContactAbility(CfruBattleContext *ctx, int ability) {
    switch (ability) {
    case ABILITY_STATIC: case ABILITY_ROUGH_SKIN: case ABILITY_IRON_BARBS:
    case ABILITY_EFFECT_SPORE: case ABILITY_POISON_POINT: case ABILITY_FLAME_BODY:
    case ABILITY_CUTE_CHARM: case ABILITY_AFTERMATH:
        if (AvoidsContactEffects(ctx, ctx->attacker)) return ABILITY_NONE;
        if (ability == ABILITY_IRON_BARBS) return ABILITY_ROUGH_SKIN;
        break;
    }
    return ability;
}

int Cfru_DefensiveStat(CfruBattleContext *ctx, int attacker, int defender, int stat, int category) {
    int item = Battler_HeldItem(ctx, defender);
    u16 species = ctx->mons[defender].species;
    BOOL evolves = species/8 < sizeof(sCanEvolve) && (sCanEvolve[species/8] & (1<<(species%8)));
    if (species==SPECIES_STANTLER || species==SPECIES_URSARING) evolves=TRUE;
    if (species==SPECIES_QWILFISH) evolves=(ctx->mons[defender].form&31)==1;
    if (species==SPECIES_BASCULIN) evolves=(ctx->mons[defender].form&31)==2;
    if ((item==ITEM_ASSAULT_VEST && category==CLASS_SPECIAL) || (item==ITEM_EVIOLITE && evolves)) {
        stat = stat * 3 / 2;
    }
    if (category == CLASS_PHYSICAL && (ctx->weather & (1 << 20))
        && Battler_IgnorableAbility(ctx, attacker, defender, ABILITY_GRASS_PELT)) stat = stat * 3 / 2;
    if (category == CLASS_PHYSICAL && Battler_IgnorableAbility(ctx, attacker, defender, ABILITY_FUR_COAT)) stat *= 2;
    return stat;
}

BOOL Cfru_HeldItemAfterHit(CfruBattleContext *ctx, int *script, BOOL substitute) {
    CfruTurnDamage *hit = &ctx->damage[ctx->defender];
    if (!ctx->currentMove || ctx->attacker == ctx->defender || (ctx->moveStatus & 0x801FDA49)
        || (!hit->physicalDamage && !hit->specialDamage && !substitute)) return FALSE;
    int item = Battler_HeldItem(ctx, ctx->defender);
    if ((item == ITEM_EJECT_BUTTON || item == ITEM_RED_CARD) && !substitute && !Cfru_SheerForce(ctx)
        && ctx->currentMove != MOVE_DRAGON_TAIL && ctx->currentMove != MOVE_CIRCLE_THROW
        && MoveData(ctx,(int)ctx->currentMove)->class != CLASS_STATUS)
        QueueSwitchItem(ctx,ctx->defender,item);
    if (item == ITEM_AIR_BALLOON && MoveData(ctx, (int)ctx->currentMove)->class != CLASS_STATUS) {
        *script = 307;
        return TRUE;
    }
    if (item == ITEM_ROCKY_HELMET && !substitute && ctx->mons[ctx->attacker].hp
        && Battler_Ability(ctx, ctx->attacker) != ABILITY_MAGIC_GUARD
        && (MoveData(ctx, (int)ctx->currentMove)->flags & 1) && !AvoidsContactEffects(ctx, ctx->attacker)) {
        int recoil = (int)ctx->mons[ctx->attacker].maxHp / 6;
        ctx->hpRestore = recoil ? -recoil : -1;
        *script = 306;
        return TRUE;
    }
    if (!substitute) {
        int reactive = Cfru_ReactiveHitItem(ctx,item,ctx->defender);
        if (reactive) { *script=reactive; return TRUE; }
    }
    return FALSE;
}

// Explicit CFRU Fling powers override the default of 30 for eligible items.
static const u8 sFlingPower[ITEM_SAIL_FOSSIL + 1] = {
#include "fling_power.inc"
};
int Cfru_FlingPower(CfruBattleContext *ctx, int battler);
int Cfru_FlingPower(CfruBattleContext *ctx, int battler) {
    int item = Battler_HeldItem(ctx,battler);
    if (!item || item == ITEM_RED_ORB || item == ITEM_BLUE_ORB || item == ITEM_RUSTED_SWORD || item == ITEM_RUSTED_SHIELD
        || (item >= ITEM_NORMAL_GEM && item <= ITEM_FAIRY_GEM) || item == ITEM_ABILITY_CAPSULE
        || Cfru_ItemLocked((u8 *)ctx,battler) || !Cfru_BerryEffectItem(ctx,battler,item)) return 0;
    int pocket = BattleSystem_GetItemData(ctx,item,ITEMATTR_POCKET);
    if (pocket == POCKET_BALLS || pocket == POCKET_KEY_ITEMS || pocket == POCKET_TMHMS || (item >= ITEM_GRASS_MAIL && item <= ITEM_BRICK_MAIL)) return 0;
    return (u32)item < sizeof(sFlingPower) && sFlingPower[item] ? sFlingPower[item] : 30;
}

void Cfru_FlingSecondary(CfruBattleContext *ctx);
void Cfru_FlingSecondary(CfruBattleContext *ctx) {
    if (!CFRU_UNBOUND_SNOWBALL || ctx->mons[ctx->attacker].item != ITEM_SNOWBALL) return;
    *(u32 *)((u8 *)ctx+0x3118) = 27;
    ctx->sideEffectBattler = ctx->defender;
    ctx->sideEffectType = 2;
}

static int AbilityType(int move, int type, int ability) {
    if (MoveTraits(move) & TRAIT_KEEP_TYPE) {
        return type;
    }
    if (ability == ABILITY_LIQUID_VOICE && Cfru_IsSoundMove(move)) return TYPE_WATER;
    if (ability == ABILITY_NORMALIZE) {
        return TYPE_NORMAL;
    }
    if (type == TYPE_NORMAL) {
        switch (ability) {
        case ABILITY_PIXILATE: return TYPE_FAIRY;
        case ABILITY_AERILATE: return TYPE_FLYING;
        case ABILITY_REFRIGERATE: return TYPE_ICE;
        case ABILITY_GALVANIZE: return TYPE_ELECTRIC;
        }
    }
    return type;
}

int Cfru_AIAbilityScore(void *context, int attacker, int target, int move, int score) {
    CfruBattleContext *ctx = context;
    if (!score || !move || !((attacker ^ target) & 1)) return score;
    int own = Battler_Ability(ctx, attacker);
    const MoveTable *data = MoveData(ctx, move);
    if (own == ABILITY_MOLD_BREAKER || own == ABILITY_TURBOBLAZE || own == ABILITY_TERAVOLT
        || (data->range & (16 | 32 | 64 | 128))) return score;
    int type = AbilityType(move, Cfru_FieldMoveType(ctx, move, attacker, data->type), own);
    // Plan around revealed abilities. An opponent's hidden Radar slot should
    // only influence decisions after that Pokémon has shown its ability.
    int known = ((u8 *)ctx)[0x390 + target];
    if (own == ABILITY_DRILL_BEAK && DrillMove(move)) ++score;
    int effective = Battler_Ability(ctx,target);
    if (!known || known != Cfru_AbilityStorageByte(effective)) return score;
    switch (effective) {
    case ABILITY_LIGHTNING_ROD: case ABILITY_MOTOR_DRIVE: case ABILITY_VOLT_ABSORB:
        if (type == TYPE_ELECTRIC) return 0;
        break;
    case ABILITY_EVAPORATE: case ABILITY_STORM_DRAIN: case ABILITY_DRY_SKIN: case ABILITY_WATER_ABSORB:
        if (type == TYPE_WATER) return 0;
        break;
    case ABILITY_PORTAL_POWER:
        if (data->class != CLASS_STATUS && !MoveMakesContact(ctx,attacker,target,move)) return score * 3 / 4;
        break;
    case ABILITY_FLASH_FIRE: if (type == TYPE_FIRE) return 0; break;
    case ABILITY_SAP_SIPPER: if (type == TYPE_GRASS) return 0; break;
    case ABILITY_SOUNDPROOF: if (Cfru_IsSoundMove(move)) return 0; break;
    case ABILITY_BULLETPROOF: if (MoveTraits(move) & TRAIT_BALL) return 0; break;
    case ABILITY_OVERCOAT: if (MoveTraits(move) & TRAIT_POWDER) return 0; break;
    case ABILITY_MAGIC_BOUNCE: if ((data->flags & 4) && data->class == CLASS_STATUS) return 0; break;
    case ABILITY_DAZZLING: case ABILITY_QUEENLY_MAJESTY:
        if (Cfru_MovePriority(ctx, attacker, move) > 0) return 0;
        break;
    }
    return score;
}

int Cfru_MoveType(CfruBattleContext *ctx, int move, int dynamicType, int ability, int attacker) {
    int type = dynamicType ? (dynamicType & 0x3F) : MoveData(ctx, move)->type;
    return AbilityType(move, Cfru_FieldMoveType(ctx, move, attacker, type), ability);
}

int Cfru_ActiveMoveType(CfruBattleContext *ctx, int attacker) {
    int move = (int)ctx->currentMove;
    int type = ctx->moveType ? (int)(ctx->moveType & 0x3F) : MoveData(ctx, move)->type;
    return AbilityType(move, Cfru_FieldMoveType(ctx, move, attacker, type), Battler_Ability(ctx, attacker));
}

static int PreviewMatchup(CfruBattleContext *ctx, int attacker, int defender, int move, int type) {
    int first = BattleMon_Get(ctx, defender, 27, NULL);
    int second = BattleMon_Get(ctx, defender, 28, NULL);
    int multiplier = 4; // quarter units distinguish both levels of resistance
    for (int i = 0; gCfruTypeChart[i][0] != 255; ++i) {
        const u8 *row = gCfruTypeChart[i];
        if (row[0] == 254) {
            if ((ctx->mons[defender].status2 & (1 << 29)) || Battler_Ability(ctx, attacker) == ABILITY_SCRAPPY) break;
            continue;
        }
        if (Cfru_UsesTypeRow(move, type, row[0]) && (row[1] == first || row[1] == second || (Cfru_ExtraType(ctx,defender) && row[1] == Cfru_ExtraType(ctx,defender)))
            && Cfru_BasicTypeMulApplies(ctx, attacker, defender, i)) {
            multiplier = multiplier * (int)Cfru_HeldMatchup(move,row,ctx,defender) / 10;
        }
    }
    return multiplier;
}

void Cfru_MenuMatchup(void *system, int attacker, int move, String *label)
{
    CfruBattleContext *ctx = BattleSystem_GetBattleContext(system);
    int count = BattleSystem_GetMaxBattlers(system);
    int multiplier = -1;
    if (ctx && (unsigned)attacker < count && move && MoveData(ctx, move)->class != CLASS_STATUS
        && move != MOVE_HIDDEN_POWER && move != MOVE_NATURAL_GIFT && move != MOVE_JUDGMENT && move != MOVE_WEATHER_BALL) {
        int type = AbilityType(move, Cfru_FieldMoveType(ctx, move, attacker, MoveData(ctx, move)->type), Battler_Ability(ctx, attacker));
        for (int foe = (attacker & 1) ^ 1; foe < count; foe += 2) {
            if (ctx->mons[foe].hp <= 0) continue;
            int next = PreviewMatchup(ctx, attacker, foe, move, type);
            if (multiplier >= 0 && multiplier != next) {
                multiplier = -1;
                break;
            }
            multiplier = next;
        }
    }

    charcode_t symbol = CHAR_P, number = CHAR_P;
    if (multiplier == 0 || multiplier == 8 || multiplier == 16) {
        symbol = CHAR_MULTIPLY;
        number = CHAR_0 + multiplier / 4;
    } else if (multiplier == 1 || multiplier == 2) {
        symbol = CHAR_DIVIDE;
        number = CHAR_0 + 4 / multiplier;
    }
    String_Clear(label);
    String_AppendChar(label, symbol);
    String_AppendChar(label, number);
}

int Cfru_AbilityImmunity(CfruBattleContext *ctx, int attacker, int target, int type) {
    if (attacker == target || !ctx->currentMove || (ctx->battleStatus & 0x20)) {
        return 0;
    }
    if (MoveData(ctx, (int)ctx->currentMove)->class != CLASS_STATUS) {
        int weatherScript = Cfru_PrimalImmunity(ctx, type);
        if (weatherScript) return weatherScript;
    }
    int ability = Battler_Ability(ctx, target);
    int traits = MoveTraits((int)ctx->currentMove);
    int script = 0;
    const MoveTable *data = MoveData(ctx, (int)ctx->currentMove);
    switch (ctx->currentMove) {
    case MOVE_ATTRACT: case MOVE_DISABLE: case MOVE_ENCORE: case MOVE_TAUNT: case MOVE_TORMENT: case MOVE_HEAL_BLOCK:
        if (ProtectedByAbility(ctx,target,ABILITY_AROMA_VEIL)) return 318;
        break;
    }
    if (((attacker ^ target) & 1) && !(data->range & (16 | 32 | 64 | 128))) {
        if (data->class == CLASS_STATUS && Battler_Ability(ctx, attacker) == ABILITY_PRANKSTER
            && (ctx->mons[target].types[0] == TYPE_DARK || ctx->mons[target].types[1] == TYPE_DARK)) return 318;
        if (Cfru_MovePriority(ctx, attacker, (int)ctx->currentMove) > 0) {
            int protector = ability;
            if (protector != ABILITY_QUEENLY_MAJESTY && protector != ABILITY_DAZZLING && ctx->mons[target ^ 2].hp) {
                protector = Battler_Ability(ctx, target ^ 2);
                if (protector == ABILITY_QUEENLY_MAJESTY || protector == ABILITY_DAZZLING) {
                    if (Battler_IgnorableAbility(ctx, attacker, target ^ 2, protector)) return 318;
                }
            } else if ((protector == ABILITY_QUEENLY_MAJESTY || protector == ABILITY_DAZZLING)
                && Battler_IgnorableAbility(ctx, attacker, target, protector)) return 181;
        }
    }
    if ((traits & TRAIT_POWDER) && Cfru_SafetyGoggles(ctx, target)) return 315;
    if (type == TYPE_GROUND && MoveData(ctx, (int)ctx->currentMove)->class != CLASS_STATUS
        && !Cfru_SmackDownActive(ctx,target) && !(ctx->weather & 0x7000) && !(ctx->mons[target].effects & (1 << 10))
#ifdef MOVE_THOUSAND_ARROWS
        && ctx->currentMove != MOVE_THOUSAND_ARROWS
#endif
        && Battler_HeldItem(ctx, target) == ITEM_AIR_BALLOON) return 315;
    switch (ability) {
    case ABILITY_DRY_SKIN:
    case ABILITY_WATER_ABSORB: if (type == TYPE_WATER) script = 178; break;
    case ABILITY_VOLT_ABSORB: if (type == TYPE_ELECTRIC) script = 178; break;
    case ABILITY_FLASH_FIRE: if (type == TYPE_FIRE) script = 179; break;
    case ABILITY_MOTOR_DRIVE: if (type == TYPE_ELECTRIC) script = 182; break;
    case ABILITY_LIGHTNING_ROD: if (type == TYPE_ELECTRIC) script = 304; break;
    case ABILITY_EVAPORATE: case ABILITY_STORM_DRAIN: if (type == TYPE_WATER) script = 304; break;
    case ABILITY_SAP_SIPPER: if (type == TYPE_GRASS) script = 305; break;
    case ABILITY_SOUNDPROOF: if (traits & TRAIT_SOUND) script = 181; break;
    case ABILITY_BULLETPROOF: if (traits & TRAIT_BALL) script = 181; break;
    case ABILITY_OVERCOAT: if (traits & TRAIT_POWDER) script = 181; break;
    case ABILITY_TELEPATHY:
        if ((attacker ^ target) == 2 && MoveData(ctx, (int)ctx->currentMove)->class != CLASS_STATUS) {
            script = 181;
        }
        break;
    }
    if (!script || !Battler_IgnorableAbility(ctx, attacker, target, ability)) {
        return 0;
    }
    RevealAbility(ctx, target, ability);
    if (script == 178) {
        ctx->hpRestore = (s32)(ctx->mons[target].maxHp / 4);
        if (!ctx->hpRestore) ctx->hpRestore = 1;
    }
    return script;
}

// Only the battle-script comparisons for sleeping moves see virtual sleep.
// Komala must continue selecting and executing ordinary moves each turn.
int Cfru_ComparedMonField(CfruBattleContext *ctx, int battler, int field, void *dest);
int Cfru_ComparedMonField(CfruBattleContext *ctx, int battler, int field, void *dest) {
    int value = BattleMon_Get(ctx, battler, field, dest);
    const int *vm = (const int *)((const u8 *)ctx + 0xAC);
    if (field == 52 && vm[0] == NARC_BATTLE_SKILL_BE_SEQ && ctx->mons[battler].ability == ABILITY_COMATOSE) {
        switch (vm[1]) {
        case 8: case 92: case 97: case 107: case 217: return value | 1;
        }
    }
    if ((field == 27 || field == 28) && (value == TYPE_POISON || value == TYPE_STEEL) &&
        vm[0] == NARC_BATTLE_SKILL_SUB_SEQ && (vm[1] == 22 || vm[1] == 47) &&
        ctx->attacker != battler && (unsigned)ctx->attacker < 4 && Battler_Ability(ctx, ctx->attacker) == ABILITY_CORROSION)
        return TYPE_NORMAL;
    return value;
}

int Cfru_BattleWeight(void *context, int battler) {
    CfruBattleContext *ctx = context;
    int weight = (int)ctx->mons[battler].weight;
    if (Battler_HeldItem(ctx, battler) == ITEM_FLOAT_STONE) weight = weight > 1 ? weight / 2 : 1;
    switch (Battler_Ability(ctx, battler)) {
    case ABILITY_HEAVY_METAL: return weight * 2;
    case ABILITY_LIGHT_METAL: return weight > 1 ? weight / 2 : 1;
    }
    return weight;
}

BOOL Cfru_Merciless(CfruBattleContext *ctx, int attacker, int target);
BOOL Cfru_Merciless(CfruBattleContext *ctx, int attacker, int target) {
    int ability = Battler_Ability(ctx,attacker);
    return (ability == ABILITY_DRILL_BEAK && DrillMove((int)ctx->currentMove)) ||
        (ability == ABILITY_MERCILESS && (ctx->mons[target].status & 0x88));

}

int Cfru_WonderSkin(CfruBattleContext *ctx, int attacker, int target, int accuracy, int move);
int Cfru_WonderSkin(CfruBattleContext *ctx, int attacker, int target, int accuracy, int move) {
    return accuracy > 50 && MoveData(ctx,move)->class == CLASS_STATUS
        && Battler_IgnorableAbility(ctx,attacker,target,ABILITY_WONDER_SKIN) ? 50 : accuracy;
}

int Cfru_VictoryStar(CfruBattleContext *ctx, int attacker, int accuracy);
int Cfru_VictoryStar(CfruBattleContext *ctx, int attacker, int accuracy) {
    if (Battler_Ability(ctx,attacker) == ABILITY_VICTORY_STAR) accuracy = accuracy * 11 / 10;
    int ally = attacker ^ 2;
    if (ctx->mons[ally].hp > 0 && Battler_Ability(ctx,ally) == ABILITY_VICTORY_STAR)
        accuracy = accuracy * 11 / 10;
    return accuracy;
}

int Cfru_AbilityMovePower(CfruBattleContext *ctx, int move, int power, int type, int attacker, void *bsys) {
    if ((ctx->mons[attacker].species == SPECIES_LATIAS || ctx->mons[attacker].species == SPECIES_LATIOS)
        && (type == TYPE_DRAGON || type == TYPE_PSYCHIC) && Battler_HeldItem(ctx,attacker) == ITEM_SOUL_DEW)
        power = power * 12 / 10;
    const MoveTable *data = MoveData(ctx, move);
    power = Cfru_GemPower(ctx,move,power,type,attacker);
    int traits = MoveTraits(move);
    if (ctx->mons[attacker ^ 2].hp > 0) {
        int ally = Battler_Ability(ctx,attacker ^ 2);
        if (ally == ABILITY_POWER_SPOT || (ally == ABILITY_BATTERY && data->class == CLASS_SPECIAL))
            power = power * 13 / 10;
        if (ally == ABILITY_STEELY_SPIRIT && type == TYPE_STEEL) power = power * 3 / 2;
    }
    switch (Battler_Ability(ctx, attacker)) {
    case ABILITY_TRANSISTOR: if (type == TYPE_ELECTRIC) return power * 3 / 2; break;
    case ABILITY_DRAGONS_MAW: if (type == TYPE_DRAGON) return power * 3 / 2; break;
    case ABILITY_ANALYTIC: {
        const u8 *order = (const u8 *)ctx + 0x21E8;
        for (int i = 0; i < BattleSystem_GetMaxBattlers(bsys); ++i) {
            if (order[i] == attacker) break;
            if (order[i] == ctx->defender) return power * 13 / 10;
        }
        break;
    }
    case ABILITY_WATER_BUBBLE: if (type == TYPE_WATER) return power * 2; break;
    case ABILITY_SHEER_FORCE: if (traits & TRAIT_SHEER_FORCE) return power * 13 / 10; break;
    case ABILITY_DEFEATIST:
        if ((u32)ctx->mons[attacker].hp <= ctx->mons[attacker].maxHp / 2) return power > 1 ? power / 2 : 1;
        break;
    case ABILITY_FLARE_BOOST:
        if ((ctx->mons[attacker].status & 0x10) && data->class == CLASS_SPECIAL) return power * 3 / 2;
        break;
    case ABILITY_TOXIC_BOOST:
        if ((ctx->mons[attacker].status & 0x88) && data->class == CLASS_PHYSICAL) return power * 3 / 2;
        break;
    case ABILITY_PUNK_ROCK: if (traits & TRAIT_SOUND) return power * 13 / 10; break;
    case ABILITY_STRONG_JAW: if (traits & TRAIT_BITE) return power * 3 / 2; break;
    case ABILITY_MEGA_LAUNCHER: if (traits & TRAIT_PULSE) return power * 3 / 2; break;
    case ABILITY_SHARPNESS:
        switch (move) {
        case MOVE_AERIAL_ACE: case MOVE_AIR_CUTTER: case MOVE_AIR_SLASH: case MOVE_BEHEMOTH_BLADE:
        case MOVE_CEASELESS_EDGE: case MOVE_CROSS_POISON: case MOVE_CUT: case MOVE_FURY_CUTTER:
        case MOVE_LEAF_BLADE: case MOVE_NIGHT_SLASH: case MOVE_PSYCHO_CUT: case MOVE_RAZOR_LEAF:
        case MOVE_RAZOR_SHELL: case MOVE_SACRED_SWORD: case MOVE_SECRET_SWORD: case MOVE_SLASH:
        case MOVE_SOLAR_BLADE: case MOVE_STONE_AXE: case MOVE_X_SCISSOR:
            return power*3/2;
        }
        break;
    case ABILITY_TOUGH_CLAWS: if (data->flags & 1) return power * 13 / 10; break;
    case ABILITY_STEELY_SPIRIT: case ABILITY_STEELWORKER: if (type == TYPE_STEEL) return power * 3 / 2; break;
    case ABILITY_SAND_FORCE:
        if ((ctx->weather & 12) && (type == TYPE_STEEL || type == TYPE_GROUND || type == TYPE_ROCK)
            && !BattleSystem_CountAbility(bsys, ctx, 8, 0, ABILITY_CLOUD_NINE)
            && !BattleSystem_CountAbility(bsys, ctx, 8, 0, ABILITY_AIR_LOCK)) {
            return power * 13 / 10;
        }
        break;
    case ABILITY_PIXILATE:
    case ABILITY_AERILATE:
    case ABILITY_REFRIGERATE:
    case ABILITY_GALVANIZE:
        if (data->type != TYPE_NORMAL) break;
        // fall through
    case ABILITY_NORMALIZE:
        if (!(traits & TRAIT_KEEP_TYPE)) return power * 12 / 10;
        break;
    }
    return power;
}

// Working attack stats in Diamond's damage calculator, before held-item boosts.
BOOL Cfru_PortalOffenses(CfruBattleContext *ctx, int move, int attacker, int defender);
BOOL Cfru_PortalOffenses(CfruBattleContext *ctx, int move, int attacker, int defender) {
    return Battler_Ability(ctx, defender) == ABILITY_PORTAL_POWER
        && !MoveMakesContact(ctx, attacker, defender, move)
        && Battler_IgnorableAbility(ctx, attacker, defender, ABILITY_PORTAL_POWER);
}

int Cfru_AbilityDamage(CfruBattleContext *ctx, int attacker, int defender, int damage, int move, int type) {
    int ability = Battler_Ability(ctx, defender);
    if (ctx->mons[defender ^ 2].hp && Battler_Ability(ctx, defender ^ 2) == ABILITY_FRIEND_GUARD)
        damage = damage * 3 / 4;
    if (Battler_Ability(ctx, attacker) == ABILITY_STAKEOUT && ctx->turns && ctx->mons[defender].firstTurn == ctx->turns + 1)
        damage *= 2;
    if (ability == ABILITY_WATER_BUBBLE && type == TYPE_FIRE && Battler_IgnorableAbility(ctx, attacker, defender, ability)) damage /= 2;
    if (ability == ABILITY_SHADOW_SHIELD) {
        if ((u32)ctx->mons[defender].hp == ctx->mons[defender].maxHp) damage /= 2;
    } else if ((ability == ABILITY_MULTISCALE || ability == ABILITY_ICE_SCALES || ability == ABILITY_PUNK_ROCK || ability == ABILITY_FLUFFY)
        && Battler_IgnorableAbility(ctx, attacker, defender, ability)) {
        switch (ability) {
        case ABILITY_MULTISCALE:
            if ((u32)ctx->mons[defender].hp == ctx->mons[defender].maxHp) damage /= 2;
            break;
        case ABILITY_ICE_SCALES:
            if (MoveData(ctx, move)->class == CLASS_SPECIAL) damage /= 2;
            break;
        case ABILITY_PUNK_ROCK:
            if (MoveTraits(move) & TRAIT_SOUND) damage /= 2;
            break;
        case ABILITY_FLUFFY:
            if (type == TYPE_FIRE) damage *= 2;
            if ((MoveData(ctx, move)->flags & 1) && !AvoidsContactEffects(ctx, attacker)) damage /= 2;
            break;
        }
    }
    if (ctx->hitsTotal == 2 && ctx->hitsLeft == 1 && Battler_Ability(ctx, attacker) == ABILITY_PARENTAL_BOND
        && CanFollowUp(ctx, attacker, defender, move)) damage /= 4;
    damage = Cfru_FormDamage(ctx, attacker, defender, damage, type);
    return damage > 0 ? damage : 1;
}

BOOL Cfru_TrySturdy(CfruBattleContext *ctx) {
    CfruBattleMon *mon = &ctx->mons[ctx->defender];
    if (ctx->attacker == ctx->defender || mon->hp <= 0 || (u32)mon->hp != mon->maxHp
        || mon->hp + ctx->hpDelta > 0 || !Battler_IgnorableAbility(ctx, ctx->attacker, ctx->defender, ABILITY_STURDY)) {
        return FALSE;
    }
    ctx->hpDelta = 1 - mon->hp;
    ctx->moveStatus |= 0x80;
    return TRUE;
}

void Cfru_OnSwitchOut(void *battleSystem, CfruBattleContext *ctx, int battler) {
    CfruBattleMon *mon = &ctx->mons[battler];
    if (mon->hp <= 0 || (u32)mon->hp >= mon->maxHp || ctx->partySlots[battler] >= PARTY_SIZE
        || Battler_Ability(ctx, battler) != ABILITY_REGENERATOR) {
        return;
    }
    u32 healed = (u32)mon->hp + mon->maxHp / 3;
    u16 hp = (u16)(healed > mon->maxHp ? mon->maxHp : healed);
    mon->hp = hp;
    SetMonData(BattleSystem_GetPartyPokemon(battleSystem, battler, ctx->partySlots[battler]), MON_DATA_HP, &hp);
}

BOOL Cfru_TryDisableMove(CfruBattleContext *ctx, int battler, u16 move) {
    CfruBattleMon *mon = &ctx->mons[battler];
    int slot = Battler_SlotForMove(mon, move);
    if (move == MOVE_NONE || mon->disabledMove || slot == 4 || !mon->pp[slot]) {
        return FALSE;
    }
    mon->disabledMove = move;
    mon->timers = (mon->timers & ~7u) | 4;
    ctx->messageMove = move;
    return TRUE;
}

BOOL Cfru_TryCursedBody(CfruBattleContext *ctx, u32 *script) {
    CfruTurnDamage *hit = &ctx->damage[ctx->defender];
    // Ignore moves Diamond marked unsuccessful, even if an earlier hit dealt damage.
    if ((ctx->moveStatus & 0x801FDA49) || ctx->attacker == ctx->defender
        || !ctx->mons[ctx->attacker].hp || (!hit->physicalDamage && !hit->specialDamage)
        || ctx->currentMove == MOVE_FUTURE_SIGHT || ctx->currentMove == MOVE_DOOM_DESIRE) {
        return FALSE;
    }
    if (LCRandom() % 3 || !Cfru_TryDisableMove(ctx, ctx->attacker, (u16)ctx->currentMove)) {
        return FALSE;
    }
    *script = 293;
    return TRUE;
}
#endif
