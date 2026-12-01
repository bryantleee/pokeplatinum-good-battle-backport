static enum CfruFacility sFormat;
static u8 sGimmick;
static CfruMineRound sMine;
static u8 sRecord, sPendingGroup;
static u32 sCircusFlags;
enum CfruMineRule Cfru_MineRule(void) { return sFormat==FACILITY_MINE ? (enum CfruMineRule)sMine.rule : MINE_STANDARD; }
int Cfru_MineDynamax(void) { return sFormat==FACILITY_MINE ? sMine.dynamax : -1; }
u32 Cfru_CircusFlags(void) { return sFormat==FACILITY_CIRCUS ? sCircusFlags : 0; }
BOOL Cfru_FacilityInverse(void) {
    return (sFormat==FACILITY_MINE && sMine.inverse) || sFormat==FACILITY_INVERSE || (Cfru_CircusFlags() & (1u<<17));
}

typedef struct {
    u16 species,item,moves[4];
    u8 iv[6],ev[6],nature,slot,formats,tier;
} FrontierSpread;

static const u16 sTierRanges[][2] = {
#include "../backport/frontier/tiers.inc"
};

// The optional upstream UNBOUND table supplies complete competitive sets. A
// native NARC member holds them outside the ARM9's permanently resident RAM.
static BOOL EligibleSkySpecies(int species, int form, int ability);

static int SpreadAbility(const FrontierSpread *set) {
    int form = (set->formats >> 2) & 31;
    const CfruMegaForm *fused = Cfru_FusedForm(set->species,form);
    if (fused) return fused->ability;
    if (!set->slot) {
        int ability = Cfru_HiddenAbility(set->species,form);
        if (ability) return ability;
    }
    int ability = SpeciesData_GetFormValue(set->species,form,set->slot==2 ? SPECIES_DATA_ABILITY_2 : SPECIES_DATA_ABILITY_1);
    return ability ? ability : (int)SpeciesData_GetFormValue(set->species,form,SPECIES_DATA_ABILITY_1);
}

static void BuildFrontierParty(Party *team, int streak, int limit) {
    NARC *archive=NARC_ctor(NARC_INDEX_POKETOOL__TRAINER__TRDATA,HEAP_ID_FIELD2);
    u16 usedSpecies[6]={0}, usedItems[6]={0};
    BOOL mine=sFormat==FACILITY_MINE;
    BOOL doubles=mine ? sMine.doubles : sFormat==FACILITY_DOUBLES;
    int tier = streak<3 ? 2 : streak<7 ? 1 : 0;
    const int setCount=sTierRanges[3][0]+sTierRanges[3][1];
    for (int i=0;i<limit;i++) {
        FrontierSpread set;
        int group = streak>=21 && i==limit-1 && (streak%7==6 || LCRNG_Next()%3==0) ? 3 : tier;
        BOOL accepted=FALSE;
        int sweep = LCRNG_Next()%(mine ? setCount : sTierRanges[group][1]);
        int tries;
        for (tries=0;tries<64+(mine ? setCount : sTierRanges[group][1]) && !accepted;tries++) {
            int index;
            if (mine && tries>=64) {
                index=(sweep+tries-64)%setCount;
                group=0;
                while (group<3 && index>=sTierRanges[group+1][0]) group++;
                BOOL possible=FALSE;
                for (int roll=0;roll<100;roll++) if (Cfru_MineRosterPool(sMine.rule,roll)==group) { possible=TRUE; break; }
                if (!possible) continue;
            } else {
                if (mine) group=Cfru_MineRosterPool(sMine.rule,LCRNG_Next());
                int pick=tries<64 ? LCRNG_Next()%sTierRanges[group][1] : (sweep+tries-64)%sTierRanges[group][1];
                index=sTierRanges[group][0]+pick;
            }
            NARC_ReadFromMember(archive,1024,index*sizeof(set),sizeof(set),&set);
            if (!(set.formats & (doubles ? 2 : 1))) continue;
            if (mine) {
                CfruMineEntry trial;
                memcpy(&trial,&set,12);
                trial.form=(set.formats>>2)&31;
                trial.ability=(u8)SpreadAbility(&set);
                if (!Cfru_MineAllows(&trial,sMine.rule,doubles) || !Cfru_MineRosterAllows(&trial,sMine.rule,group)) continue;
            }
            accepted=TRUE;
            for (int j=0;j<i;j++) {
                if (set.species==usedSpecies[j] || (set.item && set.item==usedItems[j])) accepted=FALSE;
            }
            if (sFormat==FACILITY_SKY && !EligibleSkySpecies(set.species,(set.formats>>2)&31,SpreadAbility(&set))) accepted=FALSE;
        }
        if (!accepted) continue;
        Pokemon candidate;
        u8 form = (set.formats >> 2) & 31;
        do {
            sub_02074044(&candidate,set.species,mine ? sMine.level : 50,31,set.nature);
        } while (Cfru_GenderForm(set.species) && Pokemon_GetGender(&candidate) != (form ? GENDER_FEMALE : GENDER_MALE));
        candidate.box.gigantamax = set.formats >> 7;
        Pokemon_SetValue(&candidate,MON_DATA_FORM,&form);
        for (int stat=0;stat<6;stat++) {
            Pokemon_SetValue(&candidate,MON_DATA_HP_EV+stat,&set.ev[stat]);
            Pokemon_SetValue(&candidate,MON_DATA_HP_IV+stat,&set.iv[stat]);
        }
        Pokemon_SetValue(&candidate,MON_DATA_HELD_ITEM,&set.item);
        if (set.slot || Cfru_FusedForm(set.species, form) || !Cfru_SetHiddenAbility(&candidate.box)) {
            u8 ability=(u8)SpreadAbility(&set);
            if (ability) Pokemon_SetValue(&candidate,MON_DATA_ABILITY,&ability);
        }
        for (int j=0;j<4;j++) Pokemon_SetMoveSlot(&candidate,set.moves[j],(u8)j);
        Pokemon_CalcLevelAndStats(&candidate);
        if (i<Party_GetCurrentCount(team)) *Party_GetPokemonBySlotIndex(team,i)=candidate;
        else Party_AddPokemon(team,&candidate);
        usedSpecies[i]=set.species;
        usedItems[i]=set.item;
    }
    NARC_dtor(archive);
    Party_HealAllMembers(team);
}

static u32 ChooseCircusEffects(int streak) {
    u32 result=0;
    int limit=streak<20 ? 1 : streak<40 ? 2 : streak<50 ? 3 : streak<=70 ? 4 : 5;
    int choices=streak<10 ? 19 : streak<30 ? 24 : 32;
    for (int count=0;count<limit;) {
        int bit=LCRNG_Next()%choices;
        if ((result & (1u<<bit)) || (streak<30 && bit==19)) continue;
        if ((bit<=3 && (result&15)) || (bit>=4 && bit<=8 && (result&0x1F0)) ||
            ((bit==29 || bit==30) && (result&(3u<<29)))) continue;
        result|=1u<<bit;
        count++;
    }
    return result;
}

int Cfru_FacilityGimmick(void) { return sGimmick; }
enum CfruFacility Cfru_FacilityMode(void) {
    return sFormat;
}

static BOOL EligibleSkySpecies(int species, int form, int ability) {
    static const u16 grounded[] = {
        SPECIES_SPEAROW, SPECIES_FARFETCHD, SPECIES_HOOTHOOT, SPECIES_NATU,
        SPECIES_MURKROW, SPECIES_DELIBIRD, SPECIES_TAILLOW, SPECIES_STARLY,
        SPECIES_CHATOT, SPECIES_PIDOVE, SPECIES_ARCHEN, SPECIES_DUCKLETT,
        SPECIES_RUFFLET, SPECIES_VULLABY, SPECIES_FLETCHLING, SPECIES_HAWLUCHA,
        SPECIES_ROWLET, SPECIES_PIKIPEK, SPECIES_GENGAR, SPECIES_DODUO, SPECIES_DODRIO
    };
    for (int i = 0; i < NELEMS(grounded); ++i) if (grounded[i] == species) return FALSE;
    if (species == SPECIES_SHAYMIN && !form) return FALSE;
    if ((species == SPECIES_SILVALLY || species == SPECIES_ARCEUS) && form == TYPE_FLYING) return TRUE;
    return SpeciesData_GetFormValue(species,form,SPECIES_DATA_TYPE_1) == TYPE_FLYING ||
        SpeciesData_GetFormValue(species,form,SPECIES_DATA_TYPE_2) == TYPE_FLYING || ability == ABILITY_LEVITATE;
}

static BOOL Eligible(Pokemon *mon, int mode) {
    if (Pokemon_GetValue(mon,MON_DATA_IS_EGG,NULL) || !Pokemon_GetValue(mon,MON_DATA_HP,NULL)) return FALSE;
    if (mode != FACILITY_SKY) return TRUE;
    return EligibleSkySpecies((int)Pokemon_GetValue(mon,MON_DATA_SPECIES,NULL),(int)Pokemon_GetValue(mon,MON_DATA_FORM,NULL),(int)Pokemon_GetValue(mon,MON_DATA_ABILITY,NULL));
}

void Cfru_PrepareFacilityTeams(FieldBattleDTO *setup) {
    int streak=Cfru_FacilityStreak(sRecord,FALSE,FALSE);
    sGimmick=(u8)(streak%3);
    if (sFormat==FACILITY_CIRCUS) {
        sCircusFlags=ChooseCircusEffects(streak);
        if (sCircusFlags & (1u<<18)) sGimmick=2;
    }
    if (sFormat==FACILITY_MINE && sMine.dynamax) sGimmick=2;
    /* Work on FieldBattleDTO's party copies. The field save retains its party and inventory. */
    int limit = sFormat==FACILITY_MINE ? sMine.size : sFormat==FACILITY_DOUBLES ? 4 : 3;
    for (int side = 0; side <= 1; ++side) {
        Party *team = setup->parties[side];
        for (int i = Party_GetCurrentCount(team) - 1; i >= 0; --i) {
            if (sFormat!=FACILITY_MINE && !Eligible(Party_GetPokemonBySlotIndex(team, i), sFormat)) Party_RemovePokemonBySlotIndex(team, i);
        }
        while (Party_GetCurrentCount(team) > limit) Party_RemovePokemonBySlotIndex(team, Party_GetCurrentCount(team) - 1);
        for (int i = 0; i < Party_GetCurrentCount(team); ++i) {
            Pokemon *mon = Party_GetPokemonBySlotIndex(team, i);
            int species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
            u32 exp = Pokemon_GetSpeciesBaseExpAt(species, sFormat==FACILITY_MINE ? sMine.level : 50);
            Pokemon_SetValue(mon, MON_DATA_EXPERIENCE, &exp);
            Pokemon_CalcLevelAndStats(mon);
        }
        Party_HealAllMembers(team);
    }
    BuildFrontierParty(setup->parties[1],streak,limit);
    if (sFormat==FACILITY_MINE && sMine.rental) BuildFrontierParty(setup->parties[0],streak,limit);
    if ((Cfru_CircusFlags() & (1u<<19)) && Party_GetCurrentCount(setup->parties[0]) && Party_GetCurrentCount(setup->parties[1])) {
        Pokemon *player = Party_GetPokemonBySlotIndex(setup->parties[0],LCRNG_Next()%Party_GetCurrentCount(setup->parties[0]));
        Pokemon *enemy = Party_GetPokemonBySlotIndex(setup->parties[1],LCRNG_Next()%Party_GetCurrentCount(setup->parties[1]));
        Pokemon swap = *player;
        *player = *enemy;
        *enemy = swap;
    }
    // The four trainer formats retain a guaranteed gimmick demonstration.
    if (sFormat<=FACILITY_SKY && Party_GetCurrentCount(setup->parties[1])) {
        static const u16 species[] = { SPECIES_AERODACTYL, SPECIES_TOGEKISS, SPECIES_CORVIKNIGHT };
        static const u16 moves[] = { MOVE_ROCK_SLIDE, MOVE_AIR_SLASH, MOVE_DRILL_PECK };
        static const u16 items[] = { ITEM_AERODACTYLITE, ITEM_FLYINIUM_Z, ITEM_NONE };
        Pokemon *lead = Party_GetPokemonBySlotIndex(setup->parties[1],0);
        u16 held = items[sGimmick], move = moves[sGimmick];
        Pokemon_InitWith(lead,species[sGimmick],50,31,FALSE,0,OTID_NOT_SHINY,0);
        lead->box.gigantamax = sGimmick == 2;
        Pokemon_SetValue(lead,MON_DATA_HELD_ITEM,&held);
        Pokemon_SetMoveSlot(lead,move,0);
    }
    if (sFormat==FACILITY_MINE) {
        for (int side=0;side<=1;side++)
            for (int slot=0;slot<Party_GetCurrentCount(setup->parties[side]);slot++)
                Cfru_ApplyMineStats(Party_GetPokemonBySlotIndex(setup->parties[side],slot),(enum CfruMineRule)sMine.rule);
    }

}



void Cfru_ApplyMineStats(Pokemon *mon, enum CfruMineRule rule) {
    int species=Pokemon_GetValue(mon,MON_DATA_SPECIES,NULL), form=Pokemon_GetValue(mon,MON_DATA_FORM,NULL);
    int stats[6],total=0,level=Pokemon_GetValue(mon,MON_DATA_LEVEL,NULL);
    if (rule<MINE_SCALEMONS || rule>MINE_AVERAGE || (rule==MINE_SCALEMONS && species==SPECIES_SHEDINJA)) return;
    for (int stat=0;stat<6;stat++) {
        stats[stat]=SpeciesData_GetFormValue(species,form,(enum SpeciesDataParam)stat);
        total+=stats[stat];
    }
    if ((rule==MINE_350_CUP && total>350) || total<=stats[0]) return;
    for (int stat=0;stat<6;stat++) {
        int base=Cfru_MineBaseStat(rule,species,stat,stats[stat],stats[0],total);
        u16 value=(u16)((2*base+Pokemon_GetValue(mon,MON_DATA_HP_IV+stat,NULL)+
                            Pokemon_GetValue(mon,MON_DATA_HP_EV+stat,NULL)/4)*level/100);
        if (!stat) {
            value=species==SPECIES_SHEDINJA ? 1 : (u16)(value+level+10);
            Pokemon_SetValue(mon,MON_DATA_MAX_HP,&value);
            Pokemon_SetValue(mon,MON_DATA_HP,&value);
        } else {
            value=((value+5)*(100+10*Pokemon_GetStatAffinityOf(Pokemon_GetNature(mon),stat))/100);
            Pokemon_SetValue(mon,MON_DATA_ATK+stat-1,&value);
        }
    }
}

static int CheckMineParty(Party *team,int group) {
    if (Party_GetCurrentCount(team)!=6) return 0;
    for (int i=0;i<6;i++) {
        Pokemon *mon=Party_GetPokemonBySlotIndex(team,i);
        if (Pokemon_GetValue(mon,MON_DATA_IS_EGG,NULL)) return i+2;
        CfruMineEntry entry;
        entry.species=(u16)Pokemon_GetValue(mon,MON_DATA_SPECIES,NULL);
        entry.item=(u16)Pokemon_GetValue(mon,MON_DATA_HELD_ITEM,NULL);
        entry.ability=(u8)Pokemon_GetValue(mon,MON_DATA_ABILITY,NULL);
        entry.form=(u8)Pokemon_GetValue(mon,MON_DATA_FORM,NULL);
        for (int j=0;j<4;j++) entry.moves[j]=(u16)Pokemon_GetValue(mon,MON_DATA_MOVE1+j,NULL);
        if (!Cfru_MineGroupAllows(&entry,group)) return i+2;
    }
    return 1;
}

BOOL ScrCmd_CfruFacilityBattle(ScriptContext *ctx) {
    static const u16 leaders[] = {261, 262, 263, 264, 320, 267, 267};
    static const u16 fliers[] = {81, 74, 233, 261, 263, 233, 261};
    int mode = ScriptContext_GetVar(ctx);
    u16 *started = ScriptContext_GetVarPointer(ctx);
    *started = FALSE;
    Party *team = SaveData_GetParty(ctx->fieldSystem->saveData);
    if (mode>=17 && mode<=20) {
        int group=mode-17;
        sPendingGroup=0;
        int eligible=CheckMineParty(team,group);
        *started=(u16)eligible;
        if (eligible!=1) {
            *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8000)=(u16)(eligible>1 ? eligible-1 : 0);
            return FALSE;
        }
        Cfru_RollMineRound(group,Cfru_FacilityStreak(7+group,FALSE,FALSE),&sMine);
        sPendingGroup=(u8)(group+1);
        *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8000)=(u16)(CommonStrings_Text_Cfru310+sMine.rule);
        *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8001)=(u16)(CommonStrings_Text_Cfru320+(sMine.rental ? 2 : sMine.doubles));
        *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8003)=sMine.level;
        *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8004)=sMine.size;
        *FieldSystem_GetVarPointer(ctx->fieldSystem,0x8005)=(u16)(CommonStrings_Text_Cfru324+2*sMine.inverse+sMine.dynamax);
        return FALSE;
    }
    if (mode==27 && sPendingGroup) {
        sRecord=(u8)(6+sPendingGroup);
        sPendingGroup=0;
        mode=FACILITY_MINE;
    } else {
        if (mode<FACILITY_SINGLES || mode>=FACILITY_MINE) return FALSE;
        sRecord=(u8)mode;
    }
    int count = 0;
    for (int i = 0; i < Party_GetCurrentCount(team); ++i)
        if (Eligible(Party_GetPokemonBySlotIndex(team, i), mode)) ++count;
    if (mode!=FACILITY_MINE && count < (mode == FACILITY_DOUBLES ? 2 : 1)) return FALSE;
    sFormat = (enum CfruFacility)mode;
    int round = Cfru_FacilityStreak(sRecord, FALSE, FALSE) % NELEMS(leaders);
    u32 trainer = mode == FACILITY_SKY ? fliers[round] : leaders[round];
    *started = TRUE;
    u32 *result = FieldSystem_GetScriptMemberPtr(ctx->fieldSystem, SCRIPT_MANAGER_BATTLE_RESULT);
    Encounter_NewVsTrainer(ctx->task, trainer, (mode == FACILITY_DOUBLES || (mode==FACILITY_MINE && sMine.doubles)) ? trainer : 0, 0, HEAP_ID_FIELD2, result);
    return TRUE;
}

BOOL ScrCmd_CfruFacilityResult(ScriptContext *ctx) {
    u16 *streak = ScriptContext_GetVarPointer(ctx);
    u16 *prize = ScriptContext_GetVarPointer(ctx);
    u32 *result = FieldSystem_GetScriptMemberPtr(ctx->fieldSystem, SCRIPT_MANAGER_BATTLE_RESULT);
    *prize = 0;
    *streak = 0;
    if (sFormat == FACILITY_NONE) return FALSE;
    BOOL win = (*result & 15) == BATTLE_RESULT_WIN;
    *streak = Cfru_FacilityStreak(sRecord, TRUE, win);
    if (win) {
        *prize = *streak % 7 ? 1 : 7;
        WifiBattleTowerRecord_UpdateBattlePoints(SaveData_GetWifiBattleTowerRecord(ctx->fieldSystem->saveData), *prize, BATTLE_POINTS_FUNC_ADD);
    }
    sFormat = FACILITY_NONE;
    return FALSE;
}
