BOOL ScrCmd_CfruRadarTarget(ScriptContext *ctx) {
    u16 hundreds = ScriptContext_GetVar(ctx);
    u16 tens = ScriptContext_GetVar(ctx);
    u16 units = ScriptContext_GetVar(ctx);
    u16 *species = ScriptContext_GetVarPointer(ctx);
    u16 *level = ScriptContext_GetVarPointer(ctx);
    u16 dex = (u16)(100 * hundreds + 10 * tens + units);
    *species = dex > 493 ? dex + 8 : dex;
    if (!Pokedex_IsNationalDexObtained(SaveData_GetPokedex(ctx->fieldSystem->saveData))
        || dex > CFRU_NATIONAL_DEX_COUNT || (dex > 493 && !Cfru_HasExpandedSpecies(*species))) {
        *species = 0xffff;
        *level = 0;
    } else {
        Cfru_SetRadarTarget(*species);
        *level = Cfru_RadarSearchLevel(*species, FALSE);
    }
    return FALSE;
}

BOOL ScrCmd_CfruRaid(ScriptContext *ctx) {
    static const u16 bosses[][4] = {
        {SPECIES_SHINX, SPECIES_MACHOP, SPECIES_PSYDUCK, SPECIES_STUNKY},
        {SPECIES_LUXIO, SPECIES_HAUNTER, SPECIES_SNEASEL, SPECIES_GRAVELER},
        {SPECIES_ROSERADE, SPECIES_TOXICROAK, SPECIES_DRIFBLIM, SPECIES_BRONZONG},
        {SPECIES_LUCARIO, SPECIES_DRAPION, SPECIES_WEAVILE, SPECIES_MAGNEZONE},
        {SPECIES_GARCHOMP, SPECIES_TYRANITAR, SPECIES_GYARADOS, SPECIES_SNORLAX}
    };
    u16 stars = ScriptContext_GetVar(ctx);
    u16 *boss = ScriptContext_GetVarPointer(ctx);
    u16 *level = ScriptContext_GetVarPointer(ctx);
    *boss = 0;
    BOOL regional = stars >= 10, reroll = stars >= 20;
    if (regional) stars -= reroll ? 20 : 10;
    Cfru_SelectRaidDen(0, 0, FALSE);
    if (stars < 1 || stars > (regional ? 6 : 5) || Party_GetCurrentCount(SaveData_GetParty(ctx->fieldSystem->saveData)) == 0) {
        Cfru_SetPendingRaid(0, 0);
        return FALSE;
    }
    RTCDate date;
    GetCurrentDate(&date);
    unsigned day = (unsigned)DayNumberForDate(&date);
    if (regional) {
        if (reroll && !Bag_TryRemoveItem(SaveData_GetBag(ctx->fieldSystem->saveData), ITEM_WISHING_PIECE, 1, HEAP_ID_FIELD2)) {
            *boss = 0xffff;
            Cfru_SetPendingRaid(0, 0);
            return FALSE;
        }
        unsigned seed = day + 367u * ctx->fieldSystem->location->mapHeaderID + 131u * date.year;
        *boss = Cfru_SelectRaidDen(stars, seed, reroll);
        static const u8 levels[][2] = {{15,20}, {25,30}, {36,40}, {50,55}, {55,62}, {75,90}};
        *level = (u16)(levels[stars-1][0] + LCRNG_Next() % (1 + levels[stars-1][1] - levels[stars-1][0]));
    } else {
        *boss = bosses[stars - 1][day % 4];
        *level = (u16)(stars * 10 + 5);
    }
    Cfru_SetPendingRaid(*boss, (u8)stars);
    return FALSE;
}
BOOL ScrCmd_CfruBoxSelection(ScriptContext *ctx) {
    int operation = ScriptContext_GetVar(ctx);
    u16 *box = ScriptContext_GetVarPointer(ctx);
    u16 *slot = ScriptContext_GetVarPointer(ctx);
    u16 *species = ScriptContext_GetVarPointer(ctx);
    u16 *level = ScriptContext_GetVarPointer(ctx);
    if (operation == 0) {
        sChoosingBoxMon = TRUE;
        sChosenBox = sChosenSlot = 0xffff;
        return FALSE;
    }
    sChoosingBoxMon = FALSE;
    *box = sChosenBox;
    *slot = sChosenSlot;
    *species = *level = 0;
    if (*box >= MAX_PC_BOXES || *slot >= MAX_MONS_PER_BOX) return FALSE;
    PCBoxes *pc = SaveData_GetPCBoxes(ctx->fieldSystem->saveData);
    struct BoxPokemon *mon = PCBoxes_GetBoxMonAt(pc, *box, *slot);
    if (BoxPokemon_GetValue(mon, MON_DATA_IS_EGG, NULL)) return FALSE;
    *species = (u16)BoxPokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
    *level = (u16)BoxPokemon_GetValue(mon, MON_DATA_LEVEL, NULL);
    if (operation == 2 && *species && Pokedex_IsNationalDexObtained(SaveData_GetPokedex(ctx->fieldSystem->saveData))) {
        Cfru_SetRadarTarget(*species);
        *level = Cfru_RadarSearchLevel(*species, FALSE);
    } else if (operation == 2) *species = 0;
    return FALSE;
}

int Cfru_SwapPartyItems(Party *party, int from, int to) {
    if ((unsigned int)from >= Party_GetCurrentCount(party) || (unsigned int)to >= Party_GetCurrentCount(party) || from == to) return 0;
    Pokemon *source = Party_GetPokemonBySlotIndex(party, from);
    Pokemon *dest = Party_GetPokemonBySlotIndex(party, to);
    if (Pokemon_GetValue(source, MON_DATA_IS_EGG, NULL) || Pokemon_GetValue(dest, MON_DATA_IS_EGG, NULL)) return 0;
    u16 held = (u16)Pokemon_GetValue(source, MON_DATA_HELD_ITEM, NULL);
    u16 other = (u16)Pokemon_GetValue(dest, MON_DATA_HELD_ITEM, NULL);
    if (!held) return 1;
    if (Item_IsMail(held) || Item_IsMail(other)) return 2;
    Pokemon_SetValue(source, MON_DATA_HELD_ITEM, &other);
    Pokemon_SetValue(dest, MON_DATA_HELD_ITEM, &held);
    return other ? 4 : 3;
}
