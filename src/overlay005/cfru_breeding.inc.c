static int Cfru_OvalCharmScore(int chance) {
    if (!chance || !Bag_CanRemoveItem(SaveData_GetBag(SaveData_Ptr()), ITEM_OVAL_CHARM, 1, HEAP_ID_FIELD1)) return chance;
    switch (chance) {
    case 20: return 40;
    case 50: return 80;
    case 70: return 88;
    default: return chance;
    }
}

static void Cfru_InheritIVs(Pokemon *egg, Daycare *daycare) {
    static const u8 powerStat[] = {1, 2, 4, 5, 3, 0}; /* Bracer through Weight */
    u8 available[] = {0, 1, 2, 3, 4, 5};
    int forcedParent[2], forced = 0, count = 3;
    for (int i = 0; i < 2; ++i) {
        int item = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, i), MON_DATA_HELD_ITEM, NULL);
        if (item == ITEM_DESTINY_KNOT) count = 5;
        if (item >= ITEM_POWER_BRACER && item <= ITEM_POWER_WEIGHT) forcedParent[forced++] = i;
    }
    for (int i = 0; i < count; ++i) {
        int index, parent;
        if (i == 0 && forced) {
            parent = forcedParent[forced == 2 ? LCRNG_Next() % 2 : 0];
            u32 item = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, parent), MON_DATA_HELD_ITEM, NULL);
            index = powerStat[item - ITEM_POWER_BRACER];
        } else {
            index = LCRNG_Next() % (6 - i);
            parent = LCRNG_Next() % 2;
        }
        int attr = MON_DATA_HP_IV + available[index];
        u32 value = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, parent), attr, NULL);
        Pokemon_SetValue(egg, attr, &value);
        available[index] = available[5 - i];
    }
}

static int Cfru_EverstoneParent(Daycare *daycare) {
    BOOL first = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, 0), MON_DATA_HELD_ITEM, NULL) == ITEM_EVERSTONE;
    BOOL second = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, 1), MON_DATA_HELD_ITEM, NULL) == ITEM_EVERSTONE;
    if (first && second) return LCRNG_Next() % 2;
    return first ? 0 : second ? 1 : -1;
}

static u32 Cfru_EggPersonality(Daycare *daycare, u32 pid, u32 ot) {
    if (Pokemon_IsPersonalityShiny(ot, pid)) return pid;
    BOOL differentTrainer = BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, 0), MON_DATA_OT_ID, NULL) !=
                            BoxPokemon_GetValue(Daycare_GetBoxMon(daycare, 1), MON_DATA_OT_ID, NULL);
    int extra = (differentTrainer || Daycare_AreParentLanguagesDifferent(daycare)) ? 5 : 0;
    if (Bag_CanRemoveItem(SaveData_GetBag(SaveData_Ptr()), ITEM_SHINY_CHARM, 1, HEAP_ID_FIELD1)) extra += 2;
    for (int i = 0; i < extra; ++i) {
        if (Pokemon_IsPersonalityShiny(ot, MTRNG_Next())) {
            u32 shiny;
            do {
                shiny = Pokemon_FindShinyPersonality(ot);
            } while (Pokemon_GetNatureOf(pid) != Pokemon_GetNatureOf(shiny) || (pid & 1) != (shiny & 1));
            return shiny;
        }
    }
    return pid;
}

static BOOL HasMove(const u16 *list, int count, u16 move) {
    for (int i = 0; i < count; ++i) if (list[i] == move) return TRUE;
    return FALSE;
}

static void GiveInheritedMove(Pokemon *egg, u16 move) {
    if (Pokemon_AddMove(egg, move) == 0xffff) Pokemon_ReplaceMove(egg, move);
}

static void Cfru_InheritMovesAndBall(Pokemon *egg, BoxPokemon *father, BoxPokemon *mother) {
    int species = Pokemon_GetValue(egg, MON_DATA_SPECIES, NULL);
    u16 levelMoves[MAX_LEARNSET_ENTRIES];
    u16 moves[2][4];
    int count = Pokemon_LoadLevelUpMoveIdsOf((u16)species, Pokemon_GetValue(egg, MON_DATA_FORM, NULL), levelMoves);
    BoxPokemon *parents[2] = {father, mother};
    for (int parent = 0; parent < 2; ++parent)
        for (int slot = 0; slot < 4; ++slot)
            moves[parent][slot] = (u16)BoxPokemon_GetValue(parents[parent], MON_DATA_MOVE1 + slot, NULL);
    for (int i = 0; i < 4; ++i) {
        u16 move = moves[0][i];
        if (move && HasMove(moves[1], 4, move) && HasMove(levelMoves, count, move)) GiveInheritedMove(egg, move);
    }
    u16 eggMoves[MAX_EGG_MOVES];
    int eggCount = Cfru_EggMoves(species, Pokemon_GetForm(egg), eggMoves);
    for (int parent = 0; parent < 2; parent++)
        for (int slot = 0; slot < LEARNED_MOVES_MAX; slot++) {
            u16 move = moves[parent][slot];
            if (move && HasMove(eggMoves, eggCount, move)) GiveInheritedMove(egg, move);
        }
    int first = BoxPokemon_GetValue(father, MON_DATA_SPECIES, NULL);
    int second = BoxPokemon_GetValue(mother, MON_DATA_SPECIES, NULL);
    BoxPokemon *donor = second == SPECIES_DITTO || (first == second && LCRNG_Next() % 2) ? father : mother;
    u8 ball = (u8)BoxPokemon_GetValue(donor, MON_DATA_POKEBALL, NULL);
    if (!ball || ball == ITEM_MASTER_BALL || ball == ITEM_CHERISH_BALL) ball = ITEM_POKE_BALL;
    u16 extraBall = (u16)BoxPokemon_GetValue(donor, MON_DATA_UNUSED_114, NULL);
    if (extraBall == ITEM_PARK_BALL) ball = ITEM_POKE_BALL;
    if ((first == SPECIES_DITTO ? mother : father)->hiddenAbility || mother->hiddenAbility) {
        BoxPokemon *parent = second == SPECIES_DITTO ? father : mother;
        if (parent->hiddenAbility && LCRNG_Next() % 100 < 60) Cfru_SetHiddenAbility(Pokemon_GetBoxPokemon(egg));
    }
    if (extraBall >= ITEM_FAST_BALL && extraBall <= ITEM_BEAST_BALL)
        Pokemon_SetValue(egg, MON_DATA_UNUSED_114, &extraBall);
    Pokemon_SetValue(egg, MON_DATA_POKEBALL, &ball);
}
