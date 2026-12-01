/* CFRU species and learnability tables, linked with the native Pokemon accessors. */
#include "cfru_species.h"

static const struct {
    u16 species;
    u8 form, hidden;
} sCfruRegionalForms[] = {
#define REGIONAL_FORM(species, form, group, hidden, baseText, formText) { species, form, hidden },
#include "../res/cfru_data/regional.inc"
#undef REGIONAL_FORM
};

static const struct {
    u16 species;
    u8 form;
} sCfruMegaGraphics[] = {
#define MEGA_FORM(species, stone, form, atk, def, speed, spa, spd, t1, t2, ability) { species, form },
#include "../res/cfru_data/mega_forms.inc"
#undef MEGA_FORM
};

static const struct {
    u16 species;
    u8 form;
    u16 member;
} sCfruFormGraphics[] = {
#define FORM_GRAPHICS(species, form, index) { species, form, index },
#include "../res/cfru_data/other_forms.inc"
#undef FORM_GRAPHICS
};

BOOL Cfru_HasExpandedSpecies(int species)
{
    return species >= CFRU_FIRST_SPECIES && species <= CFRU_LAST_BASE_SPECIES;
}

int Cfru_RegionalIndex(int species, int form)
{
    if (form) {
        for (int i = 0; i < NELEMS(sCfruRegionalForms); i++) {
            if (sCfruRegionalForms[i].species == species && sCfruRegionalForms[i].form == form) return i;
        }
    }
    return -1;
}

static BOOL PlatinumForm(int species, int form)
{
    return (species == SPECIES_SHAYMIN || species == SPECIES_GIRATINA) && form == 1
        || species == SPECIES_ROTOM && form >= 1 && form <= 5;
}

int Cfru_FormSpriteIndex(int species, int form)
{
    if (!form || PlatinumForm(species, form)) return -1;
    for (int i = 0; i < NELEMS(sCfruMegaGraphics); i++) {
        if (sCfruMegaGraphics[i].species == species && sCfruMegaGraphics[i].form == form) return i;
    }
    for (int i = 0; i < NELEMS(sCfruFormGraphics); i++) {
        if (sCfruFormGraphics[i].species == species && sCfruFormGraphics[i].form == form) return sCfruFormGraphics[i].member;
    }
    return -1;
}

int Cfru_PersonalIndex(int species, int form)
{
    return Pokemon_GetFormNarcIndex(species, form);
}

static const u8 sCfruHiddenAbilities[CFRU_LAST_BASE_SPECIES + 1] = {
#include "../res/cfru_data/hidden_abilities.inc"
};

int Cfru_HiddenAbility(int species, int form)
{
#ifdef CFRU_UNBOUND
    if (species == SPECIES_SPEAROW || species == SPECIES_FEAROW) return ABILITY_MERCILESS;
    if (species == SPECIES_SUNFLORA || species == SPECIES_SEVIPER) return ABILITY_GALE_WINGS;
    if (species == SPECIES_HOOPA && form == 1) return ABILITY_FILTER;
#endif
    int idx = Cfru_RegionalIndex(species, form);
    if (idx >= 0) return sCfruRegionalForms[idx].hidden;
    return (u32)species < NELEMS(sCfruHiddenAbilities) ? sCfruHiddenAbilities[species] : ABILITY_NONE;
}

BOOL Cfru_SetHiddenAbility(BoxPokemon *mon)
{
    u8 hidden = Cfru_HiddenAbility(BoxPokemon_GetValue(mon, MON_DATA_SPECIES, NULL), BoxPokemon_GetValue(mon, MON_DATA_FORM, NULL));
    if (hidden == ABILITY_NONE) return FALSE;
    BoxPokemon_SetValue(mon, MON_DATA_ABILITY, &hidden);
    mon->hiddenAbility = TRUE;
    return TRUE;
}

BOOL Cfru_UseAbilityMedicine(Pokemon *mon, u16 item, BOOL apply)
{
    BoxPokemon *box = Pokemon_GetBoxPokemon(mon);
    int species = BoxPokemon_GetValue(box, MON_DATA_SPECIES, NULL);
    if (!species || BoxPokemon_GetValue(box, MON_DATA_IS_EGG, NULL)) return FALSE;
    int form = BoxPokemon_GetValue(box, MON_DATA_FORM, NULL);
    int current = BoxPokemon_GetValue(box, MON_DATA_ABILITY, NULL);
    if (item == ITEM_DREAM_MIST) {
        int hidden = Cfru_HiddenAbility(species, form);
        if (!hidden || current == hidden || box->hiddenAbility) return FALSE;
        return !apply || Cfru_SetHiddenAbility(box);
    }
    if (item != ITEM_ABILITY_CAPSULE || box->hiddenAbility) return FALSE;
    u8 first = SpeciesData_GetFormValue(species, form, SPECIES_DATA_ABILITY_1);
    u8 second = SpeciesData_GetFormValue(species, form, SPECIES_DATA_ABILITY_2);
    if (!first || !second || first == second || (current != first && current != second)) return FALSE;
    if (apply) {
        u8 next = current == first ? second : first;
        BoxPokemon_SetValue(box, MON_DATA_ABILITY, &next);
        box->abilitySlotFlipped = (box->personality & 1) != (next == second);
    }
    return TRUE;
}

#include "../res/cfru_data/cfru_tutors.inc"
#include "../res/cfru_data/cfru_egg_moves.inc"

int Cfru_AppendTutors(int species, int form, u16 *moves, int count, const u16 *known)
{
    int regional = Cfru_RegionalIndex(species,form);
    int index = regional >= 0 ? CFRU_FIRST_FORM_PERSONAL + regional : Cfru_PersonalIndex(species, form);
    if ((u32)(index + 1) >= NELEMS(sTutorOffsets)) index = species;
    if ((u32)(index + 1) >= NELEMS(sTutorOffsets)) return count;
    for (int i = sTutorOffsets[index]; i < sTutorOffsets[index + 1]; i++) {
        u16 move = sTutorMoves[i];
        int j = 0;
        while (j < LEARNED_MOVES_MAX && known[j] != move) j++;
        if (j < LEARNED_MOVES_MAX) continue;
        for (j = 0; j < count && moves[j] != move; j++) { }
        if (j == count) moves[count++] = move;
    }
    return count;
}

int Cfru_EggMoves(int species, int form, u16 *moves)
{
    int regional = Cfru_RegionalIndex(species,form);
    int index = regional >= 0 ? CFRU_FIRST_FORM_PERSONAL + regional : Cfru_PersonalIndex(species, form);
    if ((u32)(index + 1) >= NELEMS(sEggOffsets)) index = species;
    if ((u32)(index + 1) >= NELEMS(sEggOffsets)) return 0;
    int count = sEggOffsets[index + 1] - sEggOffsets[index];
    memcpy(moves, sEggMoves + sEggOffsets[index], count * sizeof(u16));
    return count;
}

static const struct { u16 species; u8 ability, form; u16 message; } sAbilityAliases[] = {
#ifdef CFRU_UNBOUND
    { SPECIES_MAGCARGO, ABILITY_STORM_DRAIN, 0, ABILITY_EVAPORATE },
    { SPECIES_SPEAROW, ABILITY_MERCILESS, 0, ABILITY_DRILL_BEAK },
    { SPECIES_FEAROW, ABILITY_MERCILESS, 0, ABILITY_DRILL_BEAK },
    { SPECIES_SUNFLORA, ABILITY_GALE_WINGS, 0, ABILITY_GRASS_DASH },
    { SPECIES_SEVIPER, ABILITY_GALE_WINGS, 0, ABILITY_SLIPPERY_TAIL },
#endif
#ifdef CFRU_UNBOUND
    { SPECIES_HOOPA, ABILITY_FILTER, 1, ABILITY_PORTAL_POWER },
#endif
    { SPECIES_KLEAVOR, ABILITY_TOUGH_CLAWS, 0, ABILITY_SHARPNESS },
    { SPECIES_SAMUROTT, ABILITY_TOUGH_CLAWS, 1, ABILITY_SHARPNESS },
    { SPECIES_MEOWTH, ABILITY_STURDY, 0, 280 },
    { SPECIES_PERSIAN, ABILITY_STURDY, 0, 280 },
    { SPECIES_MACHOKE, ABILITY_STURDY, 0, 281 },
    { SPECIES_MACHAMP, ABILITY_STURDY, 0, 281 },
    { SPECIES_PONYTA, ABILITY_MOXIE, 0, 282 },
    { SPECIES_RAPIDASH, ABILITY_MOXIE, 0, 282 },
    { SPECIES_BLITZLE, ABILITY_MOXIE, 0, 283 },
    { SPECIES_ZEBSTRIKA, ABILITY_MOXIE, 0, 283 },
    { SPECIES_PIDOVE, ABILITY_MOXIE, 0, 284 },
    { SPECIES_TRANQUILL, ABILITY_MOXIE, 0, 284 },
    { SPECIES_UNFEZANT, ABILITY_MOXIE, 0, 284 },
    { SPECIES_BALTOY, ABILITY_MULTISCALE, 0, 285 },
    { SPECIES_CLAYDOL, ABILITY_MULTISCALE, 0, 285 },
    { SPECIES_MOTHIM, ABILITY_PROTEAN, 0, 286 },
    { SPECIES_MAREEP, ABILITY_GOOEY, 0, 287 },
    { SPECIES_FLAAFFY, ABILITY_GOOEY, 0, 287 },
    { SPECIES_AMPHAROS, ABILITY_GOOEY, 0, 287 },
    { SPECIES_GIRAFARIG, ABILITY_PARENTAL_BOND, 0, 288 },
    { SPECIES_SWABLU, ABILITY_COTTON_DOWN, 0, 289 },
    { SPECIES_ALTARIA, ABILITY_COTTON_DOWN, 0, 289 },
    { SPECIES_WHISMUR, ABILITY_PUNK_ROCK, 0, 290 },
    { SPECIES_LOUDRED, ABILITY_PUNK_ROCK, 0, 290 },
    { SPECIES_EXPLOUD, ABILITY_PUNK_ROCK, 0, 290 },
    { SPECIES_VIBRAVA, ABILITY_PUNK_ROCK, 0, 291 },
    { SPECIES_FLYGON, ABILITY_PUNK_ROCK, 0, 291 },
    { SPECIES_NOIBAT, ABILITY_PUNK_ROCK, 0, 291 },
    { SPECIES_NOIVERN, ABILITY_PUNK_ROCK, 0, 291 },
    { SPECIES_GLACEON, ABILITY_ICE_SCALES, 0, 292 },
    { SPECIES_SMOOCHUM, ABILITY_ICE_SCALES, 0, 292 },
    { SPECIES_JYNX, ABILITY_ICE_SCALES, 0, 292 },
    { SPECIES_DUSTOX, ABILITY_ICE_SCALES, 0, 293 },
    { SPECIES_CRABOMINABLE, ABILITY_GORILLA_TACTICS, 0, 294 },
    { SPECIES_SHIELDON, ABILITY_DAUNTLESS_SHIELD, 0, 295 },
    { SPECIES_BASTIODON, ABILITY_DAUNTLESS_SHIELD, 0, 295 },
    { SPECIES_VESPIQUEN, ABILITY_DAUNTLESS_SHIELD, 0, 296 },
    { SPECIES_LITLEO, ABILITY_MOXIE, 0, 297 },
    { SPECIES_PYROAR, ABILITY_MOXIE, 0, 297 },
    { SPECIES_REGIELEKI, ABILITY_LIGHTNING_ROD, 0, ABILITY_TRANSISTOR },
    { SPECIES_REGIDRAGO, ABILITY_PRESSURE, 0, ABILITY_DRAGONS_MAW },
    { SPECIES_URSHIFU, ABILITY_INNER_FOCUS, 0, ABILITY_UNSEEN_FIST },
    { SPECIES_SLOWBRO, ABILITY_GLUTTONY, 1, ABILITY_QUICK_DRAW },
    { SPECIES_SLOWKING, ABILITY_GLUTTONY, 1, ABILITY_CURIOUS_MEDICINE },
    { SPECIES_ARROKUDA, ABILITY_STALWART, 0, 269 },
    { SPECIES_BARRASKEWDA, ABILITY_STALWART, 0, 269 },
    { SPECIES_SOLGALEO, ABILITY_FULL_METAL_BODY, 0, 268 },
    { SPECIES_SCORBUNNY, ABILITY_PROTEAN, 0, 256 },
    { SPECIES_RABOOT, ABILITY_PROTEAN, 0, 256 },
    { SPECIES_CINDERACE, ABILITY_PROTEAN, 0, 256 },
    { SPECIES_GLASTRIER, ABILITY_MOXIE, 0, 264 },
    { SPECIES_SPECTRIER, ABILITY_MOXIE, 0, 265 },
    { SPECIES_CALYREX, ABILITY_UNNERVE, 1, 266 },
    { SPECIES_CALYREX, ABILITY_UNNERVE, 2, 267 }
};

int Cfru_AbilityStorageByte(int message) {
    if ((unsigned)message <= 255) return message;
    for (int i = 0; i < NELEMS(sAbilityAliases); ++i)
        if (sAbilityAliases[i].message == message) return sAbilityAliases[i].ability;
    return ABILITY_NONE;
}

int Cfru_AbilityMessage(int species, int storedAbility, int form) {
    // The DS saves one byte per ability. CFRU also shares identical effects.
    // Message IDs are independent of that byte, so regional names and both
    // riders can use separate names/descriptions in the summary.
    for (int i = 0; i < NELEMS(sAbilityAliases); i++) {
        if (species == sAbilityAliases[i].species && storedAbility == sAbilityAliases[i].ability
            && (sAbilityAliases[i].form == 0 || sAbilityAliases[i].form == form)) return sAbilityAliases[i].message;
    }
    return storedAbility;
}

int Cfru_MemoryType(unsigned item) {
    static const u8 types[] = {
        TYPE_FIGHTING, TYPE_FLYING, TYPE_POISON, TYPE_GROUND, TYPE_ROCK, TYPE_BUG,
        TYPE_GHOST, TYPE_STEEL, TYPE_FIRE, TYPE_WATER, TYPE_GRASS, TYPE_ELECTRIC,
        TYPE_PSYCHIC, TYPE_ICE, TYPE_DRAGON, TYPE_DARK, TYPE_FAIRY
    };
    unsigned slot = item - ITEM_FIGHTING_MEMORY;
    return slot < NELEMS(types) ? types[slot] : TYPE_NORMAL;
}


static struct {
    u32 personality;
    u16 species, form;
} sMaxArtwork[4];

void Cfru_SetMaxArtwork(int battler, int species, int form, u32 personality) {
    sMaxArtwork[battler].species = (u16)species;
    sMaxArtwork[battler].form = (u16)form;
    sMaxArtwork[battler].personality = personality;
}
int Cfru_MaxArtwork(int species, u32 personality) {
    for (int i = 0; i < 4; ++i)
        if (sMaxArtwork[i].species == species && sMaxArtwork[i].personality == personality)
            return sMaxArtwork[i].form;
    return -1;
}


int Cfru_ItemForm(int species, int item) {
    switch (species) {
    case SPECIES_ARCEUS:
        if (item == ITEM_PIXIE_PLATE) return TYPE_FAIRY;
        if (item >= ITEM_FLAME_PLATE && item <= ITEM_IRON_PLATE)
            return (int)Pokemon_GetArceusTypeOf(Item_LoadParam(item, ITEM_PARAM_HOLD_EFFECT, HEAP_ID_SYSTEM));
        return TYPE_NORMAL;
    case SPECIES_GIRATINA: return item == ITEM_GRISEOUS_ORB;
    case SPECIES_ZACIAN: return item == ITEM_RUSTED_SWORD;
    case SPECIES_ZAMAZENTA: return item == ITEM_RUSTED_SHIELD;
    case SPECIES_GENESECT:
        switch (item) {
        case ITEM_SHOCK_DRIVE: return 1;
        case ITEM_BURN_DRIVE: return 2;
        case ITEM_CHILL_DRIVE: return 3;
        case ITEM_DOUSE_DRIVE: return 4;
        }
        return 0;
    }
    return -1;
}

BOOL Cfru_GenderForm(int species) {
    switch (species) {
    case SPECIES_UNFEZANT: case SPECIES_FRILLISH: case SPECIES_JELLICENT:
    case SPECIES_PYROAR: case SPECIES_MEOWSTIC: case SPECIES_INDEEDEE: case SPECIES_BASCULEGION: return TRUE;
    }
    return FALSE;
}

void Cfru_SetPartyForm(Pokemon *mon, int species, int form) {
    u8 newForm = (u8)form;
    if (species == SPECIES_ROTOM) {
        static const u16 applianceMoves[] = { MOVE_NONE, MOVE_OVERHEAT, MOVE_HYDRO_PUMP, MOVE_BLIZZARD, MOVE_AIR_SLASH, MOVE_LEAF_STORM };
        int oldForm = Pokemon_GetValue(mon,MON_DATA_FORM,NULL);
        u16 old = oldForm < NELEMS(applianceMoves) ? applianceMoves[oldForm] : MOVE_NONE;
        u16 move = form ? applianceMoves[form] : MOVE_THUNDER_SHOCK;
        int slot = -1;
        for (int i = 0; i < LEARNED_MOVES_MAX; ++i) {
            u16 known = (u16)Pokemon_GetValue(mon,MON_DATA_MOVE1+i,NULL);
            if (known == old && old) { slot=i; break; }
            if (!known && slot < 0) slot=i;
        }
        if (slot >= 0 && (old || form)) Pokemon_SetMoveSlot(mon,move,(u8)slot);
    }
    if (species == SPECIES_URSHIFU) {
        int i;
        u16 from = form ? MOVE_WICKED_BLOW : MOVE_SURGING_STRIKES;
        u16 to = form ? MOVE_SURGING_STRIKES : MOVE_WICKED_BLOW;
        for (i = 0; i < LEARNED_MOVES_MAX; i++) {
            if (Pokemon_GetValue(mon, MON_DATA_MOVE1 + i, NULL) == from)
                Pokemon_SetValue(mon, MON_DATA_MOVE1 + i, &to);
        }
    }
    Pokemon_SetValue(mon, MON_DATA_FORM, &newForm);
    Pokemon_CalcAbility(mon);
    Pokemon_CalcStats(mon);
}


int Cfru_BallGraphic(int item) {
    static const u8 animations[] = {ITEM_QUICK_BALL, ITEM_ULTRA_BALL, ITEM_DIVE_BALL, ITEM_GREAT_BALL, ITEM_HEAL_BALL, ITEM_NEST_BALL, ITEM_DUSK_BALL, ITEM_POKE_BALL, ITEM_HEAL_BALL, ITEM_NET_BALL};
    if (item == ITEM_PARK_BALL) return ITEM_ULTRA_BALL;
    return item >= ITEM_FAST_BALL && item <= ITEM_BEAST_BALL ? animations[item - ITEM_FAST_BALL] : item;
}

int Cfru_StoredBall(Pokemon *mon)
{
    int ball = Pokemon_GetValue(mon, MON_DATA_UNUSED_114, NULL);
    return (ball >= ITEM_FAST_BALL && ball <= ITEM_BEAST_BALL) || ball == ITEM_PARK_BALL
        ? ball : Pokemon_GetValue(mon, MON_DATA_POKEBALL, NULL);
}
