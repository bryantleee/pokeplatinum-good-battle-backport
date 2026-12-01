#ifdef CFRU
#include "battle/cfru/engine.h"

extern const u32 gCfruBattleContextSize;
u32 *Cfru_ScriptVar(void *system, void *ctx, int variable);
int Battler_Ability(void *ctx, int battler);
int BattleSystem_GetMaxBattlers(void *system);
int BattleSystem_GetBattleType(void *system);
BOOL Cfru_IsSoundMove(int move);
int Battler_HeldItem(void *ctx, int battler);
int Battler_IsTrapped(void *system, void *ctx, int battler);
int BattleSystem_CalcMoveDamage(void *system,void *ctx,int move,u32 side,u32 field,int power,int type,int attacker,int target,int critical);
int BattleSystem_ApplyTypeChart(void *system,void *ctx,int move,int type,int attacker,int defender,int damage,u32 *result);
void BattleMon_CopyToParty(void *system, void *ctx, int battler);
struct Pokemon *BattleSystem_GetPartyPokemon(void *system, int battler, int slot);
u16 Cfru_ModifyStatByNature(u8 nature, u16 value, u8 stat);

static CfruMoveState *MoveState(void *ctx) {
    return (CfruMoveState *)((u8 *)ctx + gCfruBattleContextSize - sizeof(CfruMegaState) - sizeof(CfruMoveState));
}

void Cfru_ClearMoveVolatiles(void *ctx, int battler) {
    CfruMoveState *state = MoveState(ctx);
    state->splinterTurns[battler] = 0;
    state->gmaxBinder[battler] = 0;
    state->noRetreat[battler] = 0;
    state->lastIncrease[battler] = 0;
    state->lastDrop[battler] = state->actedTurn[battler] = state->failedTurn[battler] = 0;
    state->octolock[battler] = state->grounded[battler] = 0;
    state->shieldMove[battler] = 0;
    state->telekinesisUntil[battler] = state->powderTurn[battler] = state->redirectTurn[battler] = 0;
    state->extraType[battler] = 0;
    state->previousTarget[battler] = 0;
    state->waitingPledge[battler] = 0;
    if (state->skyTarget[battler]) {
        int victim = state->skyTarget[battler] - 1;
        state->skyCaptor[victim] = 0;
        *(u32 *)((u8 *)ctx + 0x2DC0 + 0xC0 * victim) &= ~64u;
    }
    if (state->skyCaptor[battler]) state->skyTarget[state->skyCaptor[battler] - 1] = 0;
    state->skyTarget[battler] = state->skyCaptor[battler] = 0;
    {
        int i;
        for (i = 0; i < 4; ++i) if (state->octolock[i] == battler + 1) state->octolock[i] = 0;
    }
    state->tarred[battler] = 0;
    state->focusUntil[battler] = 0;
    state->throatUntil[battler] = 0;
    state->electrifiedTurn[battler] = 0;
}

void Cfru_RecordStatIncrease(void *ctx, int battler) {
    u32 turn = *Cfru_ScriptVar(NULL, ctx, 25);
    MoveState(ctx)->lastIncrease[battler] = turn + 1;
}

void Cfru_RecordMoveResult(void *context) {
    Cfru_FormMoveResult(context);
    u8 *ctx = context;
    int attacker = *(int *)(ctx + 0x64);
    u32 turn = *(u32 *)(ctx + 0x150) + 1;
    int target = *(int *)(ctx + 0x6C);
    if (target >= 0 && target < 4) MoveState(ctx)->previousTarget[attacker] = (u8)(target + 1);
    MoveState(ctx)->actedTurn[attacker] = turn;
    if (*(u32 *)(ctx + 0x216C) & 0x801FDA49) MoveState(ctx)->failedTurn[attacker] = turn;
}

void Cfru_FinishInstruct(void *context);
void Cfru_FinishInstruct(void *context) {
    u8 *ctx = context;
    CfruMoveState *state = MoveState(ctx);
    if (state->instructedBy) {
        int caller = state->instructedBy - 1;
        state->actedTurn[caller] = 1 + *(u32 *)(ctx + 0x150);
        ((u16 *)(ctx + 0x307C))[caller] = MOVE_INSTRUCT;
        *(int *)(ctx + 0x64) = caller;
        state->instructedBy = 0;
    }
}

void Cfru_RecordStatDrop(void *context, int battler) {
    Cfru_RecordIntimidateItem(context,battler);
    Cfru_QueueStatResponse(context,battler);
    MoveState(context)->lastDrop[battler] = 1 + *Cfru_ScriptVar(NULL, context, 25);
}

BOOL Cfru_IsProtection(int move) {
    return move == MOVE_PROTECT || move == MOVE_DETECT || move == MOVE_ENDURE || move == MOVE_KINGS_SHIELD ||
        move == MOVE_SPIKY_SHIELD || move == MOVE_BANEFUL_BUNKER || move == MOVE_OBSTRUCT;
}

int Cfru_MovePriority(void *ctx, int battler, int move);
int Cfru_ShieldRule(void *context, int attacker, int defender, int move) {
    u8 *ctx = context;
    const MoveTable *entry = (const MoveTable *)((u8 *)Cfru_GetMoveTable(ctx) + 16 * move);
    CfruMoveState *state = MoveState(ctx);
    u32 turn = *(u32 *)(ctx + 0x150) + 1;
    int side = defender & 1;
    const CfruMegaState *gimmicks = (const CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
    BOOL unseen = (entry->flags & 3) == 3 && Battler_Ability(ctx,attacker) == ABILITY_UNSEEN_FIST;
    if (unseen && !(gimmicks->maxGuard & (1 << defender)) && entry->class != CLASS_STATUS) return 2;
    if (state->teamGuardTurn[side] == turn && ((attacker ^ defender) & 1)) {
        switch (state->teamGuardMove[side]) {
        case MOVE_WIDE_GUARD: if (entry->range == 4 || entry->range == 8) return 1; break;
        case MOVE_QUICK_GUARD: if (Cfru_MovePriority(ctx, attacker, move) > 0 && (entry->flags & 2)) return 1; break;
        case MOVE_CRAFTY_SHIELD: if (entry->class == CLASS_STATUS && entry->range == 0) return 1; break;
        case MOVE_MAT_BLOCK: if (entry->class != CLASS_STATUS && (entry->flags & 2)) return 1; break;
        }
    }
    if (state->shieldTurn[defender] == turn && entry->class == CLASS_STATUS
        && (state->shieldMove[defender] == MOVE_OBSTRUCT || state->shieldMove[defender] == MOVE_KINGS_SHIELD)) return 2;
    return 0;
}

BOOL Cfru_BlocksSound(void *ctx, int attacker) {
    u32 end = MoveState(ctx)->throatUntil[attacker];
    return end && end > *Cfru_ScriptVar(NULL, ctx, 25) && Cfru_IsSoundMove(*(int *)((u8 *)ctx + 0x3044));
}

static BOOL ItemCanBeRemoved(u8 *ctx, int attacker, int defender, BattleMoveMon *mon) {
    if (!mon->item || mon->ability == ABILITY_MULTITYPE || Cfru_ItemLocked(ctx,defender)) return FALSE;
    return attacker == defender || Battler_Ability(ctx, defender) != ABILITY_STICKY_HOLD;
}

int Cfru_KnockOffPower(void *system, u8 *ctx, int target, int power);
int Cfru_KnockOffPower(void *system, u8 *ctx, int target, int power) {
    BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + 0xC0 * target);
    if (!mon->item || (!(target & 1) && !(BattleSystem_GetBattleType(system) & 1)) || Cfru_ItemLocked(ctx,target)) return power;
    return power + power / 2;
}

BOOL Cfru_BeakBlastReady(void *context, int battler) {
    u8 *ctx = context;
    return *(u16 *)(ctx + 0x30B4 + 2 * battler) == MOVE_BEAK_BLAST
        && MoveState(ctx)->actedTurn[battler] != 1 + *(u32 *)(ctx + 0x150);
}

void Cfru_QueueBerryHealing(void *context, int holder);
void Cfru_RecordBerry(void *context, int holder);
void Cfru_RecordBerry(void *context, int holder) {
    u8 *ctx = context;
    int script = *(int *)(ctx + 0xB0);
    int eater = holder;
    u16 item = *(u16 *)(ctx + 0x2DB8 + holder * 0xC0);
    if (!ItemIdIsBerry(item)) return;
    // Native Pluck eats the opponent's berry; the remaining listed scripts consume their own holder's berry.
    switch (script) {
    case 219: eater = *(int *)(ctx + 0x64); break;
    case 21: case 121: case 264: case 266: case 278: case 290: case 327: break;
    default: return;
    }
    Cfru_QueueBerryHealing(ctx,eater);
    MoveState(ctx)->berryParty[eater] |= (u8)(1 << ctx[0x219C + eater]);
}

BOOL Cfru_AllowRedirect(void *context, int attacker, int move, int center);
BOOL Cfru_AllowRedirect(void *context, int attacker, int move, int center) {
    u8 *ctx = context;
    BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + attacker * 0xC0);
    if (move == MOVE_SNIPE_SHOT || Battler_Ability(ctx,attacker) == ABILITY_STALWART) return FALSE;
    return MoveState(ctx)->redirectTurn[center] != *(u32 *)(ctx + 0x150) + 1 ||
        (mon->types[0] != TYPE_GRASS && mon->types[1] != TYPE_GRASS && Cfru_ExtraType(ctx,attacker) != TYPE_GRASS &&
         Battler_Ability(ctx,attacker) != ABILITY_OVERCOAT && Battler_HeldItem(ctx,attacker) != ITEM_SAFETY_GOGGLES);
}

enum {MAX_TARGET = 1, RAID = 2, RAID_BOSS = 4, SKY = 8};
static const u8 sBattleMoveRestrictions[CFRU_LAST_MOVE + 1] = {
    [MOVE_HEADLONG_RUSH] = SKY,
    [MOVE_CHLOROBLAST] = RAID_BOSS,
    [MOVE_WHIRLWIND] = MAX_TARGET,
    [MOVE_SLAM] = SKY,
    [MOVE_STOMP] = SKY,
    [MOVE_BODY_SLAM] = SKY,
    [MOVE_ROAR] = MAX_TARGET,
    [MOVE_SURF] = SKY,
    [MOVE_LOW_KICK] = MAX_TARGET,
    [MOVE_SEISMIC_TOSS] = SKY,
    [MOVE_EARTHQUAKE] = SKY,
    [MOVE_FISSURE] = SKY,
    [MOVE_DIG] = SKY,
    [MOVE_SELF_DESTRUCT] = RAID,
    [MOVE_EXPLOSION] = RAID,
    [MOVE_SUPER_FANG] = RAID,
    [MOVE_SUBSTITUTE] = SKY,
    [MOVE_THIEF] = RAID,
    [MOVE_PROTECT] = RAID_BOSS,
    [MOVE_SPIKES] = SKY,
    [MOVE_DESTINY_BOND] = RAID,
    [MOVE_PERISH_SONG] = RAID,
    [MOVE_DETECT] = RAID_BOSS,
    [MOVE_PAIN_SPLIT] = RAID_BOSS,
    [MOVE_MAGNITUDE] = SKY,
    [MOVE_MEMENTO] = RAID_BOSS,
    [MOVE_FOCUS_PUNCH] = RAID_BOSS,
    [MOVE_INGRAIN] = SKY,
    [MOVE_KNOCK_OFF] = RAID,
    [MOVE_ENDEAVOR] = RAID_BOSS,
    [MOVE_DIVE] = SKY,
    [MOVE_MUD_SPORT] = SKY,
    [MOVE_MUDDY_WATER] = SKY,
    [MOVE_FRENZY_PLANT] = SKY,
    [MOVE_COVET] = RAID,
    [MOVE_WATER_SPORT] = SKY,
    [MOVE_GRAVITY] = SKY,
    [MOVE_HEALING_WISH] = RAID_BOSS,
    [MOVE_PLUCK] = RAID,
    [MOVE_TOXIC_SPIKES] = SKY,
    [MOVE_EARTH_POWER] = SKY,
    [MOVE_GRASS_KNOT] = MAX_TARGET | SKY,
    [MOVE_BUG_BITE] = RAID,
    [MOVE_LUNAR_DANCE] = RAID_BOSS,
    [MOVE_BULLDOZE] = SKY,
    [MOVE_DRUM_BEATING] = SKY,
    [MOVE_FINAL_GAMBIT] = RAID_BOSS,
    [MOVE_PRECIPICE_BLADES] = SKY,
    [MOVE_LANDS_WRATH] = SKY,
    [MOVE_THOUSAND_WAVES] = SKY,
    [MOVE_MIND_BLOWN] = RAID_BOSS,
    [MOVE_STEEL_BEAM] = RAID_BOSS,
    [MOVE_HEAVY_SLAM] = MAX_TARGET | SKY,
    [MOVE_HEAT_CRASH] = MAX_TARGET | SKY,
    [MOVE_ELECTRIC_TERRAIN] = SKY,
    [MOVE_GRASSY_TERRAIN] = SKY,
    [MOVE_MISTY_TERRAIN] = SKY,
    [MOVE_PSYCHIC_TERRAIN] = SKY,
    [MOVE_INCINERATE] = RAID,
    [MOVE_MISTY_EXPLOSION] = RAID,
    [MOVE_GEOMANCY] = SKY,
    [MOVE_ROTOTILLER] = SKY,
    [MOVE_SMACK_DOWN] = SKY,
    [MOVE_KINGS_SHIELD] = RAID_BOSS,
    [MOVE_SPIKY_SHIELD] = RAID_BOSS,
    [MOVE_THOUSAND_ARROWS] = SKY,
    [MOVE_BANEFUL_BUNKER] = RAID_BOSS,
    [MOVE_MAT_BLOCK] = RAID_BOSS | SKY,
    [MOVE_QUICK_GUARD] = RAID_BOSS,
    [MOVE_WIDE_GUARD] = RAID_BOSS,
    [MOVE_OBSTRUCT] = RAID_BOSS,
    [MOVE_BEAK_BLAST] = RAID_BOSS,
    [MOVE_SHELL_TRAP] = RAID_BOSS,
    [MOVE_GRASS_PLEDGE] = SKY,
    [MOVE_FIRE_PLEDGE] = SKY,
    [MOVE_WATER_PLEDGE] = SKY,
    [MOVE_FLYING_PRESS] = SKY,
    [MOVE_INSTRUCT] = RAID,
    [MOVE_SKY_DROP] = MAX_TARGET,
};

BOOL Cfru_FormatForbidsMove(u8 *ctx, int attacker, int target, unsigned move);
BOOL Cfru_FormatForbidsMove(u8 *ctx, int attacker, int target, unsigned move) {
    CfruMegaState *state = (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
    unsigned flags;
    if (move > CFRU_LAST_MOVE) return FALSE;
    flags = sBattleMoveRestrictions[move];
    if ((flags & SKY) && Cfru_FacilityMode() == FACILITY_SKY) return TRUE;
    if (target >= 0 && target < 4 && state->maxTurns[target] && (flags & MAX_TARGET)) return TRUE;
    return state->raidStars && ((flags & RAID) || (attacker == 1 && (flags & RAID_BOSS)));
}

int Cfru_FormatMoveMessage(u8 *ctx, int attacker, int slot);
int Cfru_FormatMoveMessage(u8 *ctx, int attacker, int slot) {
    const BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + 0xC0 * attacker);
    int move = mon->moves[slot];
    if (Cfru_FormatForbidsMove(ctx,attacker,-1,(unsigned)move))
        return Cfru_FacilityMode() == FACILITY_SKY ? 1326 : 1327;
    if (MoveState(ctx)->throatUntil[attacker] > *(u32 *)(ctx+0x150) && Cfru_IsSoundMove(move)) return 1328;
    return 0;
}

u32 Cfru_UnusableMoveMask(u8 *ctx, int attacker, u32 mask, u32 checks);
u32 Cfru_UnusableMoveMask(u8 *ctx, int attacker, u32 mask, u32 checks) {
    const BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + 0xC0 * attacker);
    u32 turn = *(u32 *)(ctx + 0x150);
    for (int i = 0; i < 4; ++i) {
        int move = mon->moves[i];
        if ((checks & 0x100) && Cfru_FormatForbidsMove(ctx,attacker,-1,(unsigned)move)) mask |= 1u << i;
        if ((checks & 4) && MoveState(ctx)->throatUntil[attacker] > turn && Cfru_IsSoundMove(move)) mask |= 1u << i;
    }
    return mask;
}

int Cfru_MoveImmune(void *context, int attacker, int target, int type);
int Cfru_MoveImmune(void *context, int attacker, int target, int type) {
    u8 *ctx = context;
    CfruMoveState *state = MoveState(ctx);
    BattleMoveMon *user = (BattleMoveMon *)(ctx + 0x2D40 + 0xC0 * attacker);
    u32 turn = *(u32 *)(ctx + 0x150);
    if (Cfru_FormatForbidsMove(ctx,attacker,target,*(u32 *)(ctx+0x3044))) return 75;
    if (state->skyCaptor[attacker]) return 329;
    if (state->powderTurn[attacker] == turn + 1 && type == TYPE_FIRE) {
        int amount = user->maxHp / 4;
        *Cfru_ScriptVar(NULL, ctx, 20) = attacker;
        *Cfru_ScriptVar(NULL, ctx, 32) = Battler_Ability(ctx,attacker) == ABILITY_MAGIC_GUARD ? 0 : -(amount ? amount : 1);
        return 328;
    }
    if (type == TYPE_GROUND && target >= 0 && target < 4 && (state->telekinesisUntil[target] > turn || Cfru_CircusMagnetism(ctx,target)) &&
        !Cfru_IsGrounded(ctx,target) && *(int *)(ctx + 0x3044) != MOVE_THOUSAND_ARROWS) return 330;
    return 0;
}

int Cfru_ResidualMoveScript(void *context, int battler);
int Cfru_ResidualMoveScript(void *context, int battler) {
    u8 *ctx = context;
    CfruMoveState *state = MoveState(ctx);
    if (state->splinterTurns[battler] || state->octolock[battler] || state->pledgeTurns[PLEDGE_FIRE][battler & 1] || Cfru_BadThoughts(ctx,battler)) return 335;
    return Cfru_GrassyRecovery(ctx,battler) ? 312 : 0;
}

BOOL Cfru_CannotSwitch(void *context, int battler);
BOOL Cfru_CannotSwitch(void *context, int battler) {
    u8 *ctx = context;
    BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + battler * 0xC0);
    CfruMoveState *state = MoveState(ctx);
    return state->skyCaptor[battler] || ((state->fairyLockUntil > *(u32 *)(ctx + 0x150) || (Cfru_CircusFlags() & (1u<<14)))
        && mon->types[0] != TYPE_GHOST && mon->types[1] != TYPE_GHOST && state->extraType[battler] != TYPE_GHOST);
}

BOOL Cfru_SwitchBlocked(void *system, void *context, int battler);
BOOL Cfru_SwitchBlocked(void *system, void *context, int battler) {
    u8 *ctx = context;
    BattleMoveMon *mons = (BattleMoveMon *)(ctx+0x2D40);
    BattleMoveMon *mon = &mons[battler];
    CfruMoveState *state = MoveState(ctx);
    if (state->skyCaptor[battler]) return TRUE;
    if (mon->types[0] == TYPE_GHOST || mon->types[1] == TYPE_GHOST || state->extraType[battler] == TYPE_GHOST ||
        Battler_HeldItem(ctx,battler) == ITEM_SHED_SHELL) return FALSE;
    if (Cfru_CannotSwitch(ctx,battler) || (mon->volatileStatus & 0x0400E000) ||
        (*(u32 *)((u8 *)mon+0x80) & (1<<10))) return TRUE;
    for (int enemy = (battler & 1)^1; enemy < BattleSystem_GetMaxBattlers(system); enemy += 2) {
        if (!mons[enemy].hp || (ctx[0x3108] & (1<<enemy))) continue;
        switch (Battler_Ability(ctx,enemy)) {
        case ABILITY_SHADOW_TAG: if (Battler_Ability(ctx,battler) != ABILITY_SHADOW_TAG) return TRUE; break;
        case ABILITY_ARENA_TRAP: if (Cfru_IsGrounded(ctx,battler)) return TRUE; break;
        case ABILITY_MAGNET_PULL:
            if (mon->types[0] == TYPE_STEEL || mon->types[1] == TYPE_STEEL || state->extraType[battler] == TYPE_STEEL) return TRUE;
            break;
        }
    }
    return FALSE;
}

int Cfru_PledgeSpeed(void *ctx, int battler, int speed);
int Cfru_PledgeSpeed(void *ctx, int battler, int speed) {
    CfruMoveState *state = MoveState(ctx);
    return state->pledgeTurns[PLEDGE_SWAMP][battler & 1] ? (speed / 4 ? speed / 4 : 1) : speed;
}
BOOL Cfru_Rainbow(void *ctx);
BOOL Cfru_Rainbow(void *context) {
    u8 *ctx = context;
    CfruMoveState *state = MoveState(ctx);
    int side = *(int *)(ctx + 0x64) & 1;
    return state->pledgeTurns[PLEDGE_RAINBOW][side] != 0;
}
BOOL Cfru_IgnoreAccuracy(void *context, int target, int move);
BOOL Cfru_IgnoreAccuracy(void *context, int target, int move) {
    u8 *ctx = context;
    if ((*(u32 *)(ctx + 0x2DC0 + 0xC0 * target) & (1 << 8)) && Cfru_HitsMinimized(move)) return TRUE;
    return MoveState(ctx)->telekinesisUntil[target] > *(u32 *)(ctx + 0x150) && *(u16 *)((u8 *)Cfru_GetMoveTable(ctx) + 16 * move) != 38;
}

BOOL Cfru_MoveThaws(void *ctx, BOOL target);
BOOL Cfru_MoveThaws(void *ctx, BOOL target) {
    switch (*(int *)((u8 *)ctx + 0x3044)) {
    case MOVE_SCALD: case MOVE_STEAM_ERUPTION: case MOVE_SCORCHING_SANDS: return TRUE;
    case MOVE_FLAME_WHEEL: case MOVE_SACRED_FIRE: case MOVE_FLARE_BLITZ: case MOVE_FUSION_FLARE:
    case MOVE_BURN_UP: case MOVE_PYRO_BALL: return !target;
    default: return FALSE;
    }
}

BOOL Cfru_CanHitAirborne(void *ctx, int attacker, int target, int move);
BOOL Cfru_CanHitAirborne(void *ctx, int attacker, int target, int move) {
    return move == MOVE_HURRICANE || move == MOVE_SMACK_DOWN || move == MOVE_THOUSAND_ARROWS ||
        (move == MOVE_SKY_DROP && MoveState(ctx)->skyTarget[attacker] == target + 1);
}

BOOL Cfru_BannedByGravity(int move);
BOOL Cfru_BannedByGravity(int move) {
    switch (move) {
    case MOVE_FLY: case MOVE_JUMP_KICK: case MOVE_HIGH_JUMP_KICK: case MOVE_SPLASH:
    case MOVE_BOUNCE: case MOVE_MAGNET_RISE: case MOVE_TELEKINESIS: case MOVE_SKY_DROP:
    case MOVE_FLYING_PRESS: return TRUE;
    default: return FALSE;
    }
}

int Cfru_TargetRange(void *context,int attacker,int move,int normal);
int Cfru_TargetRange(void *context,int attacker,int move,int normal) {
    u8 *ctx = context;
    if (move == MOVE_EXPANDING_FORCE) {
        int range = (*(u32 *)(ctx + 0x180) & (1 << 22)) && Cfru_IsGrounded(ctx,attacker) ? 4 : 0;
        Cfru_GetMoveTable(ctx)[move].range = (u16)range;
        return range;
    }
    return normal;
}

extern const u8 gCfruTypeChart[][3];
u32 Cfru_HeldMatchup(int move, const u8 *row, void *ctx, int target) {
    u32 factor = Cfru_MoveMatchup(move,row);
    return !factor && Battler_HeldItem(ctx,target) == ITEM_RING_TARGET ? 10 : factor;
}

u32 Cfru_PreviewHeldMatchup(int move, const u8 *row, int holdEffect) {
    u32 factor = Cfru_MoveMatchup(move,row);
    return !factor && holdEffect == HOLD_EFFECT_RING_TARGET ? 10 : factor;
}

u32 Cfru_LocalWeather(void *ctx, int battler, u32 field) {
    return (field & 0x33) && Battler_HeldItem(ctx,battler) == ITEM_UTILITY_UMBRELLA ? field & ~0x33u : field;
}

int Cfru_ScriptBattler(void *system, void *ctx, int selector);
BOOL Cfru_NativeWeatherEnd(void *system, void *ctx);
BOOL Cfru_NativeWeatherHeal(void *system, void *ctx);
BOOL Cfru_NativeWeatherBall(void *system, void *ctx);

BOOL Cfru_WeatherCommand(void *system, u8 *ctx);
BOOL Cfru_WeatherCommand(void *system, u8 *ctx) {
    unsigned *script = (unsigned *)(ctx+0x2700) + *(unsigned *)(ctx+0xB4);
    int battler = script[0] == 109 ? Cfru_ScriptBattler(system,ctx,(int)script[1]) : *(int *)(ctx+0x64);
    u32 *field = (u32 *)(ctx+0x180), original = *field;
    *field = Cfru_LocalWeather(ctx,battler,original);
    // These three synchronous Diamond commands only read the weather word.
    BOOL result = script[0] == 109 ? Cfru_NativeWeatherEnd(system,ctx) :
                  script[0] == 118 ? Cfru_NativeWeatherHeal(system,ctx) : Cfru_NativeWeatherBall(system,ctx);
    *field = original;
    return result;
}

BOOL Cfru_ScriptUmbrella(void *context);
BOOL Cfru_ScriptUmbrella(void *context) {
    u8 *ctx = context;
    int move = *(int *)(ctx+0x3044), script = *(int *)(ctx+0xB0);
    int owner = (script == 151 && (move == MOVE_SOLAR_BEAM || move == MOVE_SOLAR_BLADE)) ?
                *(int *)(ctx+0x64) : *(int *)(ctx+0x94);
    return owner >= 0 && owner < 4 && (*(u32 *)(ctx+0x180) & 0x30) && Battler_HeldItem(ctx,owner) == ITEM_UTILITY_UMBRELLA;
}

BOOL Cfru_SolarPenalty(void *ctx,int user,int move,u32 field);
BOOL Cfru_SolarPenalty(void *ctx,int user,int move,u32 field) {
    return (move == MOVE_SOLAR_BEAM || move == MOVE_SOLAR_BLADE) && (field & 0x80CF)
           && Battler_HeldItem(ctx,user) != ITEM_UTILITY_UMBRELLA;
}

BOOL Cfru_SunnyFlowerGift(void *context,int battler);
BOOL Cfru_SunnyFlowerGift(void *context,int battler) {
    u8 *ctx = context;
    for (int i = battler & 1; i < 4; i += 2) {
        if (*(int *)(ctx+0x2D8C+0xC0*i) && Battler_Ability(ctx,i) == ABILITY_FLOWER_GIFT &&
            Battler_HeldItem(ctx,i) != ITEM_UTILITY_UMBRELLA) return TRUE;
    }
    return FALSE;
}

void Cfru_GmaxBind(void *context, int source, int target, int move) {
    u8 *ctx = context;
    BattleMoveMon *mon = (BattleMoveMon *)(ctx+0x2D40+0xC0*target);
    CfruMoveState *state = MoveState(ctx);
    if (mon->volatileStatus & (7u<<13)) return;
    int item = Battler_HeldItem(ctx,source);
    int turns = item == ITEM_GRIP_CLAW ? 7 : 4 + (LCRandom() & 1);
    mon->volatileStatus |= (u32)turns<<13;
    // A Max trap persists after its setter leaves. Diamond clears a normal bind
    // on the native owner's departure, so only the trapped mon owns this timer.
    u32 *links = (u32 *)((u8 *)mon+0x8C);
    *links = (*links & ~(3u<<6)) | (u32)target<<6;
    *(u16 *)((u8 *)mon+0xAA) = (u16)(move <= 1220 ? MOVE_SAND_TOMB : MOVE_FIRE_SPIN);
    state->gmaxBinder[target] = (u8)(source+1);
    state->gmaxBinderSlot[target] = ctx[0x219C+source];
    state->gmaxBand[target] = item == ITEM_BINDING_BAND;
}

int Cfru_BindingLoss(void *context, int target) {
    u8 *ctx = context;
    BattleMoveMon *mon = (BattleMoveMon *)(ctx+0x2D40+0xC0*target);
    int link = (*(u32 *)((u8 *)mon+0x8C)>>6) & 3;
    int move = *(u16 *)((u8 *)mon+0xAA);
    CfruMoveState *state = MoveState(ctx);
    BOOL band;
    if (state->gmaxBinder[target] && (move == MOVE_SAND_TOMB || move == MOVE_FIRE_SPIN)) {
        link = state->gmaxBinder[target]-1;
        band = state->gmaxBand[target] || (state->gmaxBinderSlot[target] == ctx[0x219C+link]
               && Battler_HeldItem(ctx,link) == ITEM_BINDING_BAND);
    } else band = Battler_HeldItem(ctx,link) == ITEM_BINDING_BAND;
    int factor = ((CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState)))->hpMultiplier[target];
    int loss = mon->maxHp/(factor ? factor : 1)/(band ? 6 : 8);
    return loss ? -loss : -1;
}

static BOOL DartHits(u8 *ctx, int target) {
    BattleMoveMon *mon = (BattleMoveMon *)(ctx + 0x2D40 + 0xC0 * target);
    int i, multiplier = 4, extra = MoveState(ctx)->extraType[target];
    if (!mon->hp || (ctx[0x3108] & (1 << target)) || (*(u32 *)(ctx + 0x1D4 + 0x40 * target) & 4) ||
        (*(u32 *)((u8 *)mon + 0x80) & 0x200400C0)) return FALSE;
    for (i = 0; gCfruTypeChart[i][0] != 255; ++i) {
        const u8 *row = gCfruTypeChart[i];
        if (row[0] == TYPE_DRAGON && (row[1] == mon->types[0] || row[1] == mon->types[1] || (extra && row[1] == extra)))
            multiplier = multiplier * (int)Cfru_HeldMatchup(MOVE_DRAGON_DARTS,row,ctx,target) / 10;
    }
    return multiplier > 0 && (Battler_Ability(ctx,target) != ABILITY_WONDER_GUARD || multiplier > 4);
}

int Cfru_FirstDart(void *system, u8 *ctx, int attacker, int target);
int Cfru_FirstDart(void *system, u8 *ctx, int attacker, int target) {
    if (target >= 4 || BattleSystem_GetMaxBattlers(system) < 4 || !((attacker ^ target) & 1)) return target;
    return !DartHits(ctx,target) && DartHits(ctx,target ^ 2) ? target ^ 2 : target;
}

BOOL Cfru_SecondDart(void *system, u8 *ctx);
BOOL Cfru_SecondDart(void *system, u8 *ctx) {
    int attacker = *(int *)(ctx + 0x64), target = *(int *)(ctx + 0x6C);
    if (*(int *)(ctx + 0x3044) != MOVE_DRAGON_DARTS || ctx[0x217C] != 2 || target >= 4 ||
        BattleSystem_GetMaxBattlers(system) < 4 || !((target ^ attacker) & 1) || !DartHits(ctx,target ^ 2)) return FALSE;
    *(int *)(ctx + 0x6C) = target ^ 2;
    return TRUE;
}

extern int Cfru_AIAbilityScore(void *context, int attacker, int target, int move, int score);
static int CourtValue(u8 *ctx, int side) {
    u32 flags = *(u32 *)(ctx + 0x1BC + 4 * side);
    CfruMoveState *state = MoveState(ctx);
    CfruMegaState *gimmick = (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
    int value = 0;
    const u16 benefits[] = {1, 2, 8, 64, 0x300, 0x7000};
    for (int i = 0; i < NELEMS(benefits); ++i) if (flags & benefits[i]) ++value;
    if (state->veil[side]) ++value;
    if (state->pledgeTurns[PLEDGE_RAINBOW][side]) ++value;
    if (state->pledgeTurns[PLEDGE_FIRE][side]) --value;
    if (state->pledgeTurns[PLEDGE_SWAMP][side]) --value;
    if (gimmick->chipTurns[side]) --value;
    if (gimmick->steelHazard & (1 << side)) --value;
    if (state->web[side]) --value;
    if (flags & 128) --value;
    value -= (int)(*(u32 *)(ctx + 0x1C8 + 8 * side) & 3);
    value -= (int)((*(u32 *)(ctx + 0x1C8 + 8 * side) >> 2) & 3);
    return value;
}

static void SwapSides(u8 pair[2]) {
    u8 left = pair[0];
    pair[0] = pair[1];
    pair[1] = left;
}

void Cfru_AIScoreMoves(void *system, u8 *ctx, int attacker);
void Cfru_AIScoreMoves(void *system, u8 *ctx, int attacker) {
    int i, move, score, target = ctx[0x3D0], battlers = BattleSystem_GetMaxBattlers(system);
    BattleMoveMon *mons = (BattleMoveMon *)(ctx + 0x2D40), *user = &mons[attacker], *foe;
    CfruMoveState *state = MoveState(ctx);
    u32 field = *(u32 *)(ctx + 0x180), turn = *(u32 *)(ctx + 0x150);
    if (target >= battlers) target = attacker ^ 1;
    foe = &mons[target];
    for (i = 0; i < 4; ++i) {
        move = user->moves[i];
        int scoredMove = move;
        if (move == MOVE_NATURE_POWER) scoredMove = (int)Cfru_TerrainMoveRule(ctx,1,(unsigned)move);
        score = Cfru_AIAbilityScore(ctx, attacker, target, scoredMove, ctx[0x358+i]);
        if (Cfru_FormatForbidsMove(ctx,attacker,target,(unsigned)move)) score = 0;
        if (move == MOVE_DARK_VOID && user->species != SPECIES_DARKRAI) score = 0;
        if (move == MOVE_CAMOUFLAGE) {
            int type = (int)Cfru_TerrainMoveRule(ctx,0,TYPE_NONE);
            if (type != TYPE_NONE && (user->types[0] == type || user->types[1] == type || state->extraType[attacker] == type)) score = 0;
        }
        ctx[0x358+i] = (u8)score;
        if (move < CFRU_FIRST_MOVE || move > CFRU_LAST_MOVE || !score) continue;
        switch (move) {
        case MOVE_BELCH: {
            CfruMegaState *gimmick = (CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
            if (!(gimmick->raidStars && attacker == 1) && !(state->berryParty[attacker] & (1 << ctx[0x219C+attacker]))) score = 0;
            break;
        }
        case MOVE_AURA_WHEEL: if (user->species != SPECIES_MORPEKO) score = 0; break;
        case MOVE_MAT_BLOCK: if (turn != *(u32 *)((u8 *)user+0x94)) score = 0; break;
        case MOVE_STUFF_CHEEKS: if (!ItemIdIsBerry(user->item)) score = 0; break;
        case MOVE_STICKY_WEB: score += state->web[(attacker ^ 1) & 1] ? -100 : 2; break;
        case MOVE_AURORA_VEIL: score += state->veil[attacker & 1] || !(field & 0xC0) ? -100 : 3; break;
        case MOVE_ELECTRIC_TERRAIN: score += field & (1 << 19) ? -100 : 1; break;
        case MOVE_GRASSY_TERRAIN: score += field & (1 << 20) ? -100 : 1; break;
        case MOVE_MISTY_TERRAIN: score += field & (1 << 21) ? -100 : 1; break;
        case MOVE_PSYCHIC_TERRAIN: score += field & (1 << 22) ? -100 : 1; break;
        case MOVE_COTTON_GUARD: score += user->stages[2] == 12 ? -100 : (user->stages[2] < 9 ? 1 : 0); break;
        case MOVE_SHELL_SMASH: case MOVE_SHIFT_GEAR:
            score += user->stages[1] == 12 && user->stages[3] == 12 ? -100 : (user->stages[3] == 6 && user->hp * 2 > user->maxHp ? 2 : -1);
            break;
        case MOVE_QUIVER_DANCE: case MOVE_GEOMANCY:
            score += user->stages[4] == 12 && user->stages[5] == 12 && user->stages[3] == 12 ? -100 : (user->stages[4] == 6 && user->hp * 2 > user->maxHp ? 2 : -1);
            break;
        case MOVE_NO_RETREAT: if (state->noRetreat[attacker]) score = 0; break;
        case MOVE_OCTOLOCK: if (state->octolock[target] || foe->types[0] == TYPE_GHOST || foe->types[1] == TYPE_GHOST || state->extraType[target] == TYPE_GHOST) score = 0; break;
        case MOVE_TAR_SHOT: if (state->tarred[target] && !foe->stages[3]) score = 0; break;
        case MOVE_TRICK_OR_TREAT: case MOVE_FORESTS_CURSE: {
            int added = move == MOVE_TRICK_OR_TREAT ? TYPE_GHOST : TYPE_GRASS;
            if (foe->types[0] == added || foe->types[1] == added || state->extraType[target] == added) score = 0;
            break;
        }
        case MOVE_AFTER_YOU: case MOVE_QUASH:
            if (battlers < 4 || state->actedTurn[target] == turn + 1 || !foe->hp ||
                (move == MOVE_AFTER_YOU ? (attacker^target)!=2 : !((attacker^target)&1))) score = 0;
            else if (move == MOVE_QUASH && *(u32 *)(ctx+0x21F0+4*target) > *(u32 *)(ctx+0x21F0+4*(attacker^2))) ++score;
            break;
        case MOVE_COACHING: case MOVE_AROMATIC_MIST: case MOVE_DECORATE:
            if (battlers<4 || (attacker^target)!=2 || !foe->hp) score=0;
            else if (move==MOVE_AROMATIC_MIST) score = foe->stages[5]==12 ? 0 : score+1;
            else if (move==MOVE_COACHING) score = foe->stages[1]==12 && foe->stages[2]==12 ? 0 : score+1;
            else score = foe->stages[1]==12 && foe->stages[4]==12 ? 0 : score+2;
            break;
        case MOVE_SPOTLIGHT: case MOVE_RAGE_POWDER:
            if (battlers < 4 || !mons[attacker^2].hp) score = 0;
            break;
        case MOVE_GRASS_PLEDGE: case MOVE_FIRE_PLEDGE: case MOVE_WATER_PLEDGE:
            if (battlers==4 && mons[attacker^2].hp) {
                for (int j=0; j<4; ++j) {
                    int partnerMove=mons[attacker^2].moves[j];
                    if (partnerMove>=MOVE_GRASS_PLEDGE && partnerMove<=MOVE_WATER_PLEDGE &&
                        partnerMove!=move && mons[attacker^2].pp[j]) { score+=2; break; }
                }
            }
            break;
        case MOVE_POWER_SHIFT:
            if (user->attack+user->specialAttack >= user->defense+user->specialDefense) score=0;
            else if (user->hp*2>user->maxHp) ++score;
            break;
        case MOVE_TAKE_HEART:
            if (user->status&0xD8) score+=2;
            else if (user->stages[4]==12 && user->stages[5]==12) score=0;
            break;
        case MOVE_VICTORY_DANCE: case MOVE_SHELTER:
            if (user->stages[2]==12 && user->stages[3]==12 && (move==MOVE_SHELTER || user->stages[1]==12)) score=0;
            else if (user->stages[3]==6 && user->hp*2>user->maxHp) score+=2;
            break;
        case MOVE_LUNAR_BLESSING:
            if (user->status || user->hp*2<user->maxHp) score+=3;
            else if (user->hp==user->maxHp && user->stages[7]==12) score=0;
            break;
        case MOVE_STONE_AXE: case MOVE_CEASELESS_EDGE:
            if (!state->splinterTurns[target] && foe->hp*2>foe->maxHp) ++score;
            break;
        case MOVE_STEEL_ROLLER:
            if (!(field & 0x780000)) score=0;
            break;
        case MOVE_HOLD_HANDS: case MOVE_CELEBRATE: case MOVE_HAPPY_HOUR: score = 0; break;
        case MOVE_COURT_CHANGE:
            score = CourtValue(ctx, (attacker & 1) ^ 1) > CourtValue(ctx, attacker & 1) ? score + 3 : 0;
            break;
        case MOVE_HEAL_PULSE: case MOVE_FLORAL_HEALING:
            if ((attacker ^ target) != 2 || !foe->hp || foe->hp >= foe->maxHp) score = 0;
            else score += foe->hp * 2 <= foe->maxHp ? 3 : 1;
            break;
        case MOVE_POLLEN_PUFF:
            if ((attacker ^ target) == 2) score = foe->hp > 0 && foe->hp < foe->maxHp ? score + 2 : 0;
            break;
        case MOVE_HYPERSPACE_FURY:
            if (user->species != SPECIES_HOOPA || (user->form & 31) != 1) score = 0;
            break;
        case MOVE_ELECTRIFY: case MOVE_POWDER:
            if (state->actedTurn[target] == turn + 1) score = 0;
            break;
        case MOVE_PARTING_SHOT:
            if (!foe->stages[1] && !foe->stages[4]) score = 0;
            break;
        case MOVE_INSTRUCT: {
            unsigned prior = ((u16 *)(ctx + 0x307C))[target];
            if ((attacker ^ target) != 2 || Cfru_BansInstruct(prior)) score = 0;
            break;
        }
        case MOVE_VENOM_DRENCH:
            if (!(foe->status & (8 | 128))) score = 0;
            break;
        case MOVE_PURIFY:
            if (!foe->status || ((attacker ^ target) & 1)) score = 0;
            break;
        case MOVE_SPECTRAL_THIEF:
            for (int n = 1; n < 8; ++n) if (foe->stages[n] > 6 && user->stages[n] < 12) ++score;
            break;
        case MOVE_LIFE_DEW: case MOVE_JUNGLE_HEALING:
            if (user->hp < user->maxHp || (battlers == 4 && mons[attacker ^ 2].hp && mons[attacker ^ 2].hp < mons[attacker ^ 2].maxHp)) ++score;
            else if (move != MOVE_JUNGLE_HEALING || (!user->status && (battlers < 4 || !mons[attacker ^ 2].status))) score = 0;
            break;
        case MOVE_SHORE_UP:
            score += user->hp == user->maxHp ? -100 : (user->hp * 2 < user->maxHp ? 3 : -1);
            break;
        case MOVE_BURN_UP:
            if (user->types[0] != TYPE_FIRE && user->types[1] != TYPE_FIRE && state->extraType[attacker] != TYPE_FIRE) score = 0;
            break;
        }
        ctx[0x358+i] = (u8)(score < 0 ? 0 : (score > 255 ? 255 : score));
    }
}

void Cfru_RipenBerry(void *system, void *ctx);
void Cfru_PartyBattleStats(BattleMoveMon *dest,struct Pokemon *source) {
    MI_CpuClear8(dest,sizeof(*dest));
    dest->species = (u16)GetMonData(source,MON_DATA_SPECIES,NULL);
    for (int i=0; i<5; ++i) (&dest->attack)[i] = (u16)GetMonData(source,MON_DATA_ATK+i,NULL);
    for (int i=0; i<8; ++i) dest->stages[i] = 6;
    dest->types[0] = (u8)GetMonData(source,MON_DATA_TYPE_1,NULL);
    dest->types[1] = (u8)GetMonData(source,MON_DATA_TYPE_2,NULL);
    dest->ability = (u8)GetMonData(source,MON_DATA_ABILITY,NULL);
    dest->item = (u16)GetMonData(source,MON_DATA_HELD_ITEM,NULL);
    dest->form = (u8)GetMonData(source,MON_DATA_FORM,NULL);
    dest->hp = (int)GetMonData(source,MON_DATA_HP,NULL);
    dest->maxHp = (int)GetMonData(source,MON_DATA_MAX_HP,NULL);
    dest->status = GetMonData(source,MON_DATA_STATUS,NULL);
    ((u8 *)dest)[0x34] = (u8)GetMonData(source,MON_DATA_LEVEL,NULL);
}

static int SplinterDamage(void *system,u8 *ctx,int target) {
    CfruMoveState *state = MoveState(ctx);
    BattleMoveMon *mons = (BattleMoveMon *)(ctx + 0x2D40);
    BattleMoveMon displaced;
    int from = state->splinterSource[target], move = state->splinterMove[target];
    int type = move == MOVE_STONE_AXE ? TYPE_ROCK : TYPE_DARK;
    int oldAttacker = *(int *)(ctx+0x64), oldTarget = *(int *)(ctx+0x6C), oldMove = *(int *)(ctx+0x3044);
    int slot = state->splinterSlot[target], oldExtraType;
    int amount;
    u32 flags = 0;
    BOOL switched = ctx[0x219C+from] != slot;
    if (switched) {
        struct Pokemon *source = BattleSystem_GetPartyPokemon(system,from,slot);
        int partner = from ^ 2;
        if (partner < BattleSystem_GetMaxBattlers(system) && mons[partner].hp &&
            BattleSystem_GetPartyPokemon(system,partner,ctx[0x219C+partner]) == source) {
            from = partner;
            switched = FALSE;
        } else {
            displaced = mons[from];
            oldExtraType = state->extraType[from];
            state->extraType[from] = 0;
            Cfru_PartyBattleStats(&mons[from],source);
        }
    }
    *(int *)(ctx+0x64) = from;
    *(int *)(ctx+0x6C) = target;
    *(int *)(ctx+0x3044) = move;
    amount = BattleSystem_CalcMoveDamage(system,ctx,move,*(u32 *)(ctx+0x1BC+4*(target&1)),*(u32 *)(ctx+0x180),25,type,from,target,1);
    amount = BattleSystem_ApplyTypeChart(system,ctx,move,type,from,target,amount,&flags);
    *(int *)(ctx+0x64) = oldAttacker;
    *(int *)(ctx+0x6C) = oldTarget;
    *(int *)(ctx+0x3044) = oldMove;
    if (switched) {
        mons[from] = displaced;
        state->extraType[from] = (u8)oldExtraType;
    }
    if (flags & 0x801FDA49) return 0;
    return amount > 0 ? amount : 1;
}

extern BOOL Cfru_AbilityScriptTarget(void *ctx, int action);
extern BOOL Cfru_LowerMoodyStat(void *context);
extern BOOL Cfru_KnockoutAbility(void *context, int fainted, int holder);
static BOOL ApplyMoveAction(void *system, u8 *ctx, int action) {
    int attacker = *(int *)(ctx + 0x64), target = *(int *)(ctx + 0x6C);
    int move = *(int *)(ctx + 0x3044);
    BattleMoveMon *mons = (BattleMoveMon *)(ctx + 0x2D40);
    BattleMoveMon *user = &mons[attacker], *foe;
    int i, amount;
    u32 field = *(u32 *)(ctx + 0x180);
    CfruMoveState *state = MoveState(ctx);
    CfruMegaState *gimmick = (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));

    if (target < 0 || target >= 4) target = attacker;
    foe = &mons[target];
    switch (action) {
    case 141: return Cfru_DevolveSelfDestruct(system,ctx);
    case 144: return Cfru_BlockNewRain(ctx);
    case 140: return Cfru_DevolutionAbility(system,ctx);
    case 220: return Cfru_RoseliApplies(ctx);
    case 120: Cfru_RipenBerry(system,ctx); return TRUE;
    case 115: case 116: case 117: case 118: case 119: return Cfru_AbilityScriptTarget(ctx,action);
    case 114:
        i = (int)*Cfru_ScriptVar(system,ctx,17);
        return Battler_Ability(ctx,i) == ABILITY_COMATOSE || Cfru_BlocksMajorStatus(ctx,i,*(u32 *)(ctx+0xB0) == 18);
    case 135:
        i=(int)*Cfru_ScriptVar(system,ctx,20);
        Cfru_HisuiRecoil(ctx,i,-(int)*Cfru_ScriptVar(system,ctx,32));
        return TRUE;
    case 134:
        i=(int)*Cfru_ScriptVar(system,ctx,20);
        amount=Cfru_BadThoughts(ctx,i);
        if (!amount) return FALSE;
        *Cfru_ScriptVar(system,ctx,32)=-amount;
        return TRUE;
    case 129: return Cfru_CanMirror(ctx);
    case 122: return Cfru_BeginMirror(ctx);
    case 123: Cfru_EndMirror(ctx); return TRUE;
    case 113: return Cfru_GulpParalysis(ctx);
    case 112: return Cfru_FormOnKnockout(ctx,(int)*Cfru_ScriptVar(system,ctx,18));
    case 110: return Cfru_PastelVeil(ctx,(int)*Cfru_ScriptVar(system,ctx,17));
    case 111: return Cfru_InheritPartnerAbility(ctx,(int)*Cfru_ScriptVar(system,ctx,18));
    case 101: return Cfru_SteelsurgeDamage(ctx,(int)*Cfru_ScriptVar(system,ctx,19));
    case 102: Cfru_GmaxRandomStatus(ctx,move); return TRUE;
    case 0: // target is an ally
        return (attacker ^ target) == 2;
    case 1: // target's held item can be destroyed
        return ItemCanBeRemoved(ctx, attacker, target, foe)
            && (move != MOVE_INCINERATE || (ItemIdIsBerry(foe->item) || (foe->item >= ITEM_NORMAL_GEM && foe->item <= ITEM_FAIRY_GEM)));
    case 2: // HP recovery amount and recipient for native recovery subscript
        if (move == MOVE_SHORE_UP || move == MOVE_STRENGTH_SAP) {
            *Cfru_ScriptVar(system, ctx, 20) = attacker;
            amount = user->maxHp / 2;
            if (move == MOVE_SHORE_UP && (field & 12)) amount = user->maxHp * 2 / 3;
            if (move == MOVE_STRENGTH_SAP) {
                int stage = foe->stages[1] - 6;
                amount = stage < 0 ? foe->attack * 2 / (2 - stage) : foe->attack * (2 + stage) / 2;
                if (Battler_HeldItem(ctx,attacker) == ITEM_BIG_ROOT) amount = amount * 13 / 10;
            }
        } else {
            *Cfru_ScriptVar(system, ctx, 20) = target;
            amount = foe->maxHp / 2;
            if (move == MOVE_HEAL_PULSE && Battler_Ability(ctx, attacker) == ABILITY_MEGA_LAUNCHER) amount = foe->maxHp * 3 / 4;
            if (move == MOVE_FLORAL_HEALING && (field & (1 << 20))) amount = foe->maxHp * 2 / 3;
        }
        *Cfru_ScriptVar(system, ctx, 32) = amount > 0 ? (u32)amount : 1;
        return TRUE;
    case 3: // Flame Burst splash
        target ^= 2;
        foe = &mons[target];
        if (target >= BattleSystem_GetMaxBattlers(system) || !foe->hp || Battler_Ability(ctx, target) == ABILITY_MAGIC_GUARD) return FALSE;
        *Cfru_ScriptVar(system, ctx, 20) = target;
        *Cfru_ScriptVar(system, ctx, 32) = -(foe->maxHp / 16 ? foe->maxHp / 16 : 1);
        return TRUE;
    case 4: // reverse stat stages
        amount = 0;
        for (i = 1; i < 8; ++i) {
            amount |= foe->stages[i] != 6;
            foe->stages[i] = (u8)(12 - foe->stages[i]);
        }
        return amount != 0;
    case 5: // Eerie Spell removes PP from the target's actual last move
        for (i = 0; i < 4; ++i) {
            if (foe->moves[i] && foe->moves[i] == ((u16 *)(ctx + 0x307C))[target]) {
                foe->pp[i] = (u8)(foe->pp[i] > 3 ? foe->pp[i] - 3 : 0);
                return TRUE;
            }
        }
        return FALSE;
    case 6:
        return state->lastIncrease[target] == 1 + *Cfru_ScriptVar(system, ctx, 25);
    case 7: // complete No Retreat, keeping a separate per-switch flag from trapping
        if (state->noRetreat[attacker]) return FALSE;
        state->noRetreat[attacker] = TRUE;
        user->volatileStatus |= 1 << 26;
        return TRUE;
    case 8: // Happy Hour stacks once with ordinary prize multipliers
        if (!state->happyHour && !(attacker & 1)) {
            state->happyHour = TRUE;
            *(int *)(ctx + 0x2168) *= 2;
        }
        return TRUE;
    case 9:
        for (i = 1; i <= 5; ++i) if (user->stages[i] < 12) return TRUE;
        return FALSE;
    case 14:
        state->focusUntil[attacker] = *Cfru_ScriptVar(system, ctx, 25) + 2;
        return TRUE;
    case 15:
        if (move == MOVE_MAGIC_ROOM) state->magicRoom = (u8)(state->magicRoom ? 0 : 5);
        else state->wonderRoom = (u8)(state->wonderRoom ? 0 : 5);
        return TRUE;
    case 16:
        user->weight = user->weight > 1000 ? user->weight - 1000 : 1;
        return TRUE;
    case 17:
    case 18:
        i = action == 17 ? attacker : (attacker ^ 2);
        if (i >= BattleSystem_GetMaxBattlers(system) || !mons[i].hp) return FALSE;
        if (move == MOVE_JUNGLE_HEALING) mons[i].status = 0;
        if (mons[i].hp == mons[i].maxHp) return FALSE;
        *Cfru_ScriptVar(system, ctx, 20) = i;
        amount = mons[i].maxHp / 4;
        *Cfru_ScriptVar(system, ctx, 32) = amount > 0 ? (u32)amount : 1;
        return TRUE;
    case 19:
        if (move == MOVE_ELECTRIFY) state->electrifiedTurn[target] = 1 + *Cfru_ScriptVar(system, ctx, 25);
        else state->normalToElectricTurn = 1 + *Cfru_ScriptVar(system, ctx, 25);
        return TRUE;
    case 20:
        return foe->item == 0 && ItemCanBeRemoved(ctx, attacker, attacker, user);
    case 21:
        if (state->tarred[target] && foe->stages[3] == 0) return FALSE;
        state->tarred[target] = TRUE;
        return TRUE;
    case 22:
        state->throatUntil[target] = *Cfru_ScriptVar(system, ctx, 25) + 2;
        return TRUE;
    case 23:
        state->fusionTurn = 1 + *Cfru_ScriptVar(system, ctx, 25);
        state->lastFusion = (u16)move;
        return TRUE;
    case 130: case 131: return Cfru_CanCopyAbility(ctx,action == 131);
    case 125: case 126: case 127: case 128: return Cfru_SwitchItemAction(system,ctx,action);
    case 97: case 98: return Cfru_StatResponse(ctx, action == 98);
    case 99:
        *(int *)(ctx + 0x6C) = attacker;
        *(int *)(ctx + 0x64) = target;
        return TRUE;
    case 95: return Cfru_TrainerSlide(system, ctx, (int)*Cfru_ScriptVar(system, ctx, 18), FALSE);
    case 96: return Cfru_TrainerSlide(system, ctx, (int)*Cfru_ScriptVar(system, ctx, 20), TRUE);
    case 94: return Cfru_LowerMoodyStat(ctx);
    case 90: case 91: case 92: case 93:
        i = (int)*Cfru_ScriptVar(system, ctx, 18);
        return Cfru_KnockoutAbility(ctx, i, action - 90);
    case 24:
        i = (int)*Cfru_ScriptVar(system, ctx, 18);
        state->lastFaintTurn[i & 1] = 1 + *Cfru_ScriptVar(system, ctx, 25);
        if (state->skyTarget[i] || state->skyCaptor[i]) Cfru_ClearMoveVolatiles(ctx,i);
        return TRUE;
    case 25: // Spectral Thief takes positive stages before damage
        if (*(u32 *)(ctx + 0x216C) & 0x801FDA49) return FALSE;
        for (i = 1; i < 8; ++i) {
            if (foe->stages[i] > 6) {
                amount = user->stages[i] + foe->stages[i] - 6;
                user->stages[i] = (u8)(amount > 12 ? 12 : amount);
                foe->stages[i] = 6;
            }
        }
        return TRUE;
    case 26:
        if (state->web[(attacker ^ 1) & 1]) return FALSE;
        state->web[(attacker ^ 1) & 1] = TRUE;
        return TRUE;
    case 27:
        if (state->veil[attacker & 1]) return FALSE;
        state->veil[attacker & 1] = (u8)(Battler_HeldItem(ctx, attacker) == ITEM_LIGHT_CLAY ? 8 : 5);
        return TRUE;
    case 28:
        if (move == MOVE_MAT_BLOCK && (int)*Cfru_ScriptVar(system, ctx, 25) != *(int *)(ctx + 0x2DD4 + attacker * 0xC0)) return FALSE;
        state->teamGuardMove[attacker & 1] = (u16)move;
        state->teamGuardTurn[attacker & 1] = 1 + *Cfru_ScriptVar(system, ctx, 25);
        return TRUE;
    case 29:
        return state->actedTurn[target] == 1 + *Cfru_ScriptVar(system, ctx, 25);
    case 30: {
        u8 *order = ctx + 0x21E8;
        int from = -1, to = -1;
        int battlers = BattleSystem_GetMaxBattlers(system);
        for (i = 0; i < battlers; ++i) {
            if (order[i] == attacker) to = i + 1;
            if (order[i] == target) from = i;
        }
        if (from < to || from < 0 || to < 0) return FALSE;
        if (move == MOVE_QUASH) {
            for (i = from; i + 1 < battlers; ++i) order[i] = order[i + 1];
            order[battlers - 1] = (u8)target;
        } else {
            for (i = from; i > to; --i) order[i] = order[i - 1];
            order[to] = (u8)target;
        }
        return TRUE;
    }
    case 31: { // native per-side flags and screen/layer timers
        u32 *flags = (u32 *)(ctx + 0x1BC);
        u32 *timers = (u32 *)(ctx + 0x1C4);
        u32 mask = 0x77CF, delta = (flags[0] ^ flags[1]) & mask;
        flags[0] ^= delta; flags[1] ^= delta;
        delta = (timers[0] ^ timers[2]) & 0xFFFFF;
        timers[0] ^= delta; timers[2] ^= delta;
        delta = (timers[1] ^ timers[3]) & 15;
        timers[1] ^= delta; timers[3] ^= delta;
        SwapSides(state->web);
        SwapSides(state->veil);
        for (i = 0; i < PLEDGE_KINDS; ++i) SwapSides(state->pledgeTurns[i]);
        SwapSides(gimmick->chipType);
        SwapSides(gimmick->chipTurns);
        gimmick->steelHazard = (u8)((gimmick->steelHazard & 1) * 2 + ((gimmick->steelHazard >> 1) & 1));
        return TRUE;
    }
    case 32:
        if (state->fairyLockUntil > *(u32 *)(ctx + 0x150)) return FALSE;
        state->fairyLockUntil = *(u32 *)(ctx + 0x150) + 2;
        return TRUE;
    case 33:
        state->grounded[target] = TRUE;
        return TRUE;
    case 34:
        if (state->octolock[target] || foe->types[0] == TYPE_GHOST || foe->types[1] == TYPE_GHOST || state->extraType[target] == TYPE_GHOST) return FALSE;
        state->octolock[target] = (u8)(attacker + 1);
        return TRUE;
    case 35:
        if (move == MOVE_ROUND) state->roundTurn = *(u32 *)(ctx + 0x150) + 1;
        else if (state->echoTurn != *(u32 *)(ctx + 0x150) + 1) {
            if (state->echoTurn == *(u32 *)(ctx + 0x150) && state->echoes < 5) ++state->echoes;
            else if (state->echoTurn != *(u32 *)(ctx + 0x150)) state->echoes = 1;
            state->echoTurn = *(u32 *)(ctx + 0x150) + 1;
        }
        return TRUE;
    case 36:
        i = (int)*Cfru_ScriptVar(system, ctx, 19);
        if (!state->web[i & 1] || !Cfru_IsGrounded(ctx, i) || Battler_HeldItem(ctx, i) == ITEM_HEAVY_DUTY_BOOTS) return FALSE;
        *Cfru_ScriptVar(system, ctx, 17) = i;
        *Cfru_ScriptVar(system, ctx, 34) = 24;
        *Cfru_ScriptVar(system, ctx, 5) = 2;
        return TRUE;
    case 37:
        state->shieldMove[attacker] = (u16)move;
        state->shieldTurn[attacker] = 1 + *Cfru_ScriptVar(system, ctx, 25);
        return TRUE;
    case 38:
        if (!(*(u32 *)(ctx + 0x216C) & 0x8000) || !(Cfru_GetMoveTable(ctx)[move].flags & 1) ||
            state->shieldTurn[target] != 1 + *Cfru_ScriptVar(system, ctx, 25)) return FALSE;
        *Cfru_ScriptVar(system, ctx, 17) = attacker;
        *Cfru_ScriptVar(system, ctx, 5) = 2;
        *Cfru_ScriptVar(system, ctx, 9) = 0;
        switch (state->shieldMove[target]) {
        case MOVE_KINGS_SHIELD: *Cfru_ScriptVar(system, ctx, 34) = 22; break;
        case MOVE_OBSTRUCT: *Cfru_ScriptVar(system, ctx, 34) = 47; break;
        case MOVE_BANEFUL_BUNKER: *Cfru_ScriptVar(system, ctx, 9) = 2; break;
        case MOVE_SPIKY_SHIELD:
            if (Battler_Ability(ctx, attacker) == ABILITY_MAGIC_GUARD) return FALSE;
            *Cfru_ScriptVar(system, ctx, 9) = 1;
            *Cfru_ScriptVar(system, ctx, 20) = attacker;
            *Cfru_ScriptVar(system, ctx, 32) = -(user->maxHp / 8 ? user->maxHp / 8 : 1);
            break;
        default: return FALSE;
        }
        return TRUE;
    case 44: { // Follow Me and Spotlight use Diamond's side redirection record.
        int center = move == MOVE_SPOTLIGHT ? target : attacker;
        u32 *slot = (u32 *)(ctx + 0x1C4 + (center & 1) * 8);
        *slot = (*slot & ~(7u << 20)) | (1u << 20) | (center << 21);
        state->redirectTurn[center] = move == MOVE_RAGE_POWDER ? 1 + *(u32 *)(ctx + 0x150) : 0;
        return TRUE;
    }
    case 45: { // Relic Song changes Meloetta's stats in battle, preserving nature, IVs and EVs.
        static const u8 stats[2][5] = {{77,77,90,128,128}, {128,90,128,77,77}};
        int form = !(user->form & 31), level = ((u8 *)user)[0x34];
        struct Pokemon *mon;
        u8 nature;
        if (user->species != SPECIES_MELOETTA || (user->volatileStatus & (1u << 21))) return FALSE;
        mon = BattleSystem_GetPartyPokemon(system, attacker, ctx[0x219C + attacker]);
        nature = GetMonNature(mon);
        for (i = 0; i < 5; ++i) {
            int raw = stats[form][i] * 2 + GetMonData(mon, MON_DATA_ATK_IV + i, NULL) + GetMonData(mon, MON_DATA_ATK_EV + i, NULL) / 4;
            (&user->attack)[i] = Cfru_ModifyStatByNature(nature, (u16)(raw * level / 100 + 5), (u8)(i + 1));
        }
        user->types[0] = TYPE_NORMAL;
        user->types[1] = (u8)(form ? TYPE_FIGHTING : TYPE_PSYCHIC);
        user->form = (u8)((user->form & 0xE0) | form);
        return TRUE;
    }
    case 46:
        state->partingStages = (u8)(foe->stages[1] + foe->stages[4]);
        return state->partingStages || Battler_Ability(ctx,target) == ABILITY_CONTRARY;
    case 47:
        return move != MOVE_SHELL_TRAP || *(u32 *)(ctx + 0x1EC + 0x40 * attacker) != 0;
    case 48: { // Combine with a partner's subsequent pledge; retime that partner to act next.
        int partner = attacker ^ 2, next = -1, here = -1, partnerMove;
        u8 *order = ctx + 0x21E8;
        u32 turn = *(u32 *)(ctx + 0x150) + 1;
        if (partner >= BattleSystem_GetMaxBattlers(system) || !mons[partner].hp) return TRUE;
        if (state->pledgeTurn[partner] == turn && state->waitingPledge[partner] != move) {
            int first = state->waitingPledge[partner];
            int kind = first != MOVE_WATER_PLEDGE && move != MOVE_WATER_PLEDGE ? PLEDGE_FIRE :
                (first != MOVE_FIRE_PLEDGE && move != MOVE_FIRE_PLEDGE ? PLEDGE_SWAMP : PLEDGE_RAINBOW);
            int side = kind == PLEDGE_RAINBOW ? attacker & 1 : target & 1;
            state->pledgeTurns[kind][side] = 4;
            *Cfru_ScriptVar(system, ctx, 30) = 150;
            *Cfru_ScriptVar(system, ctx, 57) = kind == PLEDGE_FIRE ? TYPE_FIRE : (kind == PLEDGE_SWAMP ? TYPE_GRASS : TYPE_WATER);
            return TRUE;
        }
        for (i = 0; i < 4; ++i) {
            if (order[i] == attacker) here = i;
            if (order[i] == partner) next = i;
        }
        if (here < 0 || next <= here) return TRUE;
        partnerMove = *(u16 *)(ctx + 0x30B4 + partner * 2);
        if (partnerMove < MOVE_GRASS_PLEDGE || partnerMove > MOVE_WATER_PLEDGE || partnerMove == move) return TRUE;
        for (i = next; i > here + 1; --i) order[i] = order[i - 1];
        order[here + 1] = (u8)partner;
        state->pledgeTurn[attacker] = turn;
        state->waitingPledge[attacker] = (u16)move;
        return FALSE;
    }
    case 49:
        return (gimmick->raidStars && attacker == 1) || (state->berryParty[attacker] & (1 << ctx[0x219C + attacker]));
    case 50:
        if (move == MOVE_POWDER) {
            state->powderTurn[target] = *(u32 *)(ctx + 0x150) + 1;
        } else if (move == MOVE_TELEKINESIS) {
            if ((field & 0x7000) || state->grounded[target] || state->telekinesisUntil[target] > *(u32 *)(ctx + 0x150) ||
                foe->species == SPECIES_DIGLETT || foe->species == SPECIES_DUGTRIO || foe->species == SPECIES_SANDYGAST ||
                foe->species == SPECIES_PALOSSAND || foe->species == SPECIES_GENGAR && (foe->form & 31) == 30 ||
                (*(u32 *)((u8 *)foe + 0x80) & (1 << 10)) || Battler_HeldItem(ctx, target) == ITEM_IRON_BALL) return FALSE;
            state->telekinesisUntil[target] = *(u32 *)(ctx + 0x150) + 3;
        } else {
            i = move == MOVE_TRICK_OR_TREAT ? TYPE_GHOST : TYPE_GRASS;
            if (foe->types[0] == i || foe->types[1] == i || state->extraType[target] == i) return FALSE;
            state->extraType[target] = (u8)i;
        }
        return TRUE;
    case 51: { // Instruct invokes the target's own move with its own PP.
        int previous = ((u16 *)(ctx + 0x307C))[target];
        int chosen = ((u16 *)(ctx + 0x30B4))[target], savedTarget = state->previousTarget[target] - 1;
        int locked = ((int *)(ctx + 0x304C))[target];
        if (!previous || previous > CFRU_LAST_MOVE || Cfru_BansInstruct(previous) || gimmick->maxTurns[target] ||
            *(u16 *)((u8 *)Cfru_GetMoveTable(ctx) + previous * 16) == 80 || (locked && locked != 65535) ||
            (foe->volatileStatus & 0x1000)) return FALSE;
        if (state->actedTurn[target] != *(u32 *)(ctx + 0x150) + 1 &&
            (chosen == MOVE_FOCUS_PUNCH || chosen == MOVE_BEAK_BLAST || chosen == MOVE_SHELL_TRAP)) return FALSE;
        for (i = 0; i < 4; ++i) if (foe->moves[i] == previous && foe->pp[i]) break;
        if (i == 4) return FALSE;
        --foe->pp[i];
        BattleMon_CopyToParty(system,ctx,target);
        state->instructedBy = (u8)(attacker + 1);
        *(int *)(ctx + 0x64) = target;
        *(int *)(ctx + 0x124) = previous;
        if (savedTarget < 0 || !mons[savedTarget].hp || (ctx[0x3108] & (1 << savedTarget)) ||
            (Cfru_GetMoveTable(ctx)[previous].range & (4 | 8))) {
            *Cfru_ScriptVar(system,ctx,9) = 0;
        } else {
            *(int *)(ctx + 0x6C) = savedTarget;
            *Cfru_ScriptVar(system,ctx,9) = 1;
        }
        return TRUE;
    }
    case 52:
        if (state->skyTarget[attacker]) {
            i = state->skyTarget[attacker] - 1;
            *(int *)(ctx + 0x6C) = i;
            state->skyCaptor[i] = state->skyTarget[attacker] = 0;
            *(u32 *)((u8 *)&mons[i] + 0x80) &= ~64u;
            return TRUE;
        }
        if ((field & 0x7000) || ((target ^ attacker) & 1) == 0 || Cfru_BattleWeight(ctx,target) >= 2000 || (foe->volatileStatus & (1u << 24)) ||
            state->skyCaptor[target] || state->skyTarget[target]) return FALSE;
        state->skyTarget[attacker] = (u8)(target + 1);
        state->skyCaptor[target] = (u8)(attacker + 1);
        *(u32 *)((u8 *)foe + 0x80) |= 64u;
        return TRUE;
    case 53: case 54: case 55: case 56: case 57: { // Diamond's original berry effects, used on each holder.
        int holder = action == 53 ? attacker : action - 54;
        int originalAttacker = attacker, originalTarget = *(int *)(ctx + 0x6C);
        u32 substitute;
        if (holder >= BattleSystem_GetMaxBattlers(system) || !mons[holder].hp || !ItemIdIsBerry(mons[holder].item)) return FALSE;
        *(int *)(ctx + 0x64) = *(int *)(ctx + 0x6C) = holder;
        substitute = mons[holder].volatileStatus & (1u << 24);
        mons[holder].volatileStatus &= ~substitute;
        i = Battler_IsTrapped(system,ctx,holder);
        mons[holder].volatileStatus |= substitute;
        *(int *)(ctx + 0x64) = originalAttacker; *(int *)(ctx + 0x6C) = originalTarget;
        if (!i) return FALSE;
        *Cfru_ScriptVar(system, ctx, 20) = holder;
        state->berryParty[holder] |= (u8)(1 << ctx[0x219C + holder]);
        return TRUE;
    }
    case 58:
        return user->species == SPECIES_MORPEKO;
    case 65: // Wild opponents flee with Teleport. Trainers and the player switch.
        return !(attacker & 1) || (BattleSystem_GetBattleType(system) & 1);
    case 66:
        return state->partingStages != foe->stages[1] + foe->stages[4];
    case 67: { // Other Round users act next, keeping their relative order.
        int count = BattleSystem_GetMaxBattlers(system), slot, next;
        u8 *order = ctx + 0x21E8;
        for (slot = 0; slot < count && order[slot] != attacker; ++slot) {}
        next = slot + 1;
        for (i = next; i < count; ++i) {
            int battler = order[i];
            if (((u16 *)(ctx + 0x30B4))[battler] == MOVE_ROUND) {
                int j;
                for (j = i; j > next; --j) order[j] = order[j - 1];
                order[next++] = (u8)battler;
            }
        }
        return TRUE;
    }
    case 64: { // Diamond already removes the target side's ordinary hazards and screens.
        u32 *flags = (u32 *)(ctx + 0x1BC + 4 * (attacker & 1));
        u32 *layers = (u32 *)(ctx + 0x1C8 + 8 * (attacker & 1));
        if (move == MOVE_RAPID_SPIN) {
            state->web[attacker & 1] = 0;
            gimmick->steelHazard &= (u8)~(1 << (attacker & 1));
        } else {
            *flags &= ~(0x4u | 0x80u | 0x400u);
            *layers &= ~15u;
            state->web[0] = state->web[1] = 0;
            gimmick->steelHazard = 0;
            state->veil[target & 1] = 0;
            Cfru_SetTerrain(ctx,TYPE_NONE,0);
        }
        return TRUE;
    }
    case 59:
        return state->skyCaptor[attacker] != 0;
    case 61: case 62: case 63: {
        int battler = (int)*Cfru_ScriptVar(system, ctx, 20);
        int side = battler & 1;
        if (!mons[battler].hp) return FALSE;
        if (action == 61) return Cfru_GrassyRecovery(ctx,battler);
        if (action == 62) {
            if (!state->pledgeTurns[PLEDGE_FIRE][side] || mons[battler].types[0] == TYPE_FIRE ||
                mons[battler].types[1] == TYPE_FIRE || state->extraType[battler] == TYPE_FIRE ||
                Battler_Ability(ctx,battler) == ABILITY_MAGIC_GUARD) return FALSE;
            amount = mons[battler].maxHp / 8;
            *Cfru_ScriptVar(system, ctx, 32) = -(amount ? amount : 1);
            return TRUE;
        }
        if (!state->octolock[battler]) return FALSE;
        *Cfru_ScriptVar(system, ctx, 17) = battler;
        *Cfru_ScriptVar(system, ctx, 5) = 2;
        return TRUE;
    }
    case 60:
        return state->skyTarget[attacker] != 0;
    case 40: case 41: case 42: case 43:
        i = action - 40;
        if (i >= BattleSystem_GetMaxBattlers(system) || !mons[i].hp) return FALSE;
        if (move == MOVE_ROTOTILLER || move == MOVE_FLOWER_SHIELD) {
            if (mons[i].types[0] != TYPE_GRASS && mons[i].types[1] != TYPE_GRASS && state->extraType[i] != TYPE_GRASS) return FALSE;
            if (move == MOVE_ROTOTILLER && !Cfru_IsGrounded(ctx, i)) return FALSE;
        } else if (((i ^ attacker) & 1) || (mons[i].ability != ABILITY_PLUS && mons[i].ability != ABILITY_MINUS)) return FALSE;
        *Cfru_ScriptVar(system, ctx, 17) = i;
        *Cfru_ScriptVar(system, ctx, 5) = 2;
        return TRUE;
    case 10:
        return ctx[0x217C] == 1 || foe->hp == 0;
    case 12:
    case 13:
        return Cfru_TerrainBlocksStatus(ctx, (int)*Cfru_ScriptVar(system, ctx, 17), action == 13);
    case 68: { // Prepare the normal native secondary-effect check for this attack.
        u32 effect;
        static const u8 direClaw[] = {1, 2, 5}; // sleep, poison, paralysis
        if (move == MOVE_DIRE_CLAW) effect = 0x80000000u | direClaw[LCRandom() % 3];
        else if (move == MOVE_MYSTICAL_POWER) effect = 0x4000003B;
        else if (move == MOVE_SPRINGTIDE_STORM) {
#ifdef SPECIES_ENAMORUS
            effect = user->species == SPECIES_ENAMORUS && (user->form & 31) == 1 ? 0x8000001A : 0x40000022;
#else
            effect = 0x40000022; // The companion DPE roster predates Therian Enamorus.
#endif
        } else effect = 0x8000003B;
        if (move == MOVE_DIRE_CLAW || move == MOVE_STONE_AXE || move == MOVE_CEASELESS_EDGE)
            ++*Cfru_ScriptVar(system,ctx,1);
        *Cfru_ScriptVar(system,ctx,3) = effect;
        return TRUE;
    }
    case 69:
        if (state->splinterTurns[target]) return FALSE;
        state->splinterTurns[target] = 4;
        state->splinterSource[target] = (u8)attacker;
        state->splinterSlot[target] = ctx[0x219C + attacker];
        state->splinterMove[target] = (u16)move;
        return TRUE;
    case 70:
        return user->defense + user->specialDefense > user->attack + user->specialAttack;
    case 71:
        if (user->volatileStatus & (1 << 20)) return FALSE;
        user->volatileStatus |= 1 << 20;
        return TRUE;
    case 72:
        amount = user->attack; user->attack = user->defense; user->defense = (u16)amount;
        amount = user->specialAttack; user->specialAttack = user->specialDefense; user->specialDefense = (u16)amount;
        return TRUE;
    case 73:
        *Cfru_ScriptVar(system,ctx,17) = attacker;
        *Cfru_ScriptVar(system,ctx,5) = 2;
        if (move == MOVE_TAKE_HEART) return user->status & 0xD8 || user->stages[4] < 12 || user->stages[5] < 12;
        if (move == MOVE_SHELTER) return user->stages[2] < 12 || user->stages[3] < 12;
        if (move == MOVE_VICTORY_DANCE) return user->stages[1] < 12 || user->stages[2] < 12 || user->stages[3] < 12;
        return user->hp < user->maxHp || user->status || user->stages[7] < 12;
    case 74: {
        int holder = (int)*Cfru_ScriptVar(system,ctx,20);
        if (!state->splinterTurns[holder] || !mons[holder].hp || !--state->splinterTurns[holder]) return FALSE;
        if (Battler_Ability(ctx,holder) == ABILITY_MAGIC_GUARD) return FALSE;
        amount = SplinterDamage(system,ctx,holder);
        if (!amount) return FALSE;
        *Cfru_ScriptVar(system,ctx,32) = -amount;
        return TRUE;
    }
    case 75:
        if (user->hp >= user->maxHp) return FALSE;
        *Cfru_ScriptVar(system,ctx,20) = attacker;
        *Cfru_ScriptVar(system,ctx,32) = user->maxHp / 2 ? user->maxHp / 2 : 1;
        return TRUE;
    case 76:
        return Cfru_SetTerrain(ctx,TYPE_NONE,0);
    case 77:
        return Battler_Ability(ctx,target) == ABILITY_LIQUID_OOZE;
    case 80: case 81: case 82: case 83: {
        unsigned index = (unsigned)(action - 80);
        if (index >= BattleSystem_GetMaxBattlers(system)) return FALSE;
        int battler = ctx[0x21E8+index];
        return Battler_HeldItem(ctx,battler) == ITEM_ROOM_SERVICE && Cfru_ReadyReactiveItem(ctx,battler);
    }
    case 84: state->gmaxBinder[target] = 0; return TRUE;
    case 79: // Synchronoise checks both natural types and a type added in battle.
        if (Battler_HeldItem(ctx,target) == ITEM_RING_TARGET) return TRUE;
        for (i = 0; i < 3; ++i) {
            int type = i == 2 ? state->extraType[attacker] : user->types[i];
            if ((i == 2 && !type) || type == TYPE_NONE || type == TYPE_MYSTERY) continue;
            if (foe->types[0] == type || foe->types[1] == type || (state->extraType[target] && state->extraType[target] == type)) return TRUE;
        }
        return FALSE;
    case 78:
        i = BattleSystem_GetMaxBattlers(system);
        return user->hp < user->maxHp || (move == MOVE_JUNGLE_HEALING && user->status) ||
            (i == 4 && mons[attacker^2].hp && (mons[attacker^2].hp < mons[attacker^2].maxHp ||
             (move == MOVE_JUNGLE_HEALING && mons[attacker^2].status)));
    case 11: {
        int type = move == MOVE_ELECTRIC_TERRAIN ? TYPE_ELECTRIC
            : move == MOVE_GRASSY_TERRAIN ? TYPE_GRASS : move == MOVE_MISTY_TERRAIN ? TYPE_FAIRY : TYPE_PSYCHIC;
        return Cfru_SetTerrain(ctx,type,Battler_HeldItem(ctx,attacker) == ITEM_TERRAIN_EXTENDER ? 8 : 5);
    }
    default:
        return FALSE;
    }
}

BOOL Cfru_MoveScriptCommand(void *system, u8 *ctx) {
    int *cursor = (int *)(ctx + 0xB4);
    const int *script = (int *)(ctx + 0x2700);
    int action = script[*cursor + 1], jump = script[*cursor + 2];
    *cursor += 3;
    if (!ApplyMoveAction(system, ctx, action)) *cursor += jump;
    return FALSE;
}
#endif
