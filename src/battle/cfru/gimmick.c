#ifdef CFRU
#include "battle/cfru/engine.h"

extern const u32 gCfruBattleContextSize;
extern const u8 gCfruTypeChart[][3];
extern void BattleMon_CopyToParty(void *system,void *ctx,int battler);
extern u32 *Cfru_ScriptVar(void *system,void *ctx,int field);
extern int Battler_Ability(void *ctx, int battler);
extern struct Party *BattleSystem_GetParty(void *, int);
extern int BattleSystem_GetBattleType(void *);
extern int BattleSystem_GetMaxBattlers(void *);
extern Bag *BattleSystem_GetBag(void *);
extern void Cfru_LoadScript(u8 *, int, int);
extern int Battler_HeldItem(void *ctx,int battler);
extern void Cfru_FinishNativeTurn(void *, u8 *);
extern void BattleSystem_SetResultMask(void *, u8);
extern int BattleSystem_GetResultMask(void *);
extern struct Pokemon *BattleSystem_GetPartyPokemon(void *,int,int);

typedef struct {
    u8 zPower, maxPower, zEffect;
} GimmickPower;
static const GimmickPower sPowers[] = {
#include "gimmick_power.inc"
};

typedef struct {
    u16 species;
    u8 beforeMoves[0xC-2];
    u16 moves[4];
    u32 ivs;
    u8 stages[8];
    u8 beforeForm[6];
    u8 form;
    u8 beforeHP[0x4C - 0x27];
    s32 hp;
    u32 maxHp;
    u8 beforeItem[0x78 - 0x54];
    u16 item;
} GimmickMon;

static const struct {
    u16 species;
    s16 form;
    u16 item, base, move;
} sSignatures[] = {
#include "gimmick_signatures.inc"
};

static int Signature(const GimmickMon *mon, int move) {
    int i, form = mon->form & 31;
    for (i = 0; i < NELEMS(sSignatures); i++)
        if (sSignatures[i].item == mon->item && sSignatures[i].base == move && sSignatures[i].species == mon->species &&
            (sSignatures[i].form == -1 || sSignatures[i].form == form || (sSignatures[i].form == -2 && form > 0 && form <= 7)))
            return sSignatures[i].move;
    return 0;
}

static CfruMegaState *State(u8 *ctx) {
    return (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
}

static GimmickMon *Mon(u8 *ctx, int battler) {
    return (GimmickMon *)(ctx + 0x2D40 + 0xC0*battler);
}

static MoveTable *Move(u8 *ctx, u32 move) {
    return (MoveTable *)((u8 *)Cfru_GetMoveTable(ctx) + sizeof(MoveTable) * move);
}

static BOOL ItemLockedFor(const GimmickMon *mon, int item) {
    if ((mon->species == SPECIES_ARCEUS && item >= ITEM_FLAME_PLATE && item <= ITEM_IRON_PLATE) ||
        (mon->species == SPECIES_GIRATINA && item == ITEM_GRISEOUS_ORB) ||
        (mon->species == SPECIES_ARCEUS && item == ITEM_PIXIE_PLATE) ||
        (mon->species == SPECIES_ZACIAN && item == ITEM_RUSTED_SWORD) ||
        (mon->species == SPECIES_ZAMAZENTA && item == ITEM_RUSTED_SHIELD)) return TRUE;
    if ((mon->species == SPECIES_SILVALLY && Cfru_MemoryType((unsigned)item) != TYPE_NORMAL) ||
        (mon->species == SPECIES_GENESECT && item >= ITEM_DOUSE_DRIVE && item <= ITEM_CHILL_DRIVE)) return TRUE;
    if (item >= ITEM_NORMALIUM_Z && item <= ITEM_LUNALIUM_Z && item != ITEM_DYNAMAX_BAND)
        return TRUE;
    if (item > ITEM_KEY_STONE && item <= ITEM_DIANCITE && Cfru_MegaFormForStone(mon->species,item,mon->moves))
        return TRUE;
    return ItemIdIsMail((u16)item);
}

int Cfru_ItemLocked(u8 *ctx, int battler) {
    GimmickMon *mon = Mon(ctx,battler);
    return ItemLockedFor(mon,mon->item);
}

BOOL Cfru_CanGiveHeldItem(void *ctx, int giver, int receiver) {
    GimmickMon *from = Mon(ctx,giver), *to = Mon(ctx,receiver);
    return from->item && !to->item && !ItemLockedFor(from,from->item) && !ItemLockedFor(to,from->item);
}

static void RecordTrainerItem(void *system, u8 *ctx, int battler) {
    CfruMegaState *state = State(ctx);
    struct Pokemon *mon = BattleSystem_GetPartyPokemon(system,battler,ctx[0x219C+battler]);
    for (int i = 0; i < NELEMS(state->tradedItems); i++) {
        if (state->tradedItems[i].mon == mon) return;
        if (state->tradedItems[i].mon) continue;
        state->tradedItems[i].mon = mon;
        state->tradedItems[i].original = Mon(ctx,battler)->item;
        return;
    }
}

BOOL Cfru_GiveHeldItem(void *system, void *context, int giver, int receiver) {
    u8 *ctx = context;
    if (!Cfru_CanGiveHeldItem(ctx,giver,receiver)) return FALSE;
    if (((giver ^ receiver) & 1) && (BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER)) {
        RecordTrainerItem(system,ctx,giver);
        RecordTrainerItem(system,ctx,receiver);
    }
    Mon(ctx,receiver)->item = Mon(ctx,giver)->item;
    Mon(ctx,giver)->item = 0;
    BattleMon_CopyToParty(system,ctx,giver);
    BattleMon_CopyToParty(system,ctx,receiver);
    return TRUE;
}

void Cfru_Symbiosis(void *system, u8 *ctx, int receiver) {
    int giver = receiver ^ 2;
    if (!(BattleSystem_GetBattleType(system) & BATTLE_TYPE_DOUBLES) || !Mon(ctx,receiver)->hp || !Mon(ctx,giver)->hp ||
        Battler_Ability(ctx,giver) != ABILITY_SYMBIOSIS || *(int *)(ctx+0xAC) != 1) return;
    switch (*(int *)(ctx+0xB0)) {
    case 21: case 121: case 217: case 264: case 266: case 278: case 290:
    case 292: case 307: case 327: case 337:
        if (Cfru_GiveHeldItem(system,ctx,giver,receiver)) Cfru_QueueAbilityPopup(ctx,giver,ABILITY_SYMBIOSIS);
        break;
    }
}

extern BOOL Battler_SubstituteWasHit(void *ctx, int battler);
extern int BattleSystem_Defender(void *system, void *ctx, int battler, int move, int retarget, int unused);
extern void BattleSystem_SetupLoop(void *system, void *ctx);
extern int BattleSystem_CompareBattlerSpeed(void *system, void *ctx, int left, int right, int ignoreMove);

static BOOL IsDance(int move) {
    switch (move) {
    case MOVE_SWORDS_DANCE: case MOVE_PETAL_DANCE: case MOVE_FEATHER_DANCE:
    case MOVE_TEETER_DANCE: case MOVE_DRAGON_DANCE: case MOVE_LUNAR_DANCE:
    case MOVE_QUIVER_DANCE: case MOVE_FIERY_DANCE: case MOVE_REVELATION_DANCE:
    case MOVE_CLANGOROUS_SOUL:
#ifdef MOVE_VICTORY_DANCE
    case MOVE_VICTORY_DANCE:
#endif
        return TRUE;
    }
    return FALSE;
}

BOOL Cfru_IsCopiedDance(u8 *ctx) {
    return State(ctx)->dance.move != 0;
}

BOOL Cfru_TryDancer(void *system, u8 *ctx) {
    CfruMegaState *state = State(ctx);
    int source = *(int *)(ctx+0x64), move = *(int *)(ctx+0x3044);
    if (!state->dance.move) {
        if (!IsDance(move) || (*(u32 *)(ctx+0x216C) & 0x801FDA49) ||
            (*(u32 *)(ctx+0x2140) & 8)) return FALSE;
        for (int i = 0; i < BattleSystem_GetMaxBattlers(system); i++) {
            if (i != source && Mon(ctx,i)->hp && Battler_Ability(ctx,i) == ABILITY_DANCER && !(ctx[0x3108] & (1<<i)))
                state->dance.pending |= (1<<i);
        }
        if (!state->dance.pending) return FALSE;
        state->dance.originalUser = (u8)source;
        state->dance.originalTarget = (u8)*(int *)(ctx+0x6C);
        state->dance.move = (u16)move;
        state->dance.battleStatus = *(u32 *)(ctx+0x213C);
        state->dance.battleStatus2 = *(u32 *)(ctx+0x2140);
        state->dance.result = *(u32 *)(ctx+0x216C);
    }
    int dancer = -1, target = state->dance.originalTarget;
    for (int i = 0; i < 4; i++) {
        if (!(state->dance.pending & (1<<i)) || !Mon(ctx,i)->hp || Battler_Ability(ctx,i) != ABILITY_DANCER) continue;
        if (dancer < 0) dancer = i;
        else {
            BattleSystem_CompareBattlerSpeed(system,ctx,dancer,i,1);
            u32 *speeds = (u32 *)(ctx+0x21F0);
            if (speeds[i] < speeds[dancer]) dancer = i;
        }
    }
    if (dancer < 0) {
        *(int *)(ctx+0x64) = state->dance.originalUser;
        *(int *)(ctx+0x6C) = target;
        *(int *)(ctx+0x3044) = state->dance.move;
        *(u32 *)(ctx+0x213C) = state->dance.battleStatus;
        *(u32 *)(ctx+0x2140) = state->dance.battleStatus2;
        *(u32 *)(ctx+0x216C) = state->dance.result;
        state->dance.pending = state->dance.move = 0;
        return FALSE;
    }
    state->dance.pending &= ~(1<<dancer);
    move = state->dance.move;
    if (dancer != (state->dance.originalUser ^ 2) || target >= 4 || !Mon(ctx,target)->hp || Move(ctx,move)->range)
        target = BattleSystem_Defender(system,ctx,dancer,move,1,0);
    *(int *)(ctx+0x64) = dancer;
    *(int *)(ctx+0x6C) = target;
    *(int *)(ctx+0x124) = move;
    *(u32 *)(ctx+0x213C) = 0;
    *(u32 *)(ctx+0x2140) = 0x40;
    *(u32 *)(ctx+0x2160) = 0;
    *(u32 *)(ctx+0x2184) = 0;
    BattleSystem_SetupLoop(system,ctx);
    Cfru_QueueAbilityPopup(ctx,dancer,ABILITY_DANCER);
    Cfru_LoadScript(ctx,1,353);
    *(int *)(ctx+8) = 21;
    *(int *)(ctx+0xC) = 23;
    return TRUE;
}

BOOL Cfru_Magician(void *system, u8 *ctx) {
    int attacker = *(int *)(ctx+0x64), target = *(int *)(ctx+0x6C);
    if ((u32)target >= 4 || !((target ^ attacker) & 1) || !Mon(ctx,attacker)->hp ||
        Battler_Ability(ctx,attacker) != ABILITY_MAGICIAN ||
        ((attacker & 1) && !(BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER))) return FALSE;
    const int *hit = (int *)(ctx+0x2D8+0x1C*target);
    int move = *(int *)(ctx+0x3044);
    if (!move || move == MOVE_FUTURE_SIGHT || move == MOVE_DOOM_DESIRE || move == MOVE_FLING || move == MOVE_NATURAL_GIFT ||
        (!hit[0] && !hit[2]) || Battler_SubstituteWasHit(ctx,target) || (*(u32 *)(ctx+0x216C) & 0x801FDA49) ||
        (Mon(ctx,target)->hp && Battler_Ability(ctx,target) == ABILITY_STICKY_HOLD) ||
        !Cfru_GiveHeldItem(system,ctx,target,attacker)) return FALSE;
    Cfru_QueueAbilityPopup(ctx,attacker,ABILITY_MAGICIAN);
    Cfru_LoadScript(ctx,1,354);
    *(int *)(ctx+0xC) = *(int *)(ctx+8);
    *(int *)(ctx+8) = 21;
    return TRUE;
}

static int ExtremeAbility(u8 *ctx, int battler) {
    int ability;
    if (Mon(ctx, battler)->hp <= 0 || (ctx[0x3108] & (1 << battler))) return 0;
    ability = Battler_Ability(ctx, battler);
    return ability >= 189 && ability <= 191 ? ability : 0;
}

void Cfru_SyncPrimalWeather(void *context, int entered) {
    u8 *ctx = context;
    CfruMegaState *state = State(ctx);
    int ability = 0, i;
    u32 *weather = (u32 *)(ctx + 0x180);
    if (entered >= 0 && ExtremeAbility(ctx, entered)) state->primalOwner = (u8)entered;
    if (state->primalWeather || entered >= 0) {
        ability = ExtremeAbility(ctx, state->primalOwner);
        for (i = 0; !ability && i < 4; i++) {
            ability = ExtremeAbility(ctx, i);
            if (ability) state->primalOwner = (u8)i;
        }
    }
    if (ability) {
        *weather = (*weather & ~0xFFu) | (ability == 189 ? 2 : ability == 190 ? 32 : 0);
        *(u32 *)(ctx + 0x184) = 0;
    } else if (state->primalWeather) {
        *weather &= ~0xFFu;
    }
    state->primalWeather = (u8)ability;
}

static int EffectiveExtremeWeather(u8 *ctx) {
    int i;
    int extreme = State(ctx)->primalWeather;
    if (!extreme && (Cfru_CircusFlags() & (1u<<8))) extreme=191;
    if (!extreme) return 0;
    for (i = 0; i < 4; i++) {
        int ability;
        if (!Mon(ctx, i)->hp || (ctx[0x3108] & (1 << i))) continue;
        ability = Battler_Ability(ctx, i);
        if (ability == 13 || ability == 76) return 0; // Cloud Nine, Air Lock.
    }
    return extreme;
}

int Cfru_PrimalImmunity(void *context, int type) {
    u8 *ctx = context;
    int extreme = EffectiveExtremeWeather(ctx);
    int target = *(int *)(ctx+0x6C);
    int move = *(int *)(ctx+0x3044);
    if (target >= 0 && target < 4 && move >= CFRU_FIRST_Z_MOVE && (move < 1235 || move > 1238) &&
        (State(ctx)->maxGuard & (1<<target)) && (*(u32 *)(ctx+0x1D4+0x40*target)&4))
        return 303;
    if ((extreme == 189 && type == TYPE_FIRE) || (extreme == 190 && type == TYPE_WATER))
        return 299;
    return 0;
}

static int Matchup(int attack, int defense) {
    int i;
    for (i = 0; gCfruTypeChart[i][0] != 255; i++)
        if (gCfruTypeChart[i][0] == attack && gCfruTypeChart[i][1] == defense)
            return gCfruTypeChart[i][2];
    return 10;
}

int Cfru_FormDamage(void *context, int attacker, int target, int damage, int type) {
    u8 *ctx = context;
    u8 *d = (u8 *)Mon(ctx, target);
    int held = Battler_HeldItem(ctx,attacker);
    if ((type == TYPE_FAIRY && held == ITEM_PIXIE_PLATE) ||
        ((type == TYPE_GHOST || type == TYPE_DRAGON) && (held == ITEM_GRISEOUS_ORB || held == ITEM_CFRU_GRISEOUS_ORB) && Mon(ctx,attacker)->species == SPECIES_GIRATINA))
        damage = damage*6/5;
    if (type == TYPE_DARK || type == TYPE_FAIRY) {
        int aura = type == TYPE_DARK ? ABILITY_DARK_AURA : ABILITY_FAIRY_AURA;
        BOOL active = FALSE, reverse = FALSE;
        for (int i = 0; i < 4; i++) {
            if (!Mon(ctx,i)->hp) continue;
            int ability = Battler_Ability(ctx,i);
            if (ability == aura) active = TRUE;
            if (ability == ABILITY_AURA_BREAK) reverse = TRUE;
        }
        if (active) damage = reverse ? damage*3/4 : damage*4/3;
    }
    int first = Matchup(type, d[0x24]);
    int second = d[0x24] == d[0x25] ? 10 : Matchup(type,d[0x25]);
    if (EffectiveExtremeWeather(ctx) == 191) {
        if (d[0x24] == TYPE_FLYING && first > 10) { first = 10; damage /= 2; }
        if (d[0x25] == TYPE_FLYING && second > 10) { second = 10; damage /= 2; }
    }
    if (*(u32 *)(ctx+0x3044) >= CFRU_FIRST_Z_MOVE &&
        (*(u32 *)(ctx+0x1D4+0x40*target)&4) &&
        *(u32 *)(ctx+0x3044) != 1235 && *(u32 *)(ctx+0x3044) != 1236 &&
        *(u32 *)(ctx+0x3044) != 1237 && *(u32 *)(ctx+0x3044) != 1238)
        damage /= 4;
    if (first*second > 100) {
        if (Battler_Ability(ctx, target) == 232) damage = damage*3/4;
        if (Battler_Ability(ctx, attacker) == 233) damage = damage*5/4;
    }
    return damage;
}

static void QueueGimmickScript(u8 *ctx, int battler, int subscript) {
    *(int *)(ctx + 0x118) = battler;
    Cfru_LoadScript(ctx, 1, subscript);
    *(int *)(ctx + 0xC) = *(int *)(ctx + 8);
    *(int *)(ctx + 8) = 21;
}

// The native turn transition may expire both sides' Dynamax at once. Each
// controller invocation drains one message so the script resume command stays valid.
BOOL Cfru_DrainMaxExpiry(u8 *ctx);
BOOL Cfru_DrainMaxExpiry(u8 *ctx) {
    int battler;
    CfruMegaState *state = State(ctx);
    for (battler=0; battler<4; battler++) {
        if (!(state->endMaxMask & (1<<battler))) continue;
        state->endMaxMask &= ~(1<<battler);
        QueueGimmickScript(ctx,battler,296);
        return TRUE;
    }
    return FALSE;
}

static int TypeIndex(int type) {
    if (type < TYPE_MYSTERY) return type;
    if (type >= TYPE_FIRE && type <= TYPE_DARK) return type - 1;
    if (type == TYPE_FAIRY) return 17;
    return -1;
}

static BOOL Spend(struct Party *used[4], struct Party *owner) {
    int i;
    for (i = 0; i < 4; i++) {
        if (used[i] == owner) return FALSE;
        if (!used[i]) {
            used[i] = owner;
            return TRUE;
        }
    }
    return FALSE;
}

void Cfru_GimmickInput(u8 *ctx, int battler, int menu, u32 buttons) {
    CfruMegaState *state = State(ctx);
    int mask = 1 << battler;
    if (menu == 0) {
        state->zRequest &= ~mask;
        state->maxRequest &= ~mask;
        state->gmaxRequest &= ~mask;
    } else if (menu == 3) {
        if ((buttons & 0x104) == 0x104) state->gmaxRequest |= mask;
        else if (buttons & (1 << 8)) state->zRequest |= mask;
        if (buttons & (1 << 2)) state->maxRequest |= mask;
    }
}

static void Dynamax(u8 *ctx, int battler, int turns, int factor, BOOL gigantamax) {
    CfruMegaState *state = State(ctx);
    GimmickMon *mon = Mon(ctx, battler);
    const GmaxForm *gmax = gigantamax ? Cfru_GmaxForm(mon->species, mon->form & 31, FALSE) : NULL;
    if (mon->species == SPECIES_SHEDINJA) factor = 1;
    state->originalForm[battler] = mon->form & 31;
    Cfru_SetMaxArtwork(battler, mon->species, mon->form & 31, *(u32 *)((u8 *)mon+0x68));
    mon->form = (u8)((mon->form & 0xE0) | (gmax ? gmax->battleForm : 26));
    state->maxTurns[battler] = turns;
    state->hpMultiplier[battler] = factor;
    mon->hp *= factor;
    mon->maxHp *= factor;
}

void Cfru_GimmickOnLoad(void *system, u8 *ctx, int battler) {
    CfruMegaState *state = State(ctx);
    GimmickMon *mon = Mon(ctx, battler);
    state->system=system;
    state->copiedAbility[battler] = 0;
    Cfru_TotemOnLoad(ctx,battler);
    Cfru_SetMaxArtwork(battler, 0, 0, 0);
    state->pendingItem[battler] = 0;
    if (state->replacementHeal & (1<<battler)) {
        u16 restored = (u16)mon->maxHp;
        mon->hp = restored;
        SetMonData(BattleSystem_GetPartyPokemon(system,battler,ctx[0x219C+battler]),MON_DATA_HP,&restored);
        state->replacementHeal &= ~(1<<battler);
    }
    state->hpMultiplier[battler] = 0;
    state->maxTurns[battler] = 0;
    if (battler == 1 && !(BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER)) {
        int stars = Cfru_TakePendingRaid(mon->species);
        if (stars) {
            Pokemon *boss = BattleSystem_GetPartyPokemon(system,battler,ctx[0x219C+battler]);
            boss->box.gigantamax = Cfru_RaidWantsGmax() && Cfru_GmaxForm(mon->species,mon->form & 31,FALSE) != NULL;
            Cfru_SnapshotRaid(boss, (u8)stars);
            state->raidStars = stars;
            Dynamax(ctx, battler, 255, stars <= 2 ? 2 : stars <= 4 ? 3 : 4, boss->box.gigantamax);
        }
    }
}

static BOOL CanMax(const GimmickMon *mon) {
    int item=mon->item;
    if ((item>ITEM_KEY_STONE && item<=ITEM_DIANCITE) ||
        (item>=ITEM_NORMALIUM_Z && item<=ITEM_LUNALIUM_Z && item!=ITEM_DYNAMAX_BAND)) return FALSE;
    return (mon->form & 31) < 29 && mon->species != SPECIES_ZACIAN &&
        mon->species != SPECIES_ZAMAZENTA && mon->species != SPECIES_ETERNATUS;
}

BOOL Cfru_PrepareGimmick(void *system, u8 *ctx) {
    CfruMegaState *state = State(ctx);
    int battler, mask, move, slot;
    struct Party *owner;
    GimmickMon *mon;
    Cfru_SyncPrimalWeather(ctx, -1);
    Cfru_RefreshCircus(ctx);
    if (Cfru_DrainMaxExpiry(ctx)) return TRUE;
    if (BattleSystem_GetBattleType(system) & (BATTLE_TYPE_LINK | BATTLE_TYPE_SAFARI | BATTLE_TYPE_PAL_PARK | BATTLE_TYPE_TUTORIAL))
        return FALSE;
    if (Cfru_TotemAnnounce(ctx)) {
        QueueGimmickScript(ctx,1,336);
        return TRUE;
    }
    for (battler = 0; battler < BattleSystem_GetMaxBattlers(system); battler++) {
        BOOL npc = (battler & 1) && Cfru_FacilityMode() && ctx[0x219C + battler] == 0;
        mask = 1 << battler;
        if (npc && !state->maxTurns[battler]) {
            if (Cfru_FacilityGimmick() == 1 && !state->activeZ) state->zRequest |= mask;
            if (Cfru_FacilityGimmick() == 2) { state->maxRequest |= mask; state->gmaxRequest |= mask; }
        }
        if (!((state->zRequest | state->maxRequest) & mask) || *(int *)(ctx + 0x21A8 + 16*battler) != 13)
            continue;
        mon = Mon(ctx, battler);
        owner = BattleSystem_GetParty(system, battler);
        if ((!npc && owner != BattleSystem_GetParty(system, 0)) || mon->hp <= 0 || state->maxTurns[battler])
            continue;
        if (state->zRequest & mask) {
            state->zRequest &= ~mask;
            slot = *(u16 *)(ctx + 0x30BC + 2*battler);
            if (slot < 4) {
                move = mon->moves[slot];
                if (move && move < NELEMS(sPowers) && ((mon->item >= ITEM_NORMALIUM_Z && mon->item <= ITEM_FAIRIUM_Z &&
                    TypeIndex(Move(ctx, move)->type) == mon->item - ITEM_NORMALIUM_Z && (mon->form & 31) < 29) || Signature(mon, move)) &&
                    (npc || Bag_HasItem(BattleSystem_GetBag(system), ITEM_Z_RING, 1, HEAP_ID_5)) && Spend(state->zUsed, owner)) {
                    state->activeZ |= mask;
                    state->maxRequest &= ~mask;
                    QueueGimmickScript(ctx, battler, 297);
                    return TRUE;
                }
            }
        }
        if (state->maxRequest & mask) {
            state->maxRequest &= ~mask;
            if (CanMax(mon) && Cfru_MineDynamax()!=0 && (Cfru_MineDynamax()==1 || npc || (Cfru_CircusFlags() & (1u<<18)) || Bag_HasItem(BattleSystem_GetBag(system), ITEM_DYNAMAX_BAND, 1, HEAP_ID_5)) && Spend(state->maxUsed, owner)) {
                BOOL gmax = (state->gmaxRequest & mask) && BattleSystem_GetPartyPokemon(system,battler,ctx[0x219C+battler])->box.gigantamax;
                Dynamax(ctx,battler,3,2,gmax);
                QueueGimmickScript(ctx, battler, 295);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static void AddStage(u8 *stage, int amount) {
    *stage = (u8)(*stage + amount > 12 ? 12 : *stage + amount);
}

static void ZStatus(u8 *ctx, int battler, int effect) {
    GimmickMon *mon = Mon(ctx,battler);
    u8 *raw = (u8 *)mon;
    int i;
    if (effect == 1) {
        for (i = 1; i <= 7; i++) if (mon->stages[i] < 6) mon->stages[i] = 6;
    } else if (effect == 2) {
        for (i = 1; i <= 5; i++) AddStage(&mon->stages[i], 1);
    } else if (effect == 3) {
        *(u32 *)(raw+0x70) |= 1u<<20;
    } else if (effect == 4) {
        u32 *side = (u32 *)(ctx+0x1C4+8*(battler&1));
        *side = (*side & ~(7u<<20)) | (1u<<20) | ((u32)battler<<21);
    } else if (effect == 5 && raw[0x24]!=TYPE_GHOST && raw[0x25]!=TYPE_GHOST) {
        AddStage(&mon->stages[1],1);
    } else if (effect == 5 || effect == 6) {
        mon->hp = mon->maxHp;
    } else if (effect == 7) {
        State(ctx)->replacementHeal |= 1<<battler;
    } else if (effect >= 8 && effect <= 28) {
        AddStage(&mon->stages[1 + (effect-8)%7], 1 + (effect-8)/7);
    }
}

u32 Cfru_ConvertMove(u8 *ctx, int battler, u32 move) {
    CfruMegaState *state = State(ctx);
    MoveTable *base;
    int type, power, replacement;
    BOOL z = !!(state->activeZ & (1 << battler));
    Cfru_SyncPrimalWeather(ctx, -1);
    if ((!z && !state->maxTurns[battler]) || move >= NELEMS(sPowers) || move == MOVE_STRUGGLE)
        return move;
    base = Move(ctx, move);
    type = TypeIndex(base->type);
    if (type < 0) return move;
    if (z) {
        int special = Signature(Mon(ctx, battler), move);
        state->activeZ &= ~(1 << battler);
        if (special) {
            if (special == 1242) {
                int i;
                for (i = 1; i <= 5; i++) AddStage(&Mon(ctx, battler)->stages[i], 2);
            }
            return special;
        }
    }
    if (base->class == CLASS_STATUS) {
        if (!z) { state->maxGuard |= 1<<battler; return CFRU_MAX_GUARD; }
        ZStatus(ctx, battler, sPowers[move].zEffect);
        return move;
    }
    replacement = (z ? CFRU_FIRST_Z_MOVE : CFRU_FIRST_MAX_MOVE) + 2*type + base->class;
    if (!z) {
        const GmaxForm *form = Cfru_GmaxForm(Mon(ctx,battler)->species, Mon(ctx,battler)->form & 31, TRUE);
        if (form && form->type == base->type)
            replacement = form->move + base->class;
    }
    power = z ? sPowers[move].zPower : sPowers[move].maxPower;
    if (replacement >= 1201 && replacement <= 1206) power = 160;
    Move(ctx, replacement)->power = (u8)(power ? power : 100);
    return replacement;
}

void Cfru_GimmickPartyHP(u8 *ctx, int battler, u8 *packet) {
    CfruMegaState *state = State(ctx);
    u16 *hp = (u16 *)(packet + 2);
    int factor = state->hpMultiplier[battler];
    if (factor) *hp = (u16)((*hp + factor - 1)/factor);
    if (state->formHpBonus[battler]) {
        u16 full = *hp;
        int bonus = state->formHpBonus[battler];
        if (*hp) *hp = (u16)(*hp > bonus ? *hp - bonus : 1);
        struct Pokemon *mon = BattleSystem_GetPartyPokemon(state->system,battler,ctx[0x219C+battler]);
        for (int i = 0; i < NELEMS(state->persistentForm); i++) {
            if (state->persistentForm[i].mon != mon) continue;
            state->persistentForm[i].savedHp = *hp;
            state->persistentForm[i].trueHp = full;
            break;
        }
    }
}

BOOL Cfru_RaidCatchBlocked(void *context) {
    return State(context)->raidStars != 0;
}

void Cfru_FinishRaid(void *system, u8 *ctx);
void Cfru_FinishRaid(void *system, u8 *ctx) {
    CfruMegaState *state = State(ctx);
    for (int i = 0; i < NELEMS(state->tradedItems); i++) {
        if (!state->tradedItems[i].mon) break;
        SetMonData(state->tradedItems[i].mon,MON_DATA_HELD_ITEM,&state->tradedItems[i].original);
    }
    if (state->raidStars) Cfru_RaidOutcome(BattleSystem_GetResultMask(system));
}

void Cfru_RaidDamage(u8 *ctx) {
    CfruMegaState *state = State(ctx);
    GimmickMon *boss = Mon(ctx, 1);
    int *damage = (int *)(ctx + 0x2144);
    int attacker = *(int *)(ctx + 0x64);
    int level = ((u8 *)boss)[0x34], waves, threshold, pips;
    if (!state->raidStars || *(int *)(ctx+0x6C) != 1 || attacker == 1 || *damage >= 0 || boss->hp <= 0)
        return;
    if (state->shieldHits) {
        int reduced = -*damage / 5;
        *damage = -(reduced ? reduced : 1);
        pips = state->maxTurns[attacker] ? 2 : 1;
        state->shieldHits = state->shieldHits > pips ? state->shieldHits - pips : 0;
        if (!state->shieldHits) {
            int i;
            *damage -= boss->maxHp / 8;
            for (i = 2; i <= 5; i += 3) boss->stages[i] = (u8)(boss->stages[i] > 1 ? boss->stages[i] - 2 : 0);
            state->raidNotice = 2;
        }
        return;
    }
    waves = level < 20 ? 0 : level <= 40 ? 1 : level <= 70 ? 2 : 3;
    if (state->shieldWaves >= waves) return;
    threshold = boss->maxHp*(waves-state->shieldWaves)/(waves+1);
    if (boss->hp + *damage <= threshold && boss->hp > threshold) {
        *damage = threshold - boss->hp;
        state->shieldWaves++;
        state->shieldHits = (u8)(state->raidStars + 1);
        state->raidNotice = 1;
    }
}

BOOL Cfru_SteelsurgeDamage(u8 *ctx,int battler) {
    GimmickMon *mon=Mon(ctx,battler);
    u8 *raw=(u8 *)mon;
    int factor;
    if (!(State(ctx)->steelHazard & (1<<(battler&1))) || mon->hp<=0 || Battler_Ability(ctx,battler)==98)
        return FALSE;
    factor=Matchup(TYPE_STEEL,raw[0x24])*(raw[0x24]==raw[0x25] ? 10 : Matchup(TYPE_STEEL,raw[0x25]));
    if (!factor) return FALSE;
    int hp=(int)(mon->maxHp*factor/800);
    *(int *)(ctx+0x215C)=-(hp ? hp : 1);
    return TRUE;
}

void Cfru_GmaxRandomStatus(u8 *ctx,int move) {
    static const u8 outcomes[]={2,5,1}; // poison, paralysis and sleep subscript pointers
    int count=(move==1179 || move==1180) ? 3 : 2;
    *Cfru_ScriptVar(NULL,ctx,3)=0x80000000u|outcomes[LCRandom()%count];
}

static void GmaxEffect(u8 *ctx, int move, int user, int target) {
    CfruMegaState *state = State(ctx);
    GimmickMon *def = Mon(ctx,target);
    int side = target & 1, ally = user & 1, i, amount, type;
    u32 *conditions = (u32 *)(ctx + 0x1BC);
    u32 *screenData = (u32 *)(ctx + 0x1C4 + 8*ally);
    u32 *vol = (u32 *)((u8 *)def+0x70);
    int first = move - (move-CFRU_FIRST_GMAX_MOVE)%2;
    switch (first) {
    case 1173: case 1175: case 1177: case 1213: // Vine Lash, Wildfire, Cannonade, Volcalith
        type = Move(ctx,move)->type;
        state->chipType[side] = (u8)type;
        state->chipTurns[side] = 4;
        break;
    case 1183: // Gold Rush uses Diamond's normal end-of-battle Pay Day payout.
        if (!ally && !Cfru_FacilityMode()) {
            u32 *coins=Cfru_ScriptVar(state->system,ctx,23);
            *coins+=100u*(++state->goldrushUses)*((u8 *)Mon(ctx,user))[0x34];
            if (*coins>99999) *coins=99999;
        }
        break;
    case 1185: // Chi Strike
        for (i=ally; i<4; i+=2) if (Mon(ctx,i)->hp) *(u32 *)((u8 *)Mon(ctx,i)+0x70) |= 1u<<20;
        break;
    case 1187: *vol |= 1u<<26; break; // Terror
    case 1189: def->stages[3] = (u8)(def->stages[3] > 1 ? def->stages[3]-2 : 0); break;
    case 1191: // Resonance
        conditions[ally] |= 3;
        *screenData = (*screenData & ~0x3FFu) | user | (5<<2) | (user<<5) | (5<<7);
        break;
    case 1193: // Cuddle
        if ((((u8 *)def)[0x7E]&15) < 2 && ((((u8 *)Mon(ctx,user))[0x7E] ^ ((u8 *)def)[0x7E])&1))
            *vol |= 1u<<(16+user);
        break;
    case 1195: // Replenish restores the same consumed Berry that Recycle tracks.
        for (i=ally;i<4;i+=2) {
            GimmickMon *mon=Mon(ctx,i);
            u16 *berry=(u16 *)(ctx+0x3124+2*i);
            if (mon->hp && !mon->item && ItemIdIsBerry(*berry) && (LCRandom()&1)) {
                mon->item=*berry;
                *berry=0;
                if (state->system) BattleMon_CopyToParty(state->system,ctx,i);
            }
        }
        break;
    case 1199: *vol |= 1u<<31; break; // Meltdown
    case 1207: // Wind Rage removes barriers and hazards.
        conditions[side] &= ~((1u<<0)|(1u<<1)|(1u<<3)|(1u<<6));
        conditions[0] &= ~((1u<<2)|(1u<<7)|(1u<<10));
        conditions[1] &= ~((1u<<2)|(1u<<7)|(1u<<10));
        *(u32 *)(ctx+0x1C8) &= ~15u;
        *(u32 *)(ctx+0x1D0) &= ~15u;
        state->steelHazard=0;
        break;
    case 1209: *(u32 *)(ctx+0x180) = (*(u32 *)(ctx+0x180) & ~(7u<<12)) | (5u<<12); break;
    case 1211: conditions[side] |= 1u<<7; break;
    case 1215: if (def->stages[7]) def->stages[7]--; break;
    case 1217: // Sweetness
        for (i=ally; i<4; i+=2) if (Mon(ctx,i)->hp) {
            *(u32 *)((u8 *)Mon(ctx,i)+0x6C)=0;
            if (state->system) BattleMon_CopyToParty(state->system,ctx,i);
        }
        break;
    case 1219: case 1223: // Sandblast and Centiferno
        Cfru_GmaxBind(ctx,user,target,move);
        break;
    case 1227: // Snooze
        if (!*(u32 *)((u8 *)def+0x6C) && (LCRandom()&1)) *(u32 *)((u8 *)def+0x74+12) |= 2u<<11;
        break;
    case 1229: // Finale
        for (i=ally; i<4; i+=2) {
            GimmickMon *mon=Mon(ctx,i);
            if (!mon->hp) continue;
            amount = mon->maxHp/6;
            mon->hp += amount ? amount : 1;
            if ((u32)mon->hp > mon->maxHp) mon->hp=mon->maxHp;
            if (state->system) BattleMon_CopyToParty(state->system,ctx,i);
        }
        break;
    case 1231: state->steelHazard |= (u8)(1<<side); break;
    case 1233: { // Depletion drains the last move's PP.
        u16 last = *(u16 *)(ctx + 0x30B4 + 2*target);
        for (i=0; i<4; i++) if (def->moves[i] == last && last) {
            u8 *pp=(u8 *)def+0x2C+i;
            *pp=(u8)(*pp>1 ? *pp-2 : 0);
            break;
        }
        break;
    }
    }
}

void Cfru_GimmickOnDamage(u8 *ctx);
void Cfru_GimmickOnDamage(u8 *ctx) {
    int move = *(int *)(ctx + 0x3044);
    int user = *(int *)(ctx + 0x64);
    int target = *(int *)(ctx + 0x6C);
    int type, side, stat, amount, i;
    if (State(ctx)->raidStars && target == 1 && State(ctx)->shieldHits) return;
    if (move >= CFRU_FIRST_GMAX_MOVE && move < CFRU_FIRST_SIGNATURE_Z)
        GmaxEffect(ctx,move,user,target);
    if (move == 1244) Cfru_SetTerrain(ctx, TYPE_PSYCHIC, 5);
    if (move == 1251) Cfru_SetTerrain(ctx, TYPE_NONE, 0);
    if (move == 1250) {
        for (i = 1; i <= 5; i++) AddStage(&Mon(ctx, user)->stages[i], 1);
    }
    if (move < CFRU_FIRST_MAX_MOVE || move >= CFRU_MAX_GUARD) return;
    type = Move(ctx, move)->type;
    side = target & 1;
    amount = -1;
    switch (type) {
    case TYPE_FIRE: case TYPE_WATER: case TYPE_ICE: case TYPE_ROCK:
        *(u32 *)(ctx + 0x180) = (*(u32 *)(ctx + 0x180) & ~0xFFu) |
            (type == TYPE_FIRE ? 16 : type == TYPE_WATER ? 1 : type == TYPE_ICE ? 64 : 4);
        *(u32 *)(ctx + 0x184) = 5;
        return;
    case TYPE_PSYCHIC: case TYPE_FAIRY: case TYPE_GRASS: case TYPE_ELECTRIC:
        Cfru_SetTerrain(ctx, type, 5);
        return;
    case TYPE_FIGHTING: case TYPE_STEEL: case TYPE_FLYING: case TYPE_POISON: case TYPE_GROUND:
        side = user & 1;
        amount = 1;
        stat = type == TYPE_FIGHTING ? 1 : type == TYPE_STEEL ? 2 : type == TYPE_FLYING ? 3 : type == TYPE_POISON ? 4 : 5;
        break;
    case TYPE_DRAGON: stat = 1; break;
    case TYPE_GHOST: stat = 2; break;
    case TYPE_NORMAL: stat = 3; break;
    case TYPE_BUG: stat = 4; break;
    case TYPE_DARK: stat = 5; break;
    default: return;
    }
    for (i = side; i < 4; i += 2) {
        GimmickMon *mon = Mon(ctx, i);
        if (mon->hp && (amount > 0 || mon->stages[stat] > 0)) AddStage(&mon->stages[stat], amount);
    }
}

void Cfru_GimmickTurnEnd(void *system, u8 *ctx);
void Cfru_GimmickTurnEnd(void *system, u8 *ctx) {
    CfruMegaState *state = State(ctx);
    int battler;
    u32 turn = *(u32 *)(ctx + 0x150);
    if (state->raidNotice) {
        int id = state->raidNotice == 1 ? 300 : 301;
        state->raidNotice = 0;
        QueueGimmickScript(ctx, 1, id);
        return;
    }
    if (state->raidEnded) {
        BattleSystem_SetResultMask(system, 6); // Diamond's opponent-fled outcome.
        return;
    }
    for (battler=0; battler<4; battler++) {
        int side = battler & 1;
        GimmickMon *mon = Mon(ctx,battler);
        u8 *raw = (u8 *)mon;
        if (!state->chipTurns[side] || state->chipStamp[battler] == turn+1 || mon->hp<=0 ||
            raw[0x24] == state->chipType[side] || raw[0x25] == state->chipType[side]) continue;
        state->chipStamp[battler] = turn+1;
        *(int *)(ctx+0x215C) = -(int)(mon->maxHp/6 ? mon->maxHp/6 : 1);
        QueueGimmickScript(ctx,battler,2);
        return;
    }
    if (state->raidStars && turn >= 9) {
        state->raidEnded = TRUE;
        QueueGimmickScript(ctx,1,302);
        return;
    }
    Cfru_FinishNativeTurn(system, ctx);
    if (*(u32 *)(ctx + 0x150) == turn) return;
    if (state->chipTurns[0]) state->chipTurns[0]--;
    if (state->chipTurns[1]) state->chipTurns[1]--;
    state->activeZ = 0;
    state->maxGuard = 0;
    for (battler = 0; battler < 4; battler++) {
        int factor = state->hpMultiplier[battler];
        GimmickMon *mon = Mon(ctx, battler);
        if (!factor || state->maxTurns[battler] == 255 || --state->maxTurns[battler]) continue;
        mon->hp = (mon->hp + factor - 1) / factor;
        mon->maxHp /= factor;
        Cfru_SetMaxArtwork(battler, 0, 0, 0);
        mon->form = (u8)((mon->form & 0xE0) | state->originalForm[battler]);
        state->hpMultiplier[battler] = 0;
        state->endMaxMask |= 1<<battler;
    }
    Cfru_DrainMaxExpiry(ctx);
}
#endif
