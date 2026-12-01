#ifdef CFRU
#include "battle/cfru/engine.h"

extern const u8 gCfruTypeChart[][3];
extern const u32 gCfruBattleContextSize;
extern int BattleSystem_GetMaxBattlers(void *system);
extern int BattleSystem_GetPartyCount(void *system, int battler);
extern void *BattleSystem_GetParty(void *system, int battler);
extern struct Pokemon *BattleSystem_GetPartyPokemon(void *system, int battler, int slot);
extern int Battler_Ability(void *ctx,int battler);
extern int Battler_HeldItem(void *ctx,int battler);
extern BOOL Cfru_CannotSwitch(void *ctx,int battler);
extern BOOL Cfru_IsSoundMove(int move);

typedef struct {
    BattleMoveMon mon;
    int extraType;
} SwitchMon;

typedef struct {
    int incoming, attackPercent, score;
    BOOL quickKnockout, evidence;
} SwitchForecast;

static BOOL HasType(const SwitchMon *mon, int type) {
    return mon->mon.types[0] == type || mon->mon.types[1] == type ||
           (mon->extraType && mon->extraType == type);
}

static int TypeFactor(const SwitchMon *defender, int move, int type, u32 field) {
    int result = 40;
    for (int i = 0; gCfruTypeChart[i][0] != 255; ++i) {
        const u8 *row = gCfruTypeChart[i];
        if (!Cfru_UsesTypeRow(move,type,row[0]) || !HasType(defender,row[1])) continue;
        if (row[1] == TYPE_FLYING && row[0] == TYPE_GROUND &&
            ((field & 0x7000) || defender->mon.item == ITEM_IRON_BALL)) continue;
        int factor = (int)Cfru_MoveMatchup(move,row);
        if (!factor && defender->mon.item == ITEM_RING_TARGET) factor = 10;
        result = result * factor / 10;
    }
    return result;
}

static int StageStat(int value, int stage) {
    return stage >= 6 ? value * (stage-4)/2 : value*2/(8-stage);
}

static int EffectiveSpeed(const SwitchMon *who, u32 field) {
    const BattleMoveMon *m = &who->mon;
    int speed = StageStat(m->speed,m->stages[3]);
    if ((m->status & 64) && m->ability != ABILITY_QUICK_FEET) speed /= 2;
    if (m->item == ITEM_CHOICE_SCARF) speed = speed*3/2;
    if (((m->ability == ABILITY_SWIFT_SWIM && (field&3)) ||
         (m->ability == ABILITY_CHLOROPHYLL && (field&48))) && m->item != ITEM_UTILITY_UMBRELLA) speed *= 2;
    return speed;
}

static BOOL Absorbed(const SwitchMon *def, int move, int type, int factor, u32 field) {
    switch (def->mon.ability) {
    case ABILITY_LEVITATE: return type == TYPE_GROUND && move != MOVE_THOUSAND_ARROWS && !(field & 0x7000) && def->mon.item != ITEM_IRON_BALL;
    case ABILITY_DRY_SKIN: case ABILITY_WATER_ABSORB: case ABILITY_STORM_DRAIN: return type == TYPE_WATER;
    case ABILITY_MOTOR_DRIVE: case ABILITY_LIGHTNING_ROD: case ABILITY_VOLT_ABSORB: return type == TYPE_ELECTRIC;
    case ABILITY_SAP_SIPPER: return type == TYPE_GRASS;
    case ABILITY_FLASH_FIRE: return type == TYPE_FIRE;
    case ABILITY_WONDER_GUARD: return factor <= 40;
    case ABILITY_SOUNDPROOF: return Cfru_IsSoundMove(move);
    default: return FALSE;
    }
}

static int EstimateHit(u8 *ctx, int move, const SwitchMon *user, const SwitchMon *target, int live) {
    if (!move || (unsigned)move > CFRU_LAST_GIMMICK_MOVE) return 0;
    const MoveTable *data = (const MoveTable *)((u8 *)Cfru_GetMoveTable(ctx))+move;
    if (data->class == CLASS_STATUS) return 0;
    const BattleMoveMon *a = &user->mon, *d = &target->mon;
    u32 field = *(u32 *)(ctx+0x180);
    int type = data->type, power = data->power, category = data->class;
    int level = ((const u8 *)a)[0x34];
    if (!power) return 0;
    if (move == MOVE_WEATHER_BALL) {
        u32 weather = a->item == ITEM_UTILITY_UMBRELLA ? field & ~0x33u : field;
        if (weather & 255) { power *= 2; type = weather & 3 ? TYPE_WATER : weather & 12 ? TYPE_ROCK : weather & 48 ? TYPE_FIRE : TYPE_ICE; }
    }
    if (move == MOVE_MULTI_ATTACK) type = Cfru_MemoryType(a->item);
    if (type == TYPE_NORMAL) {
        if (a->ability == ABILITY_PIXILATE) type = TYPE_FAIRY;
        if (a->ability == ABILITY_GALVANIZE) type = TYPE_ELECTRIC;
        if (a->ability == ABILITY_REFRIGERATE) type = TYPE_ICE;
        if (a->ability == ABILITY_AERILATE) type = TYPE_FLYING;
    }
    if (a->ability == ABILITY_NORMALIZE) type = TYPE_NORMAL;
    int factor = TypeFactor(target,move,type,field);
    if (!factor && (a->ability == ABILITY_SCRAPPY || (d->volatileStatus & (1u<<29))) &&
        (type == TYPE_NORMAL || type == TYPE_FIGHTING) && HasType(target,TYPE_GHOST)) {
        SwitchMon visible = *target;
        if (visible.mon.types[0] == TYPE_GHOST) visible.mon.types[0] = TYPE_NONE;
        if (visible.mon.types[1] == TYPE_GHOST) visible.mon.types[1] = TYPE_NONE;
        if (visible.extraType == TYPE_GHOST) visible.extraType = 0;
        factor = TypeFactor(&visible,move,type,field);
    }
    if (!factor || (type == TYPE_GROUND && d->item == ITEM_AIR_BALLOON && !(field&0x7000) && move != MOVE_THOUSAND_ARROWS)) return 0;
    if (a->ability != ABILITY_MOLD_BREAKER && a->ability != ABILITY_TURBOBLAZE && a->ability != ABILITY_TERAVOLT &&
        move != MOVE_SUNSTEEL_STRIKE && move != MOVE_MOONGEIST_BEAM && move != MOVE_PHOTON_GEYSER &&
        Absorbed(target,move,type,factor,field)) return 0;

    switch (move) {
    case MOVE_SEISMIC_TOSS: case MOVE_NIGHT_SHADE: return level;
    case MOVE_SONIC_BOOM: return 20;
    case MOVE_DRAGON_RAGE: return 40;
    case MOVE_SUPER_FANG: case MOVE_NATURES_MADNESS: return (d->hp+1)/2;
    case MOVE_FINAL_GAMBIT: return a->hp;
    case MOVE_ACROBATICS: if (!a->item) power *= 2; break;
    case MOVE_HEX: if (d->status) power *= 2; break;
    case MOVE_FACADE: if (a->status & 0xD8) power *= 2; break;
    case MOVE_BRINE: if (d->hp * 2 <= d->maxHp) power *= 2; break;
    case MOVE_ERUPTION: case MOVE_WATER_SPOUT: if (a->maxHp) power = 150*a->hp/a->maxHp; break;
    case MOVE_DOUBLE_HIT: case MOVE_DUAL_WINGBEAT: case MOVE_DOUBLE_KICK: case MOVE_DRAGON_DARTS: power *= 2; break;
    case MOVE_BULLET_SEED: case MOVE_ROCK_BLAST: case MOVE_ICICLE_SPEAR: power *= a->ability == ABILITY_SKILL_LINK ? 5 : 3; break;
    case MOVE_PHOTON_GEYSER: category = a->attack > a->specialAttack ? CLASS_PHYSICAL : CLASS_SPECIAL; break;
    }
    BOOL physical = category == CLASS_PHYSICAL;
    int offense = physical ? StageStat(a->attack,a->stages[1]) : StageStat(a->specialAttack,a->stages[4]);
    BOOL defenseStat = physical || move == MOVE_PSYSHOCK || move == MOVE_PSYSTRIKE || move == MOVE_SECRET_SWORD;
    int defense = defenseStat ? StageStat(d->defense,d->stages[2]) : StageStat(d->specialDefense,d->stages[5]);
    if (move == MOVE_BODY_PRESS) offense = StageStat(a->defense,a->stages[2]);
    if (move == MOVE_FOUL_PLAY) offense = StageStat(d->attack,d->stages[1]);
    if ((physical && a->item == ITEM_CHOICE_BAND) || (!physical && a->item == ITEM_CHOICE_SPECS)) offense = offense*3/2;
    if (physical && (a->ability == ABILITY_HUGE_POWER || a->ability == ABILITY_PURE_POWER)) offense *= 2;
    if (physical && (a->status & 16) && a->ability != ABILITY_GUTS && move != MOVE_FACADE) offense /= 2;
    int damage = ((2*level/5+2)*power*offense/(defense ? defense : 1))/50+2;
    if (HasType(user,type)) damage = a->ability == ABILITY_ADAPTABILITY ? damage*2 : damage*3/2;
    if (d->item != ITEM_UTILITY_UMBRELLA && (type == TYPE_WATER || type == TYPE_FIRE)) {
        if (field & 3) damage = type == TYPE_WATER ? damage*3/2 : damage/2;
        if (field & 48) damage = type == TYPE_FIRE ? damage*3/2 : damage/2;
    }
    if (move == MOVE_KNOCK_OFF && d->item) damage = damage*3/2;
    if (a->item == ITEM_LIFE_ORB) damage = damage*13/10;
    if (live > 2 && (data->range == 4 || data->range == 8)) damage = damage*3/4;
    damage = damage*factor/40;
    if (d->ability == ABILITY_MULTISCALE && d->hp == d->maxHp) damage /= 2;
    return damage ? damage : 1;
}

static int EntryLoss(u8 *ctx,int battler,const SwitchMon *switchIn) {
    const BattleMoveMon *m = &switchIn->mon;
    if (m->ability == ABILITY_MAGIC_GUARD || m->item == ITEM_HEAVY_DUTY_BOOTS) return 0;
    int side = battler & 1, damage = 0;
    u32 condition = *(u32 *)(ctx+0x1BC+4*side), field = *(u32 *)(ctx+0x180);
    const CfruMegaState *extended = (const CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
    if (condition & (1<<7)) {
        int rocks = m->maxHp*TypeFactor(switchIn,0,TYPE_ROCK,field)/320;
        damage += rocks ? rocks : 1;
    }
    if (extended->steelHazard & (1<<side)) {
        int steel = m->maxHp*TypeFactor(switchIn,0,TYPE_STEEL,field)/320;
        damage += steel ? steel : 1;
    }
    if ((condition & 4) && ((field & 0x7000) || m->item == ITEM_IRON_BALL ||
        (m->item != ITEM_AIR_BALLOON && !HasType(switchIn,TYPE_FLYING) && m->ability != ABILITY_LEVITATE))) {
        unsigned layers = *(u32 *)(ctx+0x1C8+8*side)&3;
        damage += m->maxHp/(layers >= 3 ? 4 : layers == 2 ? 6 : 8);
    }
    return damage;
}

static void ActiveMon(u8 *ctx,int index,BOOL own,SwitchMon *out) {
    out->mon = *(BattleMoveMon *)(ctx+0x2D40+0xC0*index);
    out->extraType = Cfru_ExtraType(ctx,index);
    if (own) {
        out->mon.item = (u16)Battler_HeldItem(ctx,index);
        out->mon.ability = (u8)Battler_Ability(ctx,index);
    } else {
        out->mon.ability = ctx[0x390+index];
        out->mon.item = *(u16 *)(ctx+0x394+2*index);
        for (int i = 0; i < 4; ++i) {
            out->mon.moves[i] = ((u16 *)(ctx+0x370))[4*index+i];
            out->mon.pp[i] = out->mon.moves[i] != 0;
        }
    }
}

static SwitchForecast Forecast(u8 *ctx,int battler,const SwitchMon *candidate,const SwitchMon fieldMons[4],int count,int hazards) {
    SwitchForecast result = {0};
    int hp = candidate->mon.hp-hazards;
    if (hp <= 0 || candidate->mon.maxHp <= 0) { result.score = -1000; return result; }
    int foeCount = 0;
    for (int foe = (battler&1)^1; foe < count; foe += 2) {
        const SwitchMon *other = &fieldMons[foe];
        if (other->mon.hp <= 0 || (ctx[0x3108] & (1<<foe))) continue;
        ++foeCount;
        int bestIncoming = 0, priority = 0;
        for (int i = 0; i < 4; ++i) {
            int move = other->mon.moves[i];
            if (!move || (unsigned)move > CFRU_LAST_GIMMICK_MOVE) continue;
            const MoveTable *data = (const MoveTable *)((u8 *)Cfru_GetMoveTable(ctx))+move;
            if (data->class == CLASS_STATUS || !data->power) continue;
            result.evidence = TRUE;
            int hit = EstimateHit(ctx,move,other,candidate,count);
            if (hit > bestIncoming || (hit == bestIncoming && data->priority > priority)) {
                bestIncoming = hit; priority = data->priority;
            }
        }
        result.incoming += bestIncoming;
        int bestAttack = 0;
        for (int i = 0; i < 4; ++i) {
            int move = candidate->mon.moves[i];
            if (!candidate->mon.pp[i] || !move || (unsigned)move > CFRU_LAST_GIMMICK_MOVE) continue;
            const MoveTable *data = (const MoveTable *)((u8 *)Cfru_GetMoveTable(ctx))+move;
            int hit = EstimateHit(ctx,move,candidate,other,count);
            int ally = battler^2;
            if (data->range == 8 && ally < count && fieldMons[ally].mon.hp > 0) {
                int collateral = EstimateHit(ctx,move,candidate,&fieldMons[ally],count);
                if (collateral >= fieldMons[ally].mon.hp) hit /= 3;
                else if (collateral > fieldMons[ally].mon.hp/4) hit = hit*3/4;
            }
            if (hit > bestAttack) bestAttack = hit;
            if (hit >= other->mon.hp) {
                u32 field = *(u32 *)(ctx+0x180);
                int us = EffectiveSpeed(candidate,field), them = EffectiveSpeed(other,field);
                if (data->priority > priority || (data->priority == priority && ((field & (7<<16)) ? us < them : us > them))) result.quickKnockout = TRUE;
            }
        }
        int percent = 100*bestAttack/other->mon.hp;
        result.attackPercent += percent > 150 ? 150 : percent;
    }
    if (!foeCount) { result.score = -1000; return result; }
    result.attackPercent /= foeCount;
    int danger = 100*result.incoming/hp;
    result.score = result.attackPercent + 45*hp/candidate->mon.maxHp - (danger > 180 ? 180 : danger);
    if (result.incoming >= hp) result.score -= 85;
    if (result.quickKnockout) result.score += 24;
    return result;
}

int Cfru_ChooseSwitch(void *system,u8 *ctx,int battler,BOOL voluntary) {
    int count = BattleSystem_GetMaxBattlers(system), slots = BattleSystem_GetPartyCount(system,battler);
    if ((unsigned)battler >= count || count > 4 || slots < 2 || slots > PARTY_SIZE) return PARTY_SIZE;
    if (voluntary && Cfru_CannotSwitch(ctx,battler)) return PARTY_SIZE;
    CfruMoveState *state = (CfruMoveState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState)-sizeof(CfruMoveState));
    unsigned turn = *(u32 *)(ctx+0x150)+1;
    if (voluntary && state->lastPlannedSwitch[battler] && turn <= state->lastPlannedSwitch[battler]+1) return PARTY_SIZE;
    SwitchMon active[4], candidate;
    for (int i = 0; i < count; ++i) ActiveMon(ctx,i,!((i^battler)&1),&active[i]);
    const BattleMoveMon *current = &active[battler].mon;
    SwitchForecast stay = Forecast(ctx,battler,&active[battler],active,count,0);
    int recovery = 0;
    if (voluntary) {
        const CfruMegaState *extended = (const CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
        if (extended->maxTurns[battler] || !stay.evidence || (count == 2 && stay.quickKnockout)) return PARTY_SIZE;
        if (stay.incoming < current->hp) {
            for (int stat = 1; stat <= 5; ++stat) if (current->stages[stat] >= 8) return PARTY_SIZE;
            if ((current->volatileStatus & (1u<<24)) && stay.incoming < *(const int *)((const u8 *)current+0xA0)) return PARTY_SIZE;
        }
        if (current->ability == ABILITY_NATURAL_CURE && (current->status & (7|32|128))) recovery = 40;
        if (current->ability == ABILITY_REGENERATOR && current->hp*2 <= current->maxHp) recovery = 35;
    }
    int partner = battler^2, best = PARTY_SIZE, bestScore = -1000;
    BOOL shared = partner < count && BattleSystem_GetParty(system,battler) == BattleSystem_GetParty(system,partner);
    for (int slot = 0; slot < slots; ++slot) {
        if (slot == ctx[0x219C+battler] || slot == ctx[0x21A4+battler] ||
            (shared && (slot == ctx[0x219C+partner] || slot == ctx[0x21A4+partner]))) continue;
        struct Pokemon *mon = BattleSystem_GetPartyPokemon(system,battler,slot);
        if (!GetMonData(mon,MON_DATA_HP,NULL) || GetMonData(mon,MON_DATA_IS_EGG,NULL)) continue;
        BOOL lock = AcquireMonLock(mon);
        Cfru_PartyBattleStats(&candidate.mon,mon);
        candidate.extraType = 0;
        for (int i = 0; i < 4; ++i) {
            candidate.mon.moves[i] = (u16)GetMonData(mon,MON_DATA_MOVE1+i,NULL);
            candidate.mon.pp[i] = (u8)GetMonData(mon,MON_DATA_MOVE1_PP+i,NULL);
        }
        ReleaseMonLock(mon,lock);
        if (Cfru_MagicRoomActive(ctx) || candidate.mon.ability == ABILITY_KLUTZ) candidate.mon.item = 0;
        int loss = EntryLoss(ctx,battler,&candidate);
        SwitchForecast swap = Forecast(ctx,battler,&candidate,active,count,loss);
        if (voluntary && (swap.incoming+loss >= candidate.mon.hp || swap.score+recovery < stay.score+35 ||
            (!recovery && stay.incoming*2 < current->hp && stay.attackPercent >= 35))) continue;
        if (swap.score > bestScore) { best = slot; bestScore = swap.score; }
    }
    if (best != PARTY_SIZE && voluntary) {
        state->lastPlannedSwitch[battler] = turn;
        ctx[0x21A4+battler] = (u8)best;
    }
    return best;
}
#endif
