#include "constants/charcode.h"
#include "math_util.h"
#include "savedata/save_table.h"

#define EXTRA_BOXES (MAX_PC_BOXES - RETAIL_PC_BOXES)
#define EXTENSION_MAGIC 0x58425050 /* PPBX */
#define EXTENSION_TAG 0xA7
#define BOX_AT(pc, i) ((i) < RETAIL_PC_BOXES ? (pc)->boxMons[i] : sExtra.boxes[(i) - RETAIL_PC_BOXES])
#define NAME_AT(pc, i) ((i) < RETAIL_PC_BOXES ? (pc)->names[i] : sExtra.names[(i) - RETAIL_PC_BOXES])
#define WALLPAPER_AT(pc, i) (*((i) < RETAIL_PC_BOXES ? &(pc)->wallpapers[i] : &sExtra.wallpapers[(i) - RETAIL_PC_BOXES]))

struct FusionRecord {
    u32 personality, trainerId;
    u16 hostSpecies;
    u8 originalAbility, form;
    Pokemon partner;
};

/* Sector 48 in each 64-sector slot follows Platinum's extra save tables. */
static struct {
    u32 magic, version, epoch, generation;
    BoxPokemon boxes[EXTRA_BOXES][MAX_MONS_PER_BOX];
    u16 names[EXTRA_BOXES][PC_BOX_NAME_BUFFER_LEN];
    u8 wallpapers[EXTRA_BOXES];
    struct {
        u32 flags[4][13];
        u8 languages[412];
    } pokedex;
    struct FusionRecord fusions[3];
    u16 streaks[10];
    u16 radarTarget;
    u8 searches[914];
    u8 descriptions[128];
    u16 checksum;
} sExtra;
typedef char ExtensionMustFitReservedSectors[sizeof(sExtra) <= 0x8000 ? 1 : -1];

static void CfruStorage_Init(void)
{
    BoxPokemon empty;
    MI_CpuClearFast(&sExtra, sizeof(sExtra));
    BoxPokemon_Init(&empty);
    for (int i = 0; i < EXTRA_BOXES; i++) {
        int number = RETAIL_PC_BOXES + i + 1;
        u16 *name = sExtra.names[i];
        name[0] = CHAR_B;
        name[1] = CHAR_O;
        name[2] = CHAR_X;
        name[3] = CHAR_SPACE;
        name[4] = CHAR_0 + number / 10;
        name[5] = CHAR_0 + number % 10;
        name[6] = CHAR_EOS;
        sExtra.wallpapers[i] = (number - 1) % MAX_DEFAULT_WALLPAPERS;
        for (int j = 0; j < MAX_MONS_PER_BOX; j++) {
            sExtra.boxes[i][j] = empty;
        }
    }
}

static u16 CfruStorage_Checksum(void)
{
    return CalcCRC16Checksum(&sExtra, (u8 *)&sExtra.checksum - (u8 *)&sExtra);
}

BOOL CfruStorage_Read(SaveData *save, u8 *body, int slot, const SaveBlockFooter *footer, BOOL selected)
{
    PCBoxes *pc = (PCBoxes *)(body + save->pageInfo[SAVE_TABLE_ENTRY_PC_BOXES].location);
    if (pc->extensionTag != EXTENSION_TAG) {
        if (selected) {
            CfruStorage_Init();
            save->fullSaveRequired = TRUE;
        }
        return pc->currentBoxID < RETAIL_PC_BOXES;
    }
    if (pc->currentBoxID >= MAX_PC_BOXES || !SaveData_CardLoad(0x30000u + 0x40000u * slot, &sExtra, sizeof(sExtra))) {
        return FALSE;
    }
    return sExtra.magic == EXTENSION_MAGIC && sExtra.version == 1 && sExtra.epoch == footer->saveCounter
        && sExtra.generation == footer->blockCounter && sExtra.checksum == CfruStorage_Checksum();
}

BOOL CfruStorage_Write(SaveData *save, int slot)
{
    sExtra.magic = EXTENSION_MAGIC;
    sExtra.version = 1;
    sExtra.epoch = save->globalCounter;
    sExtra.generation = save->blockCounters[SAVE_BLOCK_ID_BOXES];
    sExtra.checksum = CfruStorage_Checksum();
    if (!SaveData_CardSave(0x30000u + 0x40000u * slot, &sExtra, sizeof(sExtra))) {
        return FALSE;
    }
    SaveData_GetPCBoxes(save)->extensionTag = EXTENSION_TAG;
    return TRUE;
}

void *Cfru_ExpandedPokedex(void)
{
    return &sExtra.pokedex;
}

u16 Cfru_FacilityStreak(unsigned format, BOOL finish, BOOL win)
{
    if (format < 1 || format > NELEMS(sExtra.streaks)) return 0;
    u16 *streak = &sExtra.streaks[format - 1];
    if (finish) {
        if (!win) *streak = 0;
        else if (*streak < 9999) ++*streak;
        SaveData_SetFullSaveRequired();
    }
    return *streak;
}

u16 Cfru_RadarTarget(void) { return sExtra.radarTarget; }
void Cfru_SetRadarTarget(u16 species)
{
    sExtra.radarTarget = species;
    SaveData_SetFullSaveRequired();
}

u8 Cfru_RadarSearchLevel(u16 species, BOOL increment)
{
    if (!species || species >= NELEMS(sExtra.searches)) return 0;
    if (increment && sExtra.searches[species] < 255) {
        ++sExtra.searches[species];
        SaveData_SetFullSaveRequired();
    }
    return sExtra.searches[species];
}

BOOL Cfru_ItemDescriptionSeen(u16 item, BOOL mark)
{
    if (!item || item >= sizeof(sExtra.descriptions) * 8) return TRUE;
    u8 *entry = &sExtra.descriptions[item >> 3];
    u8 bit = 1 << (item & 7);
    BOOL seen = (*entry & bit) != 0;
    if (mark && !seen) {
        *entry |= bit;
        SaveData_SetFullSaveRequired();
    }
    return seen;
}

BOOL Cfru_IsBoundFusion(u32 pid, u32 ot, u16 species) {
    for (int i = 0; i < NELEMS(sExtra.fusions); ++i) {
        struct FusionRecord *record = &sExtra.fusions[i];
        if (record->hostSpecies && record->hostSpecies == species &&
            record->personality == pid && record->trainerId == ot) return TRUE;
    }
    return FALSE;
}

BOOL Cfru_TransferBlocked(BoxPokemon *mon) {
    if (!mon) return FALSE;
    int species = (int)BoxPokemon_GetValue(mon,MON_DATA_SPECIES_OR_EGG,NULL);
    if (species != SPECIES_NECROZMA && species != SPECIES_KYUREM && species != SPECIES_CALYREX)
        return FALSE;
    int form = (int)BoxPokemon_GetValue(mon,MON_DATA_FORM,NULL);
    return form == 1 || form == 2 || Cfru_IsBoundFusion(mon->personality,BoxPokemon_GetValue(mon,MON_DATA_OT_ID,NULL),(u16)species);
}

int Cfru_FuseParty(Party *party, int choice) {
    static const u16 pairs[][3] = {
        {SPECIES_NECROZMA, SPECIES_SOLGALEO, SPECIES_LUNALA},
        {SPECIES_KYUREM, SPECIES_RESHIRAM, SPECIES_ZEKROM},
        {SPECIES_CALYREX, SPECIES_GLASTRIER, SPECIES_SPECTRIER}
    };
    if (choice < 0 || choice >= 6) return 3;
    int host = choice / 2;
    u8 form = (u8)(1 + choice % 2);
    struct FusionRecord *record = &sExtra.fusions[host];
    if (record->hostSpecies && record->form != form) return 6;
    int partnerSlot = -1;
    Pokemon *primary = NULL;
    for (int i = 0; i < Party_GetCurrentCount(party); ++i) {
        Pokemon *mon = Party_GetPokemonBySlotIndex(party, i);
        if (Pokemon_GetValue(mon, MON_DATA_IS_EGG, NULL)) continue;
        int species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
        if (species == pairs[host][form] && partnerSlot < 0) partnerSlot = i;
        if (species != pairs[host][0] || primary) continue;
        if (record->hostSpecies) {
            if (record->personality != Pokemon_GetValue(mon, MON_DATA_PERSONALITY, NULL) || record->trainerId != Pokemon_GetValue(mon, MON_DATA_OT_ID, NULL)) continue;
        } else if (Pokemon_GetValue(mon, MON_DATA_FORM, NULL)) continue;
        primary = mon;
    }
    if (!primary) return record->hostSpecies ? 5 : 3;
    if (record->hostSpecies) {
        if (!Party_AddPokemon(party, &record->partner)) return 4;
        form = 0;
        Pokemon_SetValue(primary, MON_DATA_FORM, &form);
        Pokemon_SetValue(primary, MON_DATA_ABILITY, &record->originalAbility);
        Pokemon_CalcStats(primary);
        MI_CpuClearFast(record, sizeof(*record));
        SaveData_SetFullSaveRequired();
        return 2;
    }
    if (partnerSlot < 0) return 3;
    record->partner = *Party_GetPokemonBySlotIndex(party, partnerSlot);
    record->personality = primary->box.personality;
    record->trainerId = Pokemon_GetValue(primary, MON_DATA_OT_ID, NULL);
    record->hostSpecies = pairs[host][0];
    record->form = form;
    record->originalAbility = (u8)Pokemon_GetValue(primary, MON_DATA_ABILITY, NULL);
    Pokemon_SetValue(primary, MON_DATA_FORM, &form);
    u8 ability = SpeciesData_GetFormValue(pairs[host][0], form, SPECIES_DATA_ABILITY_1);
    Pokemon_SetValue(primary, MON_DATA_ABILITY, &ability);
    Pokemon_CalcStats(primary);
    Party_RemovePokemonBySlotIndex(party, partnerSlot);
    SaveData_SetFullSaveRequired();
    return 1;
}
