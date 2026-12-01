#ifdef CFRU
#include "battle/cfru/engine.h"

// The original Diamond controller and its party and battle-script accessors.
extern int BattleSystem_GetBattleType(void *system);
extern int BattleSystem_GetMaxBattlers(void *system);
extern struct Party *BattleSystem_GetParty(void *system, int battler);
extern struct Pokemon *BattleSystem_GetPartyPokemon(void *system, int battler, int slot);
extern Bag *BattleSystem_GetBag(void *system);
extern void Cfru_LoadScript(u8 *ctx, int bank, int script);
extern int BattleSystem_TriggerEffectOnSwitch(void *system, u8 *ctx);
extern const u32 gCfruBattleContextSize;
extern u16 Cfru_ModifyStatByNature(u8 nature, u16 value, u8 stat);

typedef struct {
    u16 species;
    u16 stats[5];
    u16 moves[4];
    u8 beforeTypes[0x24 - 0x14];
    u8 types[2];
    u8 formAndShiny;
    u8 ability;
    u32 entryAbilityFlags;
    u8 beforeLevel[0x34 - 0x2C];
    u8 level;
    u8 beforeHP[0x4C - 0x35];
    s32 hp;
    u8 beforeStatus2[0x70 - 0x50];
    u32 status2;
    u32 effectFlags;
    u16 heldItem;
} MegaBattleMon;

static CfruMegaState *State(u8 *ctx) {
    return (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
}

static MegaBattleMon *BattleMon(u8 *ctx, int battler) {
    return (MegaBattleMon *)(ctx + 0x2D40 + 0xC0 * battler);
}

static BOOL Enabled(void *system) {
    return !(BattleSystem_GetBattleType(system) & (BATTLE_TYPE_LINK | BATTLE_TYPE_SAFARI | BATTLE_TYPE_PAL_PARK | BATTLE_TYPE_TUTORIAL));
}

static void ApplyForm(u8 *ctx,MegaBattleMon *battle, struct Pokemon *mon, const CfruMegaForm *form) {
    u8 nature = GetMonNature(mon);
    int rule=Cfru_MineRule(),hp=0,total=0;
    if (rule>=MINE_SCALEMONS && rule<=MINE_AVERAGE) {
        hp=GetMonBaseStat_HandleFormConversion(battle->species,form->form,BASE_HP);
        total=hp;
        for (int stat=0;stat<5;stat++) total+=form->baseStats[stat];
    }
    int i;
    for (i = 0; i < 5; i++) {
        u32 iv = GetMonData(mon, MON_DATA_ATK_IV + i, NULL);
        u32 ev = GetMonData(mon, MON_DATA_ATK_EV + i, NULL);
        int base=Cfru_MineBaseStat(rule,battle->species,i+1,form->baseStats[i],hp,total);
        u32 value = (2 * base + iv + ev / 4) * battle->level / 100 + 5;
        battle->stats[i] = Cfru_ModifyStatByNature(nature, (u16)value, (u8)(i + 1));
    }
    battle->types[0] = form->types[0];
    battle->types[1] = form->types[1];
    Cfru_ApplyMineTypes(ctx,(u8 *)battle);
    battle->formAndShiny = (u8)((battle->formAndShiny & 0xE0) | form->form);
    battle->ability = form->ability;
}

static const CfruMegaForm sDarmanitan[] = {
#define MEGA_FORM(species, item, form, a, d, s, sa, sd, t1, t2, ability) \
    { species, item, form, { a, d, s, sa, sd }, {t1,t2}, ability },
#include "zen.inc"
#undef MEGA_FORM
};

BOOL Cfru_UpdateZenMode(void *context, int battler) {
    u8 *ctx = context;
    MegaBattleMon *battle = BattleMon(ctx, battler);
    int form = battle->formAndShiny & 31;
    if (battle->species != SPECIES_DARMANITAN || form > 3 || !battle->hp) return FALSE;
    int maxHp = *(u32 *)((u8 *)battle+0x50);
    int next = (form & 1) + (battle->hp <= maxHp/2 ? 2 : 0);
    if (form == next || !State(ctx)->system) return FALSE;
    Pokemon *mon = BattleSystem_GetPartyPokemon(State(ctx)->system, battler, ctx[0x219C+battler]);
    ApplyForm(ctx,battle,mon,&sDarmanitan[next]);
    *(int *)(ctx+0x118) = battler;
    return TRUE;
}

extern int Battler_Ability(void *context, int battler);
extern BOOL Battler_IgnorableAbility(void *context, int attacker, int battler, int ability);
#include "heap.h"

static BOOL SetBattleForm(u8 *ctx, int battler, int next) {
    MegaBattleMon *battle = BattleMon(ctx,battler);
    int previous = battle->formAndShiny & 31;
    if (next == previous || !State(ctx)->system || previous >= 26) return FALSE;
    Pokemon *mon = BattleSystem_GetPartyPokemon(State(ctx)->system,battler,ctx[0x219C+battler]);
    SpeciesData *record = SpeciesData_FromMonForm(battle->species, next, HEAP_ID_BATTLE);
    SpeciesData data = *record;
    Heap_Free(record);
    CfruMegaForm form = {0};
    form.form = (u8)next;
    form.baseStats[0] = data.baseStats.attack;
    form.baseStats[1] = data.baseStats.defense;
    form.baseStats[2] = data.baseStats.speed;
    form.baseStats[3] = data.baseStats.spAttack;
    form.baseStats[4] = data.baseStats.spDefense;
    form.types[0] = data.types[0];
    form.types[1] = data.types[1];
    form.ability = battle->ability;
    ApplyForm(ctx,battle,mon,&form);
    if (battle->species == SPECIES_ZYGARDE) {
        int base=Cfru_MineBaseStat(Cfru_MineRule(),battle->species,0,data.baseStats.hp,data.baseStats.hp,
            data.baseStats.hp+data.baseStats.attack+data.baseStats.defense+data.baseStats.speed+data.baseStats.spAttack+data.baseStats.spDefense);
        int hp = (2*base + GetMonData(mon,MON_DATA_HP_IV,NULL) +
            GetMonData(mon,MON_DATA_HP_EV,NULL)/4)*battle->level/100 + battle->level + 10;
        int *maxHp = (int *)((u8 *)battle+0x50);
        State(ctx)->formHpBonus[battler] = (u16)(hp - *maxHp);
        if (battle->hp) battle->hp += hp - *maxHp;
        *maxHp = hp;
    }
    if (battle->species == SPECIES_ZYGARDE || battle->species == SPECIES_GRENINJA) {
        CfruMegaState *state = State(ctx);
        for (int i = 0; i < NELEMS(state->persistentForm); i++) {
            if (state->persistentForm[i].mon && state->persistentForm[i].mon != mon) continue;
            state->persistentForm[i].mon = mon;
            state->persistentForm[i].form = (u8)next;
            break;
        }
    }
    *(int *)(ctx+0x118) = battler;
    return TRUE;
}

static int PartyForm(u8 *ctx, int battler) {
    if (!State(ctx)->system) return 0;
    Pokemon *mon = BattleSystem_GetPartyPokemon(State(ctx)->system,battler,ctx[0x219C+battler]);
    return (int)GetMonData(mon,MON_DATA_FORM,NULL);
}

static int HitPointForm(u8 *ctx, int battler, int ability, BOOL endTurn) {
    MegaBattleMon *mon = BattleMon(ctx,battler);
    int form = mon->formAndShiny & 31;
    int max = *(int *)((u8 *)mon+0x50), next = form;
    switch (ability) {
    case ABILITY_SCHOOLING:
        if (mon->species == SPECIES_WISHIWASHI)
            next = mon->level >= 20 && mon->hp > max/4;
        break;
    case ABILITY_SHIELDS_DOWN:
        if (mon->species == SPECIES_MINIOR) {
            int core = PartyForm(ctx,battler);
            if (core < 1 || core > 7) core = 1 + (*(u32 *)((u8 *)mon+0x68) % 7);
            next = mon->hp <= max/2 ? core : 0;
        }
        break;
    case ABILITY_POWER_CONSTRUCT:
        if (endTurn && mon->species == SPECIES_ZYGARDE && (form == 0 || form == 3) && mon->hp <= max/2)
            next = 4;
        break;
    }
    return SetBattleForm(ctx,battler,next) ? 346 : 0;
}

int Cfru_FormOnEntry(void *context, int battler, int ability) {
    u8 *ctx=context;
    if (ability == ABILITY_ICE_FACE && BattleMon(ctx,battler)->species == SPECIES_EISCUE) {
        CfruMegaState *state=State(ctx);
        struct Pokemon *mon=BattleSystem_GetPartyPokemon(state->system,battler,ctx[0x219C+battler]);
        for (int i=0; i<NELEMS(state->iceBroken); i++) {
            if (!state->iceBroken[i]) continue;
            if (state->iceBroken[i] != mon) continue;
            if (*(u32 *)(ctx+0x180)&0xC0) state->iceBroken[i]=NULL;
            else if (SetBattleForm(ctx,battler,1)) return 346;
        }
    }
    return HitPointForm(context,battler,ability,FALSE);
}

int Cfru_FormEndTurn(void *context, int battler, int ability) {
    u8 *ctx = context;
    MegaBattleMon *mon = BattleMon(ctx,battler);
    if (ability == ABILITY_HUNGER_SWITCH && mon->species == SPECIES_MORPEKO)
        return SetBattleForm(ctx,battler,(mon->formAndShiny & 1)^1) ? 346 : 0;
    if (ability == ABILITY_ICE_FACE && mon->species == SPECIES_EISCUE) {
        u32 hail = *(u32 *)(ctx+0x180) & 0xC0;
        BOOL newHail = hail && !(State(ctx)->iceHail & (1<<battler));
        if (hail) State(ctx)->iceHail |= 1<<battler;
        else State(ctx)->iceHail &= ~(1<<battler);
        if (newHail && SetBattleForm(ctx,battler,0)) {
            Pokemon *original=BattleSystem_GetPartyPokemon(State(ctx)->system,battler,ctx[0x219C+battler]);
            for (int i=0; i<NELEMS(State(ctx)->iceBroken); i++)
                if (State(ctx)->iceBroken[i]==original) State(ctx)->iceBroken[i]=NULL;
            return 346;
        }
    }
    return HitPointForm(ctx,battler,ability,TRUE);
}

int Cfru_FormBeforeMove(void *context, int battler, int move) {
    u8 *ctx=context;
    MegaBattleMon *mon=BattleMon(ctx,battler);
    if (Battler_Ability(ctx,battler)==ABILITY_STANCE_CHANGE && mon->species==SPECIES_AEGISLASH &&
        (move==MOVE_KINGS_SHIELD || ((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move].class != CLASS_STATUS))
        return SetBattleForm(ctx,battler,move!=MOVE_KINGS_SHIELD) ? 346 : 0;
    return 0;
}

void Cfru_HisuiRecoil(u8 *ctx, int battler, int damage) {
    MegaBattleMon *user=BattleMon(ctx,battler);
    if (user->species!=SPECIES_BASCULIN || (user->formAndShiny&31)!=2 || damage<=0) return;
    Pokemon *mon=BattleSystem_GetPartyPokemon(State(ctx)->system,battler,ctx[0x219C+battler]);
    if (GetMonData(mon,MON_DATA_SPECIES,NULL)!=SPECIES_BASCULIN) return;
    int total=mon->box.hisuiProgress+damage;
    mon->box.hisuiProgress = user->hp<=damage ? 0 : (total>294 ? 294 : total);
}

void Cfru_FormMoveResult(void *context) {
    u8 *ctx=context;
    int battler=*(int *)(ctx+0x64), move=*(int *)(ctx+0x3044);
    if ((u32)battler >= 4 || (*(u32 *)(ctx+0x216C)&0x801FDA49)) return;
    MegaBattleMon *mon=BattleMon(ctx,battler);
    int form = mon->formAndShiny & 31, next=form;
    if ((mon->species==SPECIES_STANTLER && move==MOVE_PSYSHIELD_BASH) ||
        (mon->species==SPECIES_QWILFISH && form==1 && move==MOVE_BARB_BARRAGE)) {
        Pokemon *original=BattleSystem_GetPartyPokemon(State(ctx)->system,battler,ctx[0x219C+battler]);
        if (GetMonData(original,MON_DATA_SPECIES,NULL)==mon->species && original->box.hisuiProgress<20)
            ++original->box.hisuiProgress;
    }
    if (move == MOVE_RELIC_SONG && mon->species==SPECIES_MELOETTA) next=form^1;
    if (mon->species==SPECIES_CRAMORANT && !form && (move==MOVE_SURF || move==MOVE_DIVE) &&
        Battler_Ability(ctx,battler)==ABILITY_GULP_MISSILE)
        next = mon->hp > *(int *)((u8 *)mon+0x50)/2 ? 1 : 2;
    if (SetBattleForm(ctx,battler,next)) State(ctx)->pendingForm |= 1<<battler;
}

BOOL Cfru_FormOnKnockout(void *context, int fainted) {
    u8 *ctx=context;
    int attacker=*(int *)(ctx+0x64);
    if ((u32)attacker>=4 || fainted != *(int *)(ctx+0x6C) || !((attacker^fainted)&1) ||
        *(u32 *)(ctx+0x216C)&0x801FDA49) return FALSE;
    MegaBattleMon *mon=BattleMon(ctx,attacker);
    if (!mon->hp || mon->species!=SPECIES_GRENINJA || Battler_Ability(ctx,attacker)!=ABILITY_BATTLE_BOND) return FALSE;
    return SetBattleForm(ctx,attacker,1);
}

int Cfru_GulpHit(void *context, int target) {
    u8 *ctx=context;
    MegaBattleMon *mon=BattleMon(ctx,target);
    int form=mon->formAndShiny & 31, attacker=*(int *)(ctx+0x64);
    if (mon->species!=SPECIES_CRAMORANT || (form!=1 && form!=2) || attacker==target || !BattleMon(ctx,attacker)->hp)
        return 0;
    if (!SetBattleForm(ctx,target,0)) return 0;
    State(ctx)->gulpForm=(u8)form;
    *(int *)(ctx+0x88)=3;
    *(int *)(ctx+0x94)=attacker;
    *(int *)(ctx+0x8C)=23;
    int hp=*(int *)((u8 *)BattleMon(ctx,attacker)+0x50)/4;
    *(int *)(ctx+0x215C)=Battler_Ability(ctx,attacker)==ABILITY_MAGIC_GUARD ? 0 : -(hp ? hp : 1);
    return 347;
}

BOOL Cfru_GulpParalysis(void *context) {
    return State(context)->gulpForm == 2;
}

int Cfru_BlockFormDamage(void *context, int target, int move) {
    u8 *ctx=context;
    MegaBattleMon *mon=BattleMon(ctx,target);
    int attacker=*(int *)(ctx+0x64);
    if (mon->species != SPECIES_EISCUE || (mon->formAndShiny & 31) || (mon->status2 & (1u<<24)) ||
        attacker==target || *(int *)(ctx+0x2144)>=0 || ((MoveTable *)((u8 *)Cfru_GetMoveTable(ctx)))[move].class!=CLASS_PHYSICAL ||
        !Battler_IgnorableAbility(ctx,attacker,target,ABILITY_ICE_FACE)) return 0;
    if (!SetBattleForm(ctx,target,1)) return 0;
    CfruMegaState *state = State(ctx);
    struct Pokemon *original=BattleSystem_GetPartyPokemon(state->system,target,ctx[0x219C+target]);
    for (int i=0; i<NELEMS(state->iceBroken); i++)
        if (!state->iceBroken[i] || state->iceBroken[i]==original) { state->iceBroken[i]=original; break; }
    *(int *)(ctx+0x2144)=0;
    if (*(u32 *)(ctx+0x180)&0xC0) State(ctx)->iceHail |= 1<<target;
    return 346;
}

extern void Cfru_InitRetailMon(void *system, u8 *ctx, int battler, int slot);
extern void Cfru_CalcNativeOrder(void *system, u8 *ctx);
void Cfru_LoadBattleMon(void *system, u8 *ctx, int battler, int slot);
int Cfru_MegaSelection(u8 *ctx, int battler, void *system);
void Cfru_CalcExecutionOrder(void *system, u8 *ctx);

void Cfru_LoadBattleMon(void *system, u8 *ctx, int battler, int slot) {
    MegaBattleMon *battle = BattleMon(ctx, battler);
    CfruMegaState *state = State(ctx);
    struct Pokemon *mon;
    const CfruMegaForm *form;
    int i;
    Cfru_InitRetailMon(system, ctx, battler, slot);
    state->system = system;
    Cfru_BeginIllusion(system,ctx,battler,slot);
    if (battle->species == SPECIES_XERNEAS) battle->formAndShiny &= 0xE0;
    state->formHpBonus[battler] = 0;
    state->iceHail &= ~(1<<battler);
    state->pendingForm &= ~(1<<battler);
    state->mimicryMask &= ~(1 << battler);
    Cfru_Mimicry(ctx);
    if (battle->species == SPECIES_ZYGARDE || battle->species == SPECIES_GRENINJA) {
        mon = BattleSystem_GetPartyPokemon(system,battler,slot);
        for (i = 0; i < NELEMS(state->persistentForm); i++) {
            if (state->persistentForm[i].mon != mon) continue;
            int partyHp = battle->hp;
            SetBattleForm(ctx,battler,state->persistentForm[i].form);
            if (battle->species == SPECIES_ZYGARDE && state->persistentForm[i].savedHp == partyHp)
                battle->hp = state->persistentForm[i].trueHp;
            break;
        }
    }
    if (battle->species == SPECIES_MIMIKYU)
        Cfru_RestoreDisguise(ctx, battler, BattleSystem_GetPartyPokemon(system, battler, slot));
    Cfru_ClearMoveVolatiles(ctx, battler);
    Cfru_ApplyFacilityRules(system, ctx, battler);
    if (!Enabled(system))
        return;
    Cfru_GimmickOnLoad(system, ctx, battler);
    mon = BattleSystem_GetPartyPokemon(system, battler, slot);
    for (i = 0; i < 4; i++) {
        if (state->used[i].mon == mon) {
            ApplyForm(ctx,battle, mon, state->used[i].form);
            Cfru_SyncPrimalWeather(ctx, battler);
            return;
        }
    }
    form = Cfru_MegaFormForStone(battle->species, battle->heldItem, battle->moves);
    if (form != NULL && form->form == 31) ApplyForm(ctx,battle, mon, form);
    Cfru_SyncPrimalWeather(ctx, battler);
}

int Cfru_MegaSelection(u8 *ctx, int battler, void *system) {
    Cfru_SandsSelect(system,ctx,battler);
    int menu = ctx[battler];
    CfruMegaState *state = State(ctx);
    Cfru_GimmickInput(ctx, battler, menu, gSystem.heldKeysRaw);
    if (menu == 0)
        state->request &= ~(1 << battler);
    else if (menu == 3 && (gSystem.heldKeysRaw & (1 << 9)))
        state->request |= 1 << battler;
    return menu;
}

static void QueueScript(u8 *ctx, int battler, int script) {
    *(u32 *)(ctx + 0x118) = battler;
    Cfru_LoadScript(ctx, 1, script);
    *(u32 *)(ctx + 0x0C) = *(u32 *)(ctx + 8);
    *(u32 *)(ctx + 8) = 21;
}

static BOOL TryMega(void *system, u8 *ctx) {
    CfruMegaState *state = State(ctx);
    int battler, i;
    if (!Enabled(system))
        return FALSE;
    for (battler=0; battler<4; ++battler) {
        if (state->illusion[battler].species && Battler_Ability(ctx,battler) != ABILITY_ILLUSION &&
            Cfru_BreakIllusion(system,ctx,battler)) {
            QueueScript(ctx,battler,358);
            return TRUE;
        }
        if (state->pendingForm & (1<<battler)) {
            state->pendingForm &= ~(1<<battler);
            QueueScript(ctx,battler,346);
            return TRUE;
        }
    }
    for (battler = 0; battler < BattleSystem_GetMaxBattlers(system); battler++) {
        MegaBattleMon *battle = BattleMon(ctx, battler);
        struct Party *party = BattleSystem_GetParty(system, battler);
        const CfruMegaForm *form;
        struct Pokemon *mon;
        if (battle->hp <= 0 || Cfru_RegionalIndex(battle->species, battle->formAndShiny & 31) >= 0 || (battle->formAndShiny & 31) >= 29 ||
            (battle->status2 & (1u << 21)) || (ctx[0x3108] & (1 << battler)) ||
            *(u32 *)(ctx + 0x21A8 + 16*battler) != 13)
            continue;
        form = Cfru_MegaFormForStone(battle->species, battle->heldItem, battle->moves);
        if (battle->species == SPECIES_NECROZMA && battle->heldItem == ITEM_ULTRANECROZIUM_Z &&
            ((battle->formAndShiny & 31) == 1 || (battle->formAndShiny & 31) == 2))
            form = Cfru_FusedForm(SPECIES_NECROZMA, 29);
        if (form == NULL || form->form == 31)
            continue;
        if (party == BattleSystem_GetParty(system, 0)) {
            if (!(state->request & (1 << battler)) || !Bag_HasItem(BattleSystem_GetBag(system), form->species == SPECIES_NECROZMA ? ITEM_Z_RING : ITEM_KEY_STONE, 1, HEAP_ID_5))
                continue;
        } else if (!(BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER)) {
            continue;
        }
        for (i = 0; i < 4 && state->used[i].owner; i++)
            if (state->used[i].owner == party)
                break;
        if (i == 4 || state->used[i].owner)
            continue;
        mon = BattleSystem_GetPartyPokemon(system, battler, ctx[0x219C + battler]);
        state->used[i].owner = party;
        state->used[i].mon = mon;
        state->used[i].form = form;
        ApplyForm(ctx,battle, mon, form);
        Cfru_SyncPrimalWeather(ctx, battler);
        // Clear the old ability's entry marker for Trace, weather and Intimidate.
        battle->entryAbilityFlags &= ~0x7FFu;
        state->checkEntryAbilities = TRUE;
        QueueScript(ctx, battler, form->species == SPECIES_NECROZMA ? 298 : 294);
        return TRUE;
    }
    if (state->checkEntryAbilities) {
        int script = BattleSystem_TriggerEffectOnSwitch(system, ctx);
        if (script) {
            // TryAbilityOnEntry populated the message battler for its own script.
            QueueScript(ctx, *(u32 *)(ctx + 0x118), script);
            return TRUE;
        }
        state->checkEntryAbilities = FALSE;
    }
    state->request = 0;
    return FALSE;
}
void Cfru_CalcExecutionOrder(void *system, u8 *ctx) {
    if (!TryMega(system, ctx) && !Cfru_PrepareGimmick(system, ctx))
        Cfru_CalcNativeOrder(system, ctx);
}
#endif
