#ifdef CFRU
#include "battle/cfru/engine.h"

extern const u32 gCfruBattleContextSize;
extern BOOL Cfru_IsSoundMove(int move);
extern int Cfru_ActiveMoveType(void *ctx, int battler);
extern int Battler_HeldItem(void *ctx, int battler);
extern int Battler_Ability(void *ctx, int battler);

static CfruMegaState *ItemState(u8 *ctx) {
    return (CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
}

static BOOL MatchingGem(int item, int type, int move, const MoveTable *data) {
    static const u8 types[] = {TYPE_NORMAL, TYPE_FIGHTING, TYPE_FLYING, TYPE_POISON,
        TYPE_GROUND, TYPE_ROCK, TYPE_BUG, TYPE_GHOST, TYPE_STEEL, TYPE_FIRE, TYPE_WATER,
        TYPE_GRASS, TYPE_ELECTRIC, TYPE_PSYCHIC, TYPE_ICE, TYPE_DRAGON, TYPE_DARK, TYPE_FAIRY};
    unsigned index = (unsigned)(item - ITEM_NORMAL_GEM);
    return index < NELEMS(types) && types[index] == type && data->class != CLASS_STATUS
        && move != MOVE_FIRE_PLEDGE && move != MOVE_WATER_PLEDGE && move != MOVE_GRASS_PLEDGE;
}

int Cfru_GemPower(void *context, int move, int power, int type, int user) {
    u8 *ctx = context;
    int item = Battler_HeldItem(ctx,user);
    CfruMegaState *state = ItemState(ctx);
    BOOL consumed = state->gemMove[user] == move && state->consumedGem[user];
    if (consumed) item = state->consumedGem[user];
    if (!MatchingGem(item,type,move,&((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move])) return power;
    // Acrobatics sees an empty item slot when the Flying Gem fuels it.
    if (move == MOVE_ACROBATICS && !consumed) power *= 2;
    return power * 13 / 10;
}

BOOL Cfru_BeginGemHit(void *context) {
    u8 *ctx = context;
    int user = *(int *)(ctx+0x64), target = *(int *)(ctx+0x6c);
    if (user == target || *(s32 *)(ctx+0x2144) >= 0 || (*(u32 *)(ctx+0x216c) & 0x801fda49)) return FALSE;
    int item = Battler_HeldItem(ctx,user);
    if (item < ITEM_NORMAL_GEM || item > ITEM_FAIRY_GEM) return FALSE;
    int move = *(int *)(ctx+0x3044);
    if (!MatchingGem(item,Cfru_ActiveMoveType(ctx,user),move,&((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move])) return FALSE;
    CfruMegaState *state = ItemState(ctx);
    if (state->consumedGem[user]) return FALSE;
    state->consumedGem[user] = (u16)item;
    state->gemMove[user] = (u16)move;
    return TRUE;
}

// Script 337 uses Diamond's normal stat-change and RemoveItem commands. The
// latter also sets the Recycle slot and synchronizes the owner's party item.
static BOOL CanRaise(u8 *ctx, int battler, int stat) {
    u8 stage = ctx[0x2D40+0xC0*battler+0x18+stat];
    return Battler_Ability(ctx,battler)==ABILITY_CONTRARY ? stage>0 : stage<12;
}

static int Ready(u8 *ctx, int battler, int item, int stat, BOOL sharply) {
    if (*(s32 *)(ctx+0x2D8C+0xC0*battler)<=0 || !CanRaise(ctx,battler,stat)) {
        if (item!=ITEM_WEAKNESS_POLICY || !CanRaise(ctx,battler,4) ||
            *(s32 *)(ctx+0x2D8C+0xC0*battler)<=0) return 0;
    }
    *(int *)(ctx+0x88) = 5; // SIDE_EFFECT_TYPE_HELD_ITEM
    *(int *)(ctx+0x8C) = (sharply ? 39 : 15)+stat-1;
    *(int *)(ctx+0x94) = battler;
    *(int *)(ctx+0x118) = battler;
    *(int *)(ctx+0x128) = item;
    return 337;
}

extern int Cfru_BerryEffectItem(void *ctx, int battler, int item);

BOOL Cfru_RoseliApplies(void *context) {
    u8 *ctx = context;
    int user = *(int *)(ctx+0x64), target = *(int *)(ctx+0x6c);
    if (user == target || (unsigned)target >= 4 || *(int *)(ctx+0x118) != target ||
        !(*(u32 *)(ctx+0x216c) & 2) || *(int *)(ctx+0x215c) >= 0) return FALSE;
    return Battler_HeldItem(ctx,target) == ITEM_ROSELI_BERRY &&
           Cfru_BerryEffectItem(ctx,target,ITEM_ROSELI_BERRY) && Cfru_ActiveMoveType(ctx,user) == TYPE_FAIRY;
}

int Cfru_ReactiveHitItem(void *context, int item, int battler) {
    u8 *ctx = context;
    int type;
    if (item == ITEM_KEE_BERRY || item == ITEM_MARANGA_BERRY) {
        int move = *(int *)(ctx+0x3044);
        int category = ((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move].class;
        if (!Cfru_BerryEffectItem(ctx,battler,item) || category != (item == ITEM_KEE_BERRY ? CLASS_PHYSICAL : CLASS_SPECIAL))
            return 0;
        return Ready(ctx,battler,item,item == ITEM_KEE_BERRY ? 2 : 5,Battler_Ability(ctx,battler) == ABILITY_RIPEN);
    }
    if (item<ITEM_WEAKNESS_POLICY || item>ITEM_LUMINOUS_MOSS) return 0;
    if (item==ITEM_WEAKNESS_POLICY)
        return (*(u32 *)(ctx+0x216C)&2) ? Ready(ctx,battler,item,1,TRUE) : 0;
    type = Cfru_ActiveMoveType(ctx,*(int *)(ctx+0x64));
    switch (item) {
    case ITEM_ABSORB_BULB: return type==TYPE_WATER ? Ready(ctx,battler,item,4,FALSE) : 0;
    case ITEM_CELL_BATTERY: return type==TYPE_ELECTRIC ? Ready(ctx,battler,item,1,FALSE) : 0;
    case ITEM_SNOWBALL: return type==TYPE_ICE ? Ready(ctx,battler,item,1,FALSE) : 0;
    case ITEM_LUMINOUS_MOSS: return type==TYPE_WATER ? Ready(ctx,battler,item,5,FALSE) : 0;
    }
    return 0;
}

void Cfru_RecordIntimidateItem(void *context, int battler) {
    u8 *ctx = context;
    int source = *(int *)(ctx+0x64);
    if (*(int *)(ctx+0x88)==3 && *(int *)(ctx+0x8C)==22 &&
        ((source^battler)&1) && Battler_Ability(ctx,source)==ABILITY_INTIMIDATE &&
        Battler_HeldItem(ctx,battler)==ITEM_ADRENALINE_ORB)
        ItemState(ctx)->pendingItem[battler] = ITEM_ADRENALINE_ORB-600;
}

void Cfru_RecordMoveItem(void *context) {
    u8 *ctx = context;
    int user = *(int *)(ctx+0x64);
    ItemState(ctx)->consumedGem[user] = 0;
    u32 outcome = *(u32 *)(ctx+0x216C);
    int move = *(int *)(ctx+0x3044);
    int item = Battler_HeldItem(ctx,user);
    if (item==ITEM_THROAT_SPRAY && !(outcome&0x801FDA49) && Cfru_IsSoundMove(move))
        ItemState(ctx)->pendingItem[user] = ITEM_THROAT_SPRAY-600;
    if (item==ITEM_BLUNDER_POLICY && (outcome&1) && !(outcome&(0x1B800|0x40|8)) &&
        ((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move].effect!=MOVE_EFFECT_OHKO)
        ItemState(ctx)->pendingItem[user] = ITEM_BLUNDER_POLICY-600;
}

int Cfru_ReadyReactiveItem(void *context, int battler) {
    u8 *ctx = context;
    int item = Battler_HeldItem(ctx,battler);
    u8 *pending = &ItemState(ctx)->pendingItem[battler];
    if (item == ITEM_ROOM_SERVICE && (*(u32 *)(ctx+0x180) & (7u<<16))) {
        int speed = ctx[0x2D40+0xC0*battler+0x1B];
        if (*(s32 *)(ctx+0x2D8C+0xC0*battler) > 0 &&
            (Battler_Ability(ctx,battler) == ABILITY_CONTRARY ? speed < 12 : speed > 0)) {
            *(int *)(ctx+0x88) = 5;
            *(int *)(ctx+0x8C) = 24;
            *(int *)(ctx+0x94) = *(int *)(ctx+0x118) = battler;
            *(int *)(ctx+0x128) = item;
            return 337;
        }
    }
    if (item>=ITEM_ELECTRIC_SEED && item<=ITEM_PSYCHIC_SEED) {
        u32 terrain = 1u<<(19+item-ITEM_ELECTRIC_SEED);
        if (*(u32 *)(ctx+0x180)&terrain)
            return Ready(ctx,battler,item,item<=ITEM_GRASSY_SEED ? 2 : 5,FALSE);
    }
    if (*pending && *pending+600==item) {
        *pending=0;
        return Ready(ctx,battler,item,item==ITEM_THROAT_SPRAY ? 4 : 3,item==ITEM_BLUNDER_POLICY);
    }
    *pending=0;
    return 0;
}
#endif
