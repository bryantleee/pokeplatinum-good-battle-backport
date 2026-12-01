// Preserve the generated wild Pokémon (including PID, IVs and shininess) through the field transition.
static struct Pokemon sPrize;
static u8 sStars;
static u8 sOutcome;
static BOOL sDeliveredRewards;
static struct {
    u16 species;
    u8 form, abilitySlot;
    u16 drops[12];
} sDen;
static u8 sDenStars, sNextDrop;
static BOOL sPrepareDen, sTryGmax;
static const u16 sDenTiers[][2] = {
#include "../backport/raids/tiers.inc"
};

u16 Cfru_SelectRaidDen(int stars, unsigned seed, BOOL reroll) {
    sDenStars = 0;
    sPrepareDen = FALSE;
    if (stars < 1 || stars > 6) return 0;
    sDenStars = (u8)stars;
    // Most of the donor's locations reuse their five-star species for a six-star raid.
    int tier = stars == 6 && seed % 4 ? 4 : stars - 1;
    unsigned count = sDenTiers[tier][1];
    unsigned slot = seed % count;
    if (reroll) slot = (slot + 1 + LCRNG_Next() % (count - 1)) % count;
    NARC_ReadFromMemberByIndexPair(&sDen, NARC_INDEX_POKETOOL__TRAINER__TRDATA, 1025,
        (sDenTiers[tier][0] + slot) * sizeof(sDen), sizeof(sDen));
    sPrepareDen = TRUE;
    sTryGmax = stars == 6 && (reroll ? LCRNG_Next() : seed / count) % 4 == 0;
    return sDen.species;
}

BOOL Cfru_RaidWantsGmax(void) {
    return !sDenStars || sTryGmax;
}

void Cfru_ConfigureRaidPokemon(Pokemon *mon) {
    if (!sPrepareDen) return;
    sPrepareDen = FALSE;
    int species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
    if (species != sDen.species) {
        sDenStars = 0;
        return;
    }
    if (Cfru_GenderForm(species) && Pokemon_GetGender(mon) != (sDen.form ? GENDER_FEMALE : GENDER_MALE)) {
        u32 pid = mon->box.personality;
        // Changing both halves together preserves the trainer's original shiny roll.
        for (unsigned mask = 1; mask < 256; ++mask) {
            u32 candidate = pid ^ (mask << 16) ^ mask;
            u8 gender = Pokemon_GetGenderOf((u16)species, candidate);
            if (gender == (sDen.form ? GENDER_FEMALE : GENDER_MALE)) {
                sub_020780C4(mon, candidate);
                Pokemon_SetValue(mon, MON_DATA_GENDER, &gender);
                break;
            }
        }
    }
    if (sDen.form || Cfru_GenderForm(species)) {
        Cfru_SetPartyForm(mon, species, sDen.form);
        for (int i = 0; i < LEARNED_MOVES_MAX; ++i) Pokemon_SetMoveSlot(mon, 0, (u8)i);
        Cfru_RestoreDefaultMoves(mon);
    }
    int slot = sTryGmax && Cfru_GmaxForm(species, sDen.form, FALSE) ? 4 : sDen.abilitySlot;
    if (!slot || (slot == 4 && (LCRNG_Next() & 1))) Cfru_SetHiddenAbility(&mon->box);
    Cfru_GiveRaidEggMove(mon, species, sDenStars);
    u8 stats[6] = {0, 1, 2, 3, 4, 5};
    const u32 perfect = 31;
    for (int i = 0; i < sDenStars - 1; ++i) {
        int pick = LCRNG_Next() % (6 - i);
        Pokemon_SetValue(mon, MON_DATA_HP_IV + stats[pick], &perfect);
        stats[pick] = stats[5 - i];
    }
    Pokemon_CalcStats(mon);
    u16 hp = (u16)Pokemon_GetValue(mon, MON_DATA_MAX_HP, NULL);
    Pokemon_SetValue(mon, MON_DATA_HP, &hp);
}

void Cfru_SnapshotRaid(struct Pokemon *mon, u8 stars) {
    sPrize = *mon;
    sStars = stars;
    sOutcome = 0;
    sDeliveredRewards = FALSE;
    sNextDrop = 0;
}

static unsigned RewardQuantity(u16 item) {
    if (item >= ITEM_HEALTH_WING && item <= ITEM_SWIFT_WING) return 10 + LCRNG_Next() % 21;
    if (item >= ITEM_RED_SHARD && item <= ITEM_GREEN_SHARD) return 1 + LCRNG_Next() % 10;
    if (Item_IsBerry(item)) {
        if ((item >= ITEM_LANSAT_BERRY && item <= ITEM_ROWAP_BERRY) || item == ITEM_KEE_BERRY || item == ITEM_MARANGA_BERRY) return 1;
        if ((item >= ITEM_OCCA_BERRY && item <= ITEM_APICOT_BERRY) || item == ITEM_ROSELI_BERRY) return 1 + LCRNG_Next() % 2;
        if (item <= ITEM_LEPPA_BERRY || (item >= ITEM_FIGY_BERRY && item <= ITEM_IAPAPA_BERRY)) return 1 + LCRNG_Next() % 3;
        return 1 + LCRNG_Next() % 4;
    }
    if (Item_LoadParam(item, ITEM_PARAM_FIELD_POCKET, HEAP_ID_FIELD2) == POCKET_BALLS ||
        (item >= ITEM_POTION && item <= ITEM_REVIVAL_HERB)) return 1 + LCRNG_Next() % 5;
    if ((item >= ITEM_ETHER && item <= ITEM_MAX_ELIXIR) || (item >= ITEM_HP_UP && item <= ITEM_RARE_CANDY) ||
        item == ITEM_ZINC) return 1 + LCRNG_Next() % 3;
    return 1;
}

static void NextDenReward(Bag *bag, u16 *item, u16 *quantity) {
    static const u8 odds[] = {100, 80, 80, 50, 50, 30, 30, 25, 25, 5, 4, 1};
    if (!sDenStars) return;
    while (sNextDrop < NELEMS(odds)) {
        int slot = sNextDrop++;
        u16 reward = sDen.drops[slot];
        if (reward && LCRNG_Next() % 100 < odds[slot]) {
            u16 amount = (u16)RewardQuantity(reward);
            if (Bag_TryAddItem(bag, reward, amount, HEAP_ID_FIELD2)) {
                *item = reward;
                *quantity = amount;
                return;
            }
        }
    }
}

void Cfru_RaidOutcome(int outcome) {
    sOutcome = (u8)outcome;
}

static u16 NextBall(Bag *bag, u16 current) {
    u16 first = 0;
    BOOL found = FALSE;
    int i;
    for (i = 0; i < POKEBALL_POCKET_SIZE; i++) {
        BagItem *slot = &bag->pokeballs[i];
        if (!slot->item || !slot->quantity) continue;
        if (found) return slot->item;
        if (!first) first = slot->item;
        if (slot->item == current) found = TRUE;
    }
    return first;
}

BOOL ScrCmd_CfruRaidResult(ScriptContext *ctx) {
    u16 mode = ScriptContext_GetVar(ctx);
    u16 ball = ScriptContext_GetVar(ctx);
    u16 *result = ScriptContext_GetVarPointer(ctx);
    u16 *quantity = ScriptContext_GetVarPointer(ctx);
    SaveData *save = ctx->fieldSystem->saveData;
    Bag *bag = SaveData_GetBag(save);
    *result = 0;
    *quantity = 0;
    if (!sStars || (sOutcome != 1 && sOutcome != 4)) return FALSE;
    if (mode == 0) {
        if (!sDeliveredRewards) {
            if (Bag_TryAddItem(bag, ITEM_RARE_CANDY, sStars, HEAP_ID_FIELD2)) *quantity = sStars;
            sDeliveredRewards = TRUE;
        }
        *result = sOutcome == 1 ? 1 : 2;
    } else if (mode == 1 && sOutcome == 1) {
        *result = NextBall(bag,ball);
    } else if (mode == 2 && sOutcome == 1 && ball && NextBall(bag,0) &&
               Bag_CanRemoveItem(bag,ball,1,HEAP_ID_FIELD2) && Item_LoadParam(ball,ITEM_PARAM_FIELD_POCKET,HEAP_ID_FIELD2) == POCKET_BALLS) {
        u16 map = MapHeader_GetMapLabelTextID(ctx->fieldSystem->location->mapHeaderID);
        Pokemon_UpdateAfterCatch(&sPrize, SaveData_GetTrainerInfo(save), ball, map, 0, HEAP_ID_FIELD2);
        if (Party_AddPokemon(SaveData_GetParty(save), &sPrize)) *result = 1;
        else if (PCBoxes_TryStoreBoxMon(SaveData_GetPCBoxes(save), &sPrize.box)) *result = 2;
        if (*result) {
            Bag_TryRemoveItem(bag,ball,1,HEAP_ID_FIELD2);
            Pokedex_Capture(SaveData_GetPokedex(save), &sPrize);
            sStars = 0;
        }
    } else if (mode == 3) {
        sStars = 0;
    } else if (mode == 4) {
        NextDenReward(bag, result, quantity);
    }
    return FALSE;
}
