#ifdef CFRU
#include "battle/cfru/engine.h"
// Same offsets used by Diamond's BattleMon_Get and native damage calculator.
typedef struct {
    u16 species, attack, defense, speed, specialAttack, specialDefense;
    u8 beforeStages[0x18 - 12];
    u8 stages[8];
    u32 weight;
    u8 types[2], form, ability;
    u8 beforeHp[0x4C - 0x28];
    s32 hp;
    u32 maxHp;
    u8 beforeStatus[0x6C - 0x54];
    u32 status;
    u8 beforeItem[0x78 - 0x70];
    u16 item;
    u8 beforeEffects[0x80 - 0x7A];
    u32 effects;
    u8 beforeCounters[0x8C - 0x84];
    u32 counters;
    u8 remaining[0xC0 - 0x90];
} CfruPowerMon;

typedef struct {
    u8 beforeField[0x180];
    u32 field;
    u8 beforeOrder[0x21E8 - 0x184];
    u8 executionOrder[4], turnOrder[4];
    u32 effectiveSpeed[4];
    u8 beforeMons[0x2D40 - 0x2200];
    CfruPowerMon mons[4];
} CfruPowerContext;

enum {
    TERRAIN_ELECTRIC = 1 << 19, TERRAIN_GRASSY = 1 << 20,
    TERRAIN_MISTY = 1 << 21, TERRAIN_PSYCHIC = 1 << 22,
    TERRAIN_KIND = 15 << 19, TERRAIN_TURN = 1 << 23, TERRAIN_TURNS = 15 << 23
};

static CfruMoveState *BattleMoveState(void *ctx) {
    return (CfruMoveState *)((u8 *)ctx + gCfruBattleContextSize - sizeof(CfruMegaState) - sizeof(CfruMoveState));
}

BOOL Cfru_SmackDownActive(void *context, int battler) {
    return BattleMoveState(context)->grounded[battler] != 0;
}
int Cfru_ExtraType(void *context, int battler) {
    return BattleMoveState(context)->extraType[battler];
}

u32 Cfru_TerrainMoveRule(void *context, unsigned rule, u32 original);
u32 Cfru_TerrainMoveRule(void *context, unsigned rule, u32 original) {
    static const struct { u8 type, effect; u16 move; } table[] = {
        {TYPE_ELECTRIC, 5, MOVE_THUNDERBOLT}, {TYPE_GRASS, 1, MOVE_ENERGY_BALL},
        {TYPE_FAIRY, 25, MOVE_MOONBLAST}, {TYPE_PSYCHIC, 24, MOVE_PSYCHIC}
    };
    CfruPowerContext *ctx = context;
    int i;
    for (i = 0; i < NELEMS(table); ++i) {
        if (!(ctx->field & (TERRAIN_ELECTRIC << i))) continue;
        if (!rule) return table[i].type; // Camouflage
        if (rule == 1) return table[i].move; // Nature Power
        return 0x80000000u | table[i].effect; // Secret Power
    }
    return original;
}

BOOL Cfru_CamouflageExtra(void *context, int battler, int type);
BOOL Cfru_CamouflageExtra(void *context, int battler, int type) {
    CfruMoveState *state = BattleMoveState(context);
    if (state->extraType[battler] && state->extraType[battler] == type) return FALSE;
    state->extraType[battler] = 0;
    return TRUE;
}
BOOL Cfru_UsesTypeRow(int move, int attackType, int rowType) {
    return attackType == rowType || (move == MOVE_FLYING_PRESS && rowType == TYPE_FLYING);
}
u32 Cfru_MoveMatchup(int move, const u8 *row) {
    if (move == MOVE_THOUSAND_ARROWS && row[0] == TYPE_GROUND && row[1] == TYPE_FLYING) return 10;
    if (move == MOVE_FREEZE_DRY && row[0] == TYPE_ICE && row[1] == TYPE_WATER)
        return Cfru_FacilityInverse() ? 5 : 20;
    return row[2];
}

BOOL Cfru_MagicRoomActive(void *context) {
    return BattleMoveState(context)->magicRoom != 0;
}

void Cfru_WonderRoomDefense(void *context, u32 *frame) {
    if (BattleMoveState(context)->wonderRoom) {
        u32 defense = frame[0x78 / 4];
        frame[0x78 / 4] = frame[0x10 / 4];
        frame[0x10 / 4] = defense;
    }
}

void Cfru_ClearScreens(void *context) {
    u8 *ctx = context;
    CfruMoveState *state = BattleMoveState(ctx);
    for (int side = 0; side < 2; ++side) {
        *(u32 *)(ctx+0x1BC+4*side) &= ~3u;
        *(u32 *)(ctx+0x1C4+8*side) &= ~0x3FFu;
        state->veil[side] = 0;
    }
}

static BOOL HasNeutralizingGas(const CfruPowerContext *ctx) {
    for (int i = 0; i < 4; ++i) {
        if (ctx->mons[i].hp > 0 && !(((const u8 *)ctx)[0x3108] & (1u<<i)) &&
            !(ctx->mons[i].effects & (1u<<21)) && ctx->mons[i].ability == ABILITY_NEUTRALIZING_GAS) return TRUE;
    }
    return FALSE;
}

void Cfru_Mimicry(void *context) {
    CfruPowerContext *ctx = context;
    CfruMegaState *state = (CfruMegaState *)((u8 *)ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
    BOOL gas = HasNeutralizingGas(ctx);
    int type = TYPE_NONE;
    switch (ctx->field & TERRAIN_KIND) {
    case TERRAIN_ELECTRIC: type = TYPE_ELECTRIC; break;
    case TERRAIN_GRASSY: type = TYPE_GRASS; break;
    case TERRAIN_MISTY: type = TYPE_FAIRY; break;
    case TERRAIN_PSYCHIC: type = TYPE_PSYCHIC; break;
    }
    for (int i = 0; i < 4; ++i) {
        CfruPowerMon *mon = &ctx->mons[i];
        int mask = 1 << i;
        if (mon->hp <= 0) continue;
        if (type == TYPE_NONE || gas || (mon->effects & (1u<<21)) || mon->ability != ABILITY_MIMICRY) {
            if (state->mimicryMask & mask) {
                mon->types[0] = state->mimicryTypes[i][0];
                mon->types[1] = state->mimicryTypes[i][1];
                state->mimicryMask &= ~mask;
            }
            continue;
        }
        if (!(state->mimicryMask & mask)) {
            state->mimicryMask |= mask;
            state->mimicryTypes[i][0] = mon->types[0];
            state->mimicryTypes[i][1] = mon->types[1];
        }
        mon->types[0] = mon->types[1] = (u8)type;
    }
}

BOOL Cfru_SetTerrain(void *context, int type, int turns) {
    CfruPowerContext *ctx = context;
    int terrain = 0;
    switch (type) {
    case TYPE_ELECTRIC: terrain = TERRAIN_ELECTRIC; break;
    case TYPE_GRASS: terrain = TERRAIN_GRASSY; break;
    case TYPE_FAIRY: terrain = TERRAIN_MISTY; break;
    case TYPE_PSYCHIC: terrain = TERRAIN_PSYCHIC; break;
    case TYPE_NONE: turns = 0; break;
    default: return FALSE;
    }
    if (turns < 0 || turns > 15 || (terrain && !turns) || (ctx->field & TERRAIN_KIND) == terrain) return FALSE;
    ctx->field = (ctx->field & ~(TERRAIN_KIND | TERRAIN_TURNS)) | terrain | (turns * TERRAIN_TURN);
    Cfru_Mimicry(ctx);
    return TRUE;
}

BOOL Cfru_TickTerrain(void *context) {
    CfruPowerContext *ctx = context;
    CfruMoveState *state = BattleMoveState(ctx);
    for (int i = 0; i < PLEDGE_KINDS; ++i) {
        for (int side = 0; side < 2; ++side) {
            if (state->pledgeTurns[i][side]) --state->pledgeTurns[i][side];
        }
    }
    if (state->veil[0]) --state->veil[0];
    if (state->veil[1]) --state->veil[1];
    if (state->magicRoom) --state->magicRoom;
    if (state->wonderRoom) --state->wonderRoom;
    if (!(ctx->field & TERRAIN_TURNS)) return FALSE;
    ctx->field -= TERRAIN_TURN;
    if (ctx->field & TERRAIN_TURNS) return FALSE;
    ctx->field &= ~TERRAIN_KIND;
    Cfru_Mimicry(ctx);
    return TRUE;
}

BOOL Cfru_CircusMagnetism(void *context, int battler) {
    CfruPowerContext *ctx = context;
    if (!(Cfru_CircusFlags() & (1u<<13))) return FALSE;
    const CfruPowerMon *mon = &ctx->mons[battler];
    int extra = BattleMoveState(ctx)->extraType[battler];
    return mon->types[0]==TYPE_ELECTRIC || mon->types[1]==TYPE_ELECTRIC || extra==TYPE_ELECTRIC ||
           mon->types[0]==TYPE_STEEL || mon->types[1]==TYPE_STEEL || extra==TYPE_STEEL;
}

static BOOL TerrainGrounded(const CfruPowerContext *ctx, int battler) {
    const CfruPowerMon *mon = &ctx->mons[battler];
    int ability = ((mon->effects & (1 << 21)) || HasNeutralizingGas(ctx)) ? 0 : mon->ability;
    if ((ctx->field & 0x7000) || (mon->effects & (1 << 10)) || BattleMoveState((void *)ctx)->grounded[battler]) return TRUE;
    if (BattleMoveState((void *)ctx)->telekinesisUntil[battler] > *(u32 *)((u8 *)ctx + 0x150)) return FALSE;
    if (!(mon->counters & (7 << 19)) && ability != ABILITY_KLUTZ && !BattleMoveState((void *)ctx)->magicRoom) {
        if (mon->item == ITEM_IRON_BALL) return TRUE;
        if (mon->item == ITEM_AIR_BALLOON) return FALSE;
    }
    return mon->types[0] != TYPE_FLYING && mon->types[1] != TYPE_FLYING
        && BattleMoveState((void *)ctx)->extraType[battler] != TYPE_FLYING
        && ability != ABILITY_LEVITATE && !(mon->counters & (7 << 13)) && !Cfru_CircusMagnetism((void *)ctx,battler);
}

BOOL Cfru_IsGrounded(void *context, int battler) {
    return TerrainGrounded(context, battler);
}

static int StageScaled(int stat, int stage) {
    return stage >= 6 ? stat * (stage - 4) / 2 : stat * 2 / (8 - stage);
}

int Cfru_AdaptiveCategory(void *context, int move, int attacker, int target, int category) {
    CfruPowerContext *ctx = context;
    CfruPowerMon *mon = &ctx->mons[attacker], *foe = &ctx->mons[target];
    int attack, special;
    if (move != MOVE_PHOTON_GEYSER && move != 1255 && move != MOVE_SHELL_SIDE_ARM) return category;
    attack = StageScaled(mon->attack, mon->stages[1]);
    special = StageScaled(mon->specialAttack, mon->stages[4]);
    if (move == MOVE_SHELL_SIDE_ARM) {
        attack *= StageScaled(foe->specialDefense, foe->stages[5]);
        special *= StageScaled(foe->defense, foe->stages[2]);
    }
    return attack > special ? CLASS_PHYSICAL : CLASS_SPECIAL;
}

// Turns are counted from zero. State markers include one so zero remains unused.
static u32 BattleTurn(void *context) {
    return *(u32 *)((u8 *)context + 0x150);
}

int Cfru_FieldMoveType(void *context, int move, int attacker, int type) {
    CfruPowerContext *ctx = context;
    CfruMoveState *state = BattleMoveState(ctx);
    if (attacker < 0 || attacker >= 4) return type;
    if (move == MOVE_TECHNO_BLAST) {
        static const u8 drives[] = {TYPE_WATER, TYPE_ELECTRIC, TYPE_FIRE, TYPE_ICE};
        unsigned slot = ctx->mons[attacker].item - ITEM_DOUSE_DRIVE;
        if (slot < NELEMS(drives)) type = drives[slot];
    }
    if (move == MOVE_JUDGMENT && ctx->mons[attacker].item == ITEM_PIXIE_PLATE && !(ctx->mons[attacker].effects & (1u<<26)) && !state->magicRoom) type = TYPE_FAIRY;
    if (move == MOVE_MULTI_ATTACK) type = Cfru_MemoryType(ctx->mons[attacker].item);
    if (move == MOVE_AURA_WHEEL && (ctx->mons[attacker].form & 31)) type = TYPE_DARK;
    if (move == MOVE_REVELATION_DANCE) type = ctx->mons[attacker].types[0];
    if (move == MOVE_TERRAIN_PULSE && TerrainGrounded(ctx, attacker)) {
        switch (ctx->field & TERRAIN_KIND) {
        case TERRAIN_ELECTRIC: type = TYPE_ELECTRIC; break;
        case TERRAIN_GRASSY: type = TYPE_GRASS; break;
        case TERRAIN_MISTY: type = TYPE_FAIRY; break;
        case TERRAIN_PSYCHIC: type = TYPE_PSYCHIC; break;
        }
    }
    if (state->electrifiedTurn[attacker] == BattleTurn(ctx) + 1 ||
        (type == TYPE_NORMAL && state->normalToElectricTurn == BattleTurn(ctx) + 1)) return TYPE_ELECTRIC;
    return type;
}

BOOL Cfru_IgnoreEvasion(int move) {
    return move == MOVE_CHIP_AWAY || move == MOVE_SACRED_SWORD || move == MOVE_DARKEST_LARIAT;
}

u32 Cfru_ActiveScreens(void *ctx, int defender, u32 nativeScreens) {
    return nativeScreens | (BattleMoveState(ctx)->veil[defender & 1] ? 3 : 0);
}

BOOL Cfru_IgnoreTargetAbility(void *context) {
    int move = *(int *)((u8 *)context + 0x3044);
    return move == MOVE_SUNSTEEL_STRIKE || move == MOVE_MOONGEIST_BEAM || move == MOVE_PHOTON_GEYSER
        || (move>=1253 && move<=1255) || (move>=1201 && move<=1206);
}

void Cfru_ApplyLaserFocus(void *context) {
    u8 *ctx = context;
    int attacker = *(int *)(ctx + 0x64);
    if (BattleMoveState(ctx)->focusUntil[attacker] > BattleTurn(ctx)) *(u32 *)(ctx + 0x214C) += 3;
}

BOOL Cfru_TerrainBlocksStatus(void *context, int battler, BOOL sleep) {
    CfruPowerContext *ctx = context;
    return ((ctx->field & (TERRAIN_MISTY | (sleep ? TERRAIN_ELECTRIC : 0))) && TerrainGrounded(ctx, battler)) ||
        (sleep && (ctx->field & TERRAIN_ELECTRIC) && Cfru_CircusMagnetism(ctx,battler));
}

BOOL Cfru_GrassyRecovery(void *context, int battler) {
    CfruPowerContext *ctx = context;
    CfruPowerMon *mon = &ctx->mons[battler];
    return (ctx->field & TERRAIN_GRASSY) && mon->hp > 0 && (u32)mon->hp < mon->maxHp
        && !(mon->counters & (7 << 16)) && TerrainGrounded(ctx, battler);
}

BOOL Cfru_PsychicTerrainBlocks(void *context, int attacker, int target, int priority) {
    CfruPowerContext *ctx = context;
    return (ctx->field & TERRAIN_PSYCHIC) && ((attacker ^ target) & 1)
        && priority > 0 && TerrainGrounded(ctx, target);
}

int Cfru_TerrainMovePower(void *context, int move, int power, int type, int attacker, int defender) {
    CfruPowerContext *ctx = context;
    if (type == TYPE_FIRE && BattleMoveState(ctx)->tarred[defender]) power *= 2;
    if (move == MOVE_TERRAIN_PULSE && (ctx->field & TERRAIN_KIND) && TerrainGrounded(ctx, attacker)) power *= 2;
    switch (ctx->field & TERRAIN_KIND) {
    case TERRAIN_ELECTRIC:
        if (move == MOVE_RISING_VOLTAGE && (TerrainGrounded(ctx, defender) || Cfru_CircusMagnetism(ctx,defender))) power *= 2;
        if (type == TYPE_ELECTRIC && (TerrainGrounded(ctx, attacker) || Cfru_CircusMagnetism(ctx,attacker))) power = power * 13 / 10;
        break;
    case TERRAIN_GRASSY:
        if ((move == MOVE_MAGNITUDE || move == MOVE_BULLDOZE || move == MOVE_EARTHQUAKE) && TerrainGrounded(ctx, defender)) power /= 2;
        if (type == TYPE_GRASS && TerrainGrounded(ctx, attacker)) power = power * 13 / 10;
        break;
    case TERRAIN_MISTY:
        if (move == MOVE_MISTY_EXPLOSION && TerrainGrounded(ctx, attacker)) power = power * 3 / 2;
        if (type == TYPE_DRAGON && TerrainGrounded(ctx, defender)) power /= 2;
        break;
    case TERRAIN_PSYCHIC:
        if (move == MOVE_EXPANDING_FORCE && TerrainGrounded(ctx, attacker)) power = power * 3 / 2;
        if (type == TYPE_PSYCHIC && TerrainGrounded(ctx, attacker)) power = power * 13 / 10;
        break;
    }
    return power;
}

int Cfru_VariableMovePower(const CfruPowerContext *ctx, int move, int attacker, int defender, int power);
void Cfru_AlternateDamageStats(const CfruPowerContext *ctx, int move, u32 *frame);

static int VariablePower(const CfruPowerContext *ctx, int move, int attacker, int defender, int power) {
    const CfruPowerMon *user = &ctx->mons[attacker];
    const CfruPowerMon *target = &ctx->mons[defender];
    int ratio, i;

    switch (move) {
    case MOVE_ACROBATICS:
        if (user->item == 0) return power * 2;
        break;
    case MOVE_HEX:
        if ((target->status & 0xFF) || target->ability == ABILITY_COMATOSE) return power * 2;
        break;
    case MOVE_INFERNAL_PARADE:
        if (target->status & 0x10) return power * 2;
        break;
    case MOVE_BITTER_MALICE:
        if (target->status & 0x20) return power * 2;
        break;
    case MOVE_BARB_BARRAGE:
    case MOVE_VENOSHOCK:
        if (target->status & 0x88) return power * 2;
        break;
    case MOVE_GRAV_APPLE:
        if (ctx->field & 0x7000) return power * 3 / 2;
        break;
    case MOVE_STORED_POWER:
    case MOVE_POWER_TRIP:
        power = 20;
        for (i = 1; i < 8; ++i) {
            if (user->stages[i] > 6) power += (user->stages[i] - 6) * 20;
        }
        break;
    case MOVE_HEAVY_SLAM:
    case MOVE_HEAT_CRASH:
        ratio = Cfru_BattleWeight((void *)ctx, defender);
        ratio = ratio ? Cfru_BattleWeight((void *)ctx, attacker) / ratio : 1;
        if (ratio < 1) ratio = 1;
        if (ratio > 5) ratio = 5;
        return 20 + 20 * ratio;
    case MOVE_ELECTRO_BALL:
        ratio = ctx->effectiveSpeed[defender] ? ctx->effectiveSpeed[attacker] / ctx->effectiveSpeed[defender] : 1;
        if (ratio >= 4) return 150;
        if (ratio == 3) return 120;
        if (ratio == 2) return 80;
        return ratio ? 60 : 40;
    case MOVE_STOMPING_TANTRUM:
        if (BattleTurn((void *)ctx) && BattleMoveState((void *)ctx)->failedTurn[attacker] == BattleTurn((void *)ctx)) power *= 2;
        break;
    case MOVE_LASH_OUT:
        if (BattleMoveState((void *)ctx)->lastDrop[attacker] == 1 + BattleTurn((void *)ctx)) power *= 2;
        break;
    case MOVE_ECHOED_VOICE: {
        CfruMoveState *state = BattleMoveState((void *)ctx);
        if (state->echoTurn && state->echoTurn >= BattleTurn((void *)ctx)) {
            int hits = state->echoes + (state->echoTurn == BattleTurn((void *)ctx));
            if (hits > 5) hits = 5;
            return 40 * hits;
        }
        break;
    }
    case MOVE_ROUND:
        if (BattleMoveState((void *)ctx)->roundTurn == 1 + BattleTurn((void *)ctx)) power *= 2;
        break;
    case MOVE_BOLT_BEAK:
    case MOVE_FISHIOUS_REND:
        for (i = 0; i < 4; ++i) {
            if (ctx->executionOrder[i] == attacker) return power * 2;
            if (ctx->executionOrder[i] == defender) break;
        }
        break;
    case MOVE_FUSION_BOLT:
    case MOVE_FUSION_FLARE: {
        CfruMoveState *state = BattleMoveState((void *)ctx);
        if (state->fusionTurn == BattleTurn((void *)ctx) + 1 && state->lastFusion != move) power *= 2;
        break;
    }
    case MOVE_RETALIATE:
        if (BattleTurn((void *)ctx) != 0 && BattleMoveState((void *)ctx)->lastFaintTurn[attacker & 1] == BattleTurn((void *)ctx)) power *= 2;
        break;
    case MOVE_DYNAMAX_CANNON:
    case MOVE_BEHEMOTH_BLADE:
    case MOVE_BEHEMOTH_BASH: {
        const CfruMegaState *state = (const CfruMegaState *)((const u8 *)ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
        if (state->maxTurns[defender]) power *= 2;
        break;
    }
    case MOVE_DRAGON_ENERGY:
        power = user->maxHp ? (int)(150 * user->hp / user->maxHp) : 1;
        if (power < 1) power = 1;
        break;
    }
    return power;
}

BOOL Cfru_HitsMinimized(int move) {
    switch (move) {
    case MOVE_BODY_SLAM: case MOVE_DRAGON_RUSH: case MOVE_FLYING_PRESS: case MOVE_HEAT_CRASH:
    case MOVE_STEAMROLLER: case MOVE_STOMP: case MOVE_HEAVY_SLAM: case MOVE_DOUBLE_IRON_BASH:
    case 1246: // Malicious Moonsault
        return TRUE;
    default:
        return FALSE;
    }
}

int Cfru_VariableMovePower(const CfruPowerContext *ctx, int move, int attacker, int defender, int power) {
    power = VariablePower(ctx,move,attacker,defender,power);
    return (ctx->mons[defender].effects & (1 << 8)) && Cfru_HitsMinimized(move) ? power * 2 : power;
}

// The native calculator has already applied stat modifiers and resolved critical hits
// to neutral or adjusted stat-stage indices before evaluating the damage formula here.
void Cfru_AlternateDamageStats(const CfruPowerContext *ctx, int move, u32 *frame) {
    const CfruPowerMon *mon;
    switch (move) {
    case MOVE_SACRED_SWORD:
    case MOVE_CHIP_AWAY:
    case MOVE_DARKEST_LARIAT:
        frame[0x6C / 4] = 6;
        break;
    case MOVE_PSYSHOCK:
    case MOVE_PSYSTRIKE:
    case MOVE_SECRET_SWORD:
        frame[0x10 / 4] = frame[0x78 / 4]; // special attack hitting physical Defense
        frame[0x64 / 4] = frame[0x6C / 4];
        break;
    case MOVE_FOUL_PLAY:
        mon = &ctx->mons[frame[0x20 / 4]];
        frame[0x7C / 4] = mon->attack;
        frame[0x70 / 4] = mon->stages[1];
        break;
    case MOVE_BODY_PRESS:
        mon = &ctx->mons[frame[0x24 / 4]];
        frame[0x7C / 4] = mon->defense;
        frame[0x70 / 4] = mon->stages[2];
        break;
    }
}

u16 Cfru_MoveAnimationMember(u16 move) {
    if ((move >= CFRU_FIRST_MOVE && move <= CFRU_LAST_MOVE) ||
        (move >= CFRU_FIRST_Z_MOVE && move <= CFRU_LAST_GIMMICK_MOVE) || (move > 0 && move <= MOVE_SHADOW_FORCE))
        return move;
    return MOVE_POUND;
}

enum {METRONOME = 1, INSTRUCT = 2, CALLS_MOVE = 4, ASSIST = 8, COPYCAT = 16,
      ME_FIRST = 32, SLEEP_TALK = 64, MIMIC = 128};
static const u8 sMoveCallRules[CFRU_LAST_MOVE + 1] = {
#include "move_call_rules.inc"
};

BOOL Cfru_BansInstruct(unsigned move) {
    return Cfru_BansCalledMove(move, INSTRUCT | CALLS_MOVE);
}

BOOL Cfru_BansMetronome(unsigned move) {
    return Cfru_BansCalledMove(move, METRONOME);
}

BOOL Cfru_BansCalledMove(unsigned move, unsigned rules) {
    return !move || move > CFRU_LAST_MOVE || (move > NUM_MOVES && move < CFRU_FIRST_MOVE) || (sMoveCallRules[move] & rules);
}

u16 Cfru_RandomMove(void) {
    u16 ordinal = (u16)(1 + LCRandom() % (NUM_MOVES + (CFRU_LAST_MOVE - CFRU_FIRST_MOVE + 1)));
    return ordinal <= NUM_MOVES ? ordinal : (u16)(CFRU_FIRST_MOVE + ordinal - NUM_MOVES - 1);
}
#endif
