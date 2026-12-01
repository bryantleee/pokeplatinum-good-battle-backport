static const u8 sRules[][3] = {
    { MINE_STANDARD, MINE_CAMOMONS, MINE_BENJAMIN },
    { MINE_SCALEMONS, MINE_350_CUP, MINE_AVERAGE },
    { MINE_LITTLE, MINE_LITTLE_CAMO },
    { MINE_UBER, MINE_UBER_CAMO }
};

enum {
    BAN_OU=1, BAN_DOUBLE_OU=2, BAN_CAMO=4, BAN_BENJAMIN=8, LITTLE_CUP=16,
    BAN_SCALE=32, BAN_350=64, BAN_AVERAGE=128, GOOD_UBER=256, BAD_UBER=512
};
static const struct MineSpecies { u16 key,flags; } sSpecies[] = {
#include "../backport/frontier/mine_species.inc"
};
#include "../backport/frontier/mine_bans.inc"

static unsigned SpeciesFlags(int species, int form) {
    int lo=0, hi=NELEMS(sSpecies), key=species*32+form;
    while (lo<hi) {
        int mid=(lo+hi)/2;
        if (sSpecies[mid].key<key) lo=mid+1;
        else hi=mid;
    }
    return lo<NELEMS(sSpecies) && sSpecies[lo].key==key ? sSpecies[lo].flags : 0;
}

static BOOL Contains(const u16 *members,int count,int value) {
    for (int i=0;i<count;i++) if (members[i]==value) return TRUE;
    return FALSE;
}
#define HAS(list, value) Contains(list,NELEMS(list),value)

static BOOL HasBannedMove(const u16 *moves,const u16 *list,int count) {
    for (int i=0;i<4;i++) if (Contains(list,count,moves[i])) return TRUE;
    return FALSE;
}
#define BANNED_MOVES(list) HasBannedMove(set->moves,list,NELEMS(list))

BOOL Cfru_MineAllows(const CfruMineEntry *set, int rule, BOOL doubles) {
    unsigned flags=SpeciesFlags(set->species,set->form);
    int item=set->item,ability=set->ability;
    if (!set->species || set->species==SPECIES_EGG) return FALSE;
    switch (rule) {
    case MINE_STANDARD: case MINE_CAMOMONS: case MINE_BENJAMIN:
        if ((rule==MINE_CAMOMONS && (flags&BAN_CAMO)) || (rule==MINE_BENJAMIN && (flags&BAN_BENJAMIN))) return FALSE;
        if (doubles) {
            if ((flags&BAN_DOUBLE_OU) || HAS(gSmogonOUDoubles_ItemBanList,item) ||
                HAS(gSmogonOUDoubles_AbilityBanList,ability) || BANNED_MOVES(gSmogonOUDoubles_MoveBanList)) return FALSE;
            if (item==ITEM_LEPPA_BERRY && HAS(set->moves,MOVE_RECYCLE)) {
                static const u16 recycling[] = {MOVE_HEAL_PULSE,MOVE_MILK_DRINK,MOVE_MOONLIGHT,MOVE_MORNING_SUN,
                    MOVE_RECOVER,MOVE_ROOST,MOVE_SLACK_OFF,MOVE_SOFTBOILED,MOVE_WISH,MOVE_PAIN_SPLIT,MOVE_FLING};
                if (BANNED_MOVES(recycling)) return FALSE;
            }
        } else if ((flags&BAN_OU) || HAS(gSmogonOU_ItemBanList,item) || HAS(gSmogonOU_AbilityBanList,ability) ||
                   HAS(set->moves,MOVE_BATON_PASS)) return FALSE;
        return !BANNED_MOVES(gSmogon_MoveBanList);
    case MINE_LITTLE: case MINE_LITTLE_CAMO:
        return (flags&LITTLE_CUP) && !HAS(gSmogonLittleCup_ItemBanList,item) && !BANNED_MOVES(gSmogonLittleCup_MoveBanList);
    case MINE_AVERAGE:
        return !(flags&BAN_AVERAGE) && !HAS(gSmogonAverageMons_ItemBanList,item) && !HAS(gSmogonAverageMons_AbilityBanList,ability);
    case MINE_SCALEMONS:
        if ((flags&BAN_SCALE) || HAS(gSmogonScalemons_ItemBanList,item) || HAS(gSmogonScalemons_AbilityBanList,ability)) return FALSE;
        break;
    case MINE_350_CUP:
        if ((flags&BAN_350) || HAS(gSmogon350Cup_ItemBanList,item) || HAS(gSmogon350Cup_AbilityBanList,ability)) return FALSE;
        break;
    case MINE_UBER: case MINE_UBER_CAMO:
        if (set->species==SPECIES_ZACIAN) return FALSE;
        break;
    default: return FALSE;
    }
    return ability!=ABILITY_MOODY && !BANNED_MOVES(gSmogon_MoveBanList);
}

BOOL Cfru_MineGroupAllows(const CfruMineEntry *set, int group) {
    if ((unsigned)group>=4) return FALSE;
    for (int i=0;i<(group<2 ? 3 : 2);i++) {
        int rule=sRules[group][i];
        if (!Cfru_MineAllows(set,rule,FALSE) || !Cfru_MineAllows(set,rule,TRUE)) return FALSE;
    }
    return TRUE;
}

BOOL Cfru_MineCamo(int rule) {
    return rule==MINE_CAMOMONS || rule==MINE_LITTLE_CAMO || rule==MINE_UBER_CAMO;
}

int Cfru_MineBaseStat(int rule,int species,int stat,int base,int hp,int total) {
    if (rule==MINE_AVERAGE) return 100;
    if (rule==MINE_350_CUP && total<=350) return base*2;
    if (rule==MINE_SCALEMONS && species!=SPECIES_SHEDINJA && stat && total>hp) {
        int scaled=base*(600-hp)/(total-hp);
        return scaled>255 ? 255 : scaled;
    }
    return base;
}

BOOL Cfru_MinePowerDoubles(int species) {
    return Cfru_MineRule()!=MINE_SCALEMONS || species==SPECIES_SHEDINJA;
}

void Cfru_RollMineRound(int group,int streak,CfruMineRound *round) {
    u32 roll = streak<45 ? LCRNG_Next()&1 : LCRNG_Next()%10;
    round->rental=streak>=45 && roll==0;
    round->doubles=roll&1;
    round->rule=sRules[group][LCRNG_Next()%(group<2 ? 3 : 2)];
    if (group==2) round->level=5;
    else if (streak<10 || streak==19) round->level=50;
    else if (streak<19) round->level=(LCRNG_Next()&1) ? 50 : 100;
    else if (streak==49) round->level=100;
    else round->level=1+LCRNG_Next()%100;
    if (streak<10) round->size=round->doubles ? 4 : 3;
    else if (streak>=11 && streak<=39) {
        round->size=2+LCRNG_Next()%5;
        if (round->doubles && round->size==2) round->size=3;
    } else {
        round->size=1+LCRNG_Next()%6;
        if (round->doubles && round->size==1) round->size=2;
    }
    round->inverse=streak>=20 && (LCRNG_Next()&1);
    round->dynamax=streak>=20 && (LCRNG_Next()&1);
}

int Cfru_MineRosterPool(int rule,u32 roll) {
    switch (rule) {
    case MINE_UBER: case MINE_UBER_CAMO: return roll%100 < 75 ? 0 : 3;
    case MINE_LITTLE: case MINE_LITTLE_CAMO: return 2;
    case MINE_STANDARD: case MINE_CAMOMONS: return (roll&3)==0 ? 3 : 0;
    case MINE_BENJAMIN: return 0;
    case MINE_SCALEMONS: return (roll&7)<4 ? 2 : (roll&7)<6 ? 1 : 0;
    case MINE_350_CUP: return (roll&3)<2 ? 2 : (roll&3)==2 ? 3 : 0;
    default: {
        static const u8 averagePools[]={2,1,3,0};
        return averagePools[roll&3];
    }
    }
}

BOOL Cfru_MineRosterAllows(const CfruMineEntry *entry, int rule,int pool) {
    if (rule==MINE_UBER || rule==MINE_UBER_CAMO) {
        u32 flags=SpeciesFlags(entry->species,entry->form);
        return pool==3 ? !(flags&BAD_UBER) :
            (flags&GOOD_UBER) || entry->item==ITEM_MAWILITE || HAS(gSmogonOU_ItemBanList,entry->item);
    }
    if (rule==MINE_350_CUP && pool==2) {
        int total=0;
        for (int i=0;i<6;i++) total+=SpeciesData_GetFormValue(entry->species,entry->form,(enum SpeciesDataParam)i);
        return total>=250 && total<=350;
    }
    return TRUE;
}
