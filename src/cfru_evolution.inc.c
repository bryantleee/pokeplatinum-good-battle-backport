/* Private helpers for the normal evolution and encrypted Pokémon access paths. */
enum {
    CFRU_EVO_DAY = 27, CFRU_EVO_NIGHT, CFRU_EVO_PARTY_TYPE, CFRU_EVO_WEATHER
};

static const struct {
    u16 species;
    u8 form, resultForm;
    SpeciesEvolution rule;
} sCfruEvolutionRules[] = {
#define EVO_LEVEL_NIGHT CFRU_EVO_NIGHT
#define EVO_RAINY_FOGGY_OW CFRU_EVO_WEATHER
#define EVO_ITEM_DAY EVO_LEVEL_WITH_HELD_ITEM_DAY
#define EVO_STONE EVO_USE_ITEM
#define EVO_FRIENDSHIP EVO_LEVEL_HAPPINESS
#define EVO_HAS_MOVE EVO_LEVEL_KNOW_MOVE
#define REGIONAL_EVOLUTION(species, form, method, param, target, newForm) { species, form, newForm, { method, param, target } },
#include "../res/cfru_data/regional_evolutions.inc"
#include "../res/cfru_data/hisui_evolutions.inc"
#undef REGIONAL_EVOLUTION
#undef EVO_HAS_MOVE
#undef EVO_FRIENDSHIP
#undef EVO_STONE
#undef EVO_ITEM_DAY
#undef EVO_RAINY_FOGGY_OW
#undef EVO_LEVEL_NIGHT
};

u8 Cfru_EvolutionForm(int species, int form, int target)
{
    for (int i = 0; i < NELEMS(sCfruEvolutionRules); i++) {
        if (sCfruEvolutionRules[i].species == species && sCfruEvolutionRules[i].form == form
            && sCfruEvolutionRules[i].rule.targetSpecies == target)
            return sCfruEvolutionRules[i].resultForm;
    }
    return form;
}

static void Cfru_RegionalEvolutions(int species, int form, SpeciesEvolution *rules)
{
    if (Cfru_RegionalIndex(species, form) < 0) return;
    memset(rules, 0, MAX_EVOLUTIONS * sizeof(*rules));
    int count = 0;
    for (int i = 0; i < NELEMS(sCfruEvolutionRules); i++)
        if (sCfruEvolutionRules[i].species == species && sCfruEvolutionRules[i].form == form)
            rules[count++] = sCfruEvolutionRules[i].rule;
}

static u16 Cfru_HisuiStone(int species, int item)
{
    if (item == ITEM_BLACK_AUGURITE && species == SPECIES_SCYTHER) return SPECIES_KLEAVOR;
    if (item == ITEM_PEAT_BLOCK && species == SPECIES_URSARING && IsNight()) return SPECIES_URSALUNA;
    if (item != ITEM_HISUI_ROCK) return SPECIES_NONE;
    switch (species) {
    case SPECIES_QUILAVA: return SPECIES_TYPHLOSION;
    case SPECIES_DEWOTT: return SPECIES_SAMUROTT;
    case SPECIES_PETILIL: return SPECIES_LILLIGANT;
    case SPECIES_RUFFLET: return SPECIES_BRAVIARY;
    case SPECIES_GOOMY: return SPECIES_SLIGGOO;
    case SPECIES_BERGMITE: return SPECIES_AVALUGG;
    case SPECIES_DARTRIX: return SPECIES_DECIDUEYE;
    }
    return SPECIES_NONE;
}

static u16 Cfru_HisuiProgress(int species, int form, int progress)
{
    if (species == SPECIES_STANTLER && progress >= 20) return SPECIES_WYRDEER;
    if (species == SPECIES_QWILFISH && form == 1 && progress >= 20) return SPECIES_OVERQWIL;
    if (species == SPECIES_BASCULIN && form == 2 && progress >= 294) return SPECIES_BASCULEGION;
    return SPECIES_NONE;
}

static int Cfru_SweetForm(int item)
{
    switch (item) {
    case ITEM_STRAWBERRY_SWEET: return 0;
    case ITEM_BERRY_SWEET: return 1;
    case ITEM_CLOVER_SWEET: return 2;
    case ITEM_FLOWER_SWEET: return 3;
    case ITEM_LOVE_SWEET: return 4;
    case ITEM_RIBBON_SWEET: return 5;
    case ITEM_STAR_SWEET: return 6;
    }
    return -1;
}

static struct {
    BoxPokemon *mon;
    u32 personality;
    u8 form;
} sEvolutionChoice;

static u8 Cfru_ResultForm(BoxPokemon *box, int species, int form, int target)
{
    if ((target && Cfru_HisuiStone(species, ITEM_HISUI_ROCK) == target)
        || (species == SPECIES_MILCERY && target == SPECIES_ALCREMIE)
        || (species == SPECIES_KUBFU && target == SPECIES_URSHIFU)) {
        if (sEvolutionChoice.mon == box && sEvolutionChoice.personality == box->personality) {
            sEvolutionChoice.mon = NULL;
            return sEvolutionChoice.form;
        }
        return 0;
    }
    if (species == SPECIES_TOXEL && target == SPECIES_TOXTRICITY)
        return (box->personality >> 16) % 10 < 5;
    if (Cfru_GenderForm(target)) return Pokemon_GetGenderOf(target, box->personality) == GENDER_FEMALE;
    return form ? Cfru_EvolutionForm(species, form, target) : 0;
}

static BOOL Cfru_PartyHasType(Party *party, int type)
{
    if (party) {
        for (int i = 0; i < Party_GetCurrentCount(party); i++) {
            Pokemon *member = Party_GetPokemonBySlotIndex(party, i);
            if (!Pokemon_GetValue(member, MON_DATA_IS_EGG, NULL)
                && (Pokemon_GetValue(member, MON_DATA_TYPE_1, NULL) == type
                    || Pokemon_GetValue(member, MON_DATA_TYPE_2, NULL) == type)) return TRUE;
        }
    }
    return FALSE;
}

static BOOL Cfru_EvolutionWeather(void)
{
    SaveData *save = SaveData_Ptr();
    if (!save) return FALSE;
    int weather = FieldOverworldState_GetWeather(SaveData_GetFieldOverworldState(save));
    return weather == OVERWORLD_WEATHER_RAINING || weather == OVERWORLD_WEATHER_HEAVY_RAIN
        || weather == OVERWORLD_WEATHER_THUNDERSTORM || weather == OVERWORLD_WEATHER_FOG;
}

static BOOL Cfru_KnowsFairyMove(Pokemon *mon)
{
    for (int i = 0; i < LEARNED_MOVES_MAX; i++) {
        int move = Pokemon_GetValue(mon, MON_DATA_MOVE1+i, NULL);
        if (move && MoveTable_LoadParam(move, MOVEATTRIBUTE_TYPE) == TYPE_FAIRY) return TRUE;
    }
    return FALSE;
}
