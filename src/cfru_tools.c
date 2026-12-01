#ifdef CFRU
#include <nitro.h>
#include <string.h>
#include "constants/daycare.h"
#include "generated/genders.h"
#include "generated/trainers.h"
#include "field/field_system.h"
#include "battle/battle_context.h"
#include "battle/cfru/engine.h"
#include "battle_tower_save.h"
#include "cfru_field.h"
#include "cfru_creator.h"
#include "field_system.h"
#include "scrcmd.h"
#include "cfru_species.h"
#include "cfru_storage.h"
#include "cfru_tools.h"
#include "special_encounter.h"
#include "encounter.h"
#include "field_overworld_state.h"
#include "inlines.h"
#include "item_use_pokemon.h"
#include "map_header.h"
#include "narc.h"
#include "overlay005/field_menu.h"
#include "overlay007/shop_menu.h"
#include "pokedex.h"
#include "rtc.h"
#include "save_player.h"
#include "savedata/save_table.h"
#include "script_manager.h"
#include "res/text/bank/common_strings.h"
#include "res/text/bank/mining_museum.h"

static BOOL sChoosingBoxMon;
static u16 sChosenBox, sChosenSlot, sPendingRaid;
static u8 sPendingStars;

void Cfru_SetPendingRaid(u16 species, u8 stars)
{
    sPendingRaid = species;
    sPendingStars = stars;
}

u8 Cfru_TakePendingRaid(u16 species)
{
    u8 result = species == sPendingRaid ? sPendingStars : 0;
    sPendingStars = sPendingRaid = 0;
    return result;
}

static void Cfru_RestoreDefaultMoves(Pokemon *mon)
{
    LevelUpEntry moves[MAX_LEARNSET_ENTRIES + 1];
    int level = Pokemon_GetValue(mon, MON_DATA_LEVEL, NULL);
    Pokemon_LoadLevelUpMovesOf(Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL), Pokemon_GetForm(mon), moves);
    for (int i = 0; i < MAX_LEARNSET_ENTRIES && moves[i] != LEARNSET_SENTINEL_ENTRY; ++i) {
        if (LEARNSET_LEVEL(moves[i]) > level) break;
        u16 move = LEARNSET_MOVE(moves[i]);
        if (Pokemon_AddMove(mon, move) == LEARNSET_ALL_SLOTS_FILLED) Pokemon_ReplaceMove(mon, move);
    }
}

static void Cfru_GiveRaidEggMove(Pokemon *mon, int species, int rank)
{
    static const u8 odds[] = {0, 0, 10, 30, 50, 70, 70};
    if (rank < 1 || rank > 6 || LCRNG_Next() % 100 >= odds[rank]) return;
    u16 moves[MAX_EGG_MOVES];
    int count = Cfru_EggMoves(species, Pokemon_GetForm(mon), moves);
    if (count) {
        u16 move = moves[LCRNG_Next() % count];
        if (Pokemon_AddMove(mon, move) == LEARNSET_ALL_SLOTS_FILLED) Pokemon_ReplaceMove(mon, move);
    }
}

#include "cfru_mine.inc"
#include "cfru_facility.inc"
#include "cfru_totem.inc"
#include "cfru_raid.inc"
#include "cfru_field_commands.inc"

int Cfru_ActiveFacilityMode(void) { return sFormat; }
int Cfru_ActiveFacilityTier(void) { return Cfru_MineRule(); }

BOOL Cfru_ChoosingBoxMon(void) { return sChoosingBoxMon; }
void Cfru_ChooseBoxMon(u16 box, u16 slot) { sChosenBox = box; sChosenSlot = slot; }

static BOOL Cfru_FieldOptions(ScriptContext *ctx)
{
    u16 id = ScriptContext_GetVar(ctx);
    SaveData *save = ctx->fieldSystem->saveData;
    u8 *settings = SaveData_GetFieldOverworldState(save)->padding_9A;
#ifdef CFRU_FOLLOWERS
    if (id == 9) {
        *ScriptContext_GetVarPointer(ctx) = CfruField_FollowingEnabled(save);
        return FALSE;
    }
#endif
    u16 value = ScriptContext_GetVar(ctx);
    switch (id) {
    case 0: {
        PlayerAvatar *avatar = ctx->fieldSystem->playerAvatar;
        settings[1] = (settings[1] & 0xf0) | (value & 15);
        int gfx = Player_GetSpriteFromStateAndGender(PlayerAvatar_GetPlayerState(avatar), PlayerAvatar_GetGender(avatar));
        sub_02061AB4(PlayerAvatar_GetMapObject(avatar), gfx);
        break;
    }
    case 1: CfruField_SetOption(save, CFRU_TOOLS_FIRST, value); break;
    case 2: CfruField_SetOption(save, CFRU_DEX_STATS, value); break;
    case 3: CfruField_SetOption(save, CFRU_WILD_DOUBLES, value); break;
    case 4: {
        u16 spawn = SaveData_GetFieldOverworldState(save)->blackOutWarpId;
        settings[3] = spawn;
        settings[4] = spawn >> 8;
        CfruField_SetOption(save, CFRU_FIXED_BLACKOUT, value);
        break;
    }
    case 5: settings[2] = value <= 5 ? value : 0; break;
    case 6: CfruField_SetOption(save, CFRU_HIDE_HP_BARS, value); break;
    case 7: settings[1] = (settings[1] & 15) | (value << 4); break;
#ifdef CFRU_FOLLOWERS
    case 8: CfruField_SetFollowing(save, value); break;
#endif
    case 10: CfruField_SetOption(save, CFRU_TRAINER_SCALE, value); break;
    case 11: CfruField_SetOption(save, CFRU_WILD_SCALE, value); break;
    }
    return FALSE;
}

static BOOL Cfru_RegionalOptions(ScriptContext *ctx)
{
    static const struct { u16 species; u8 form, group, baseLabel, formLabel; } options[] = {
#define REGIONAL_FORM(species, form, group, hidden, baseText, formText) {species, form, group, baseText, formText},
#include "../res/cfru_data/regional.inc"
#undef REGIONAL_FORM
    };
    int mode = ScriptContext_GetVar(ctx);
    int slot = ScriptContext_GetVar(ctx);
    int selection = ScriptContext_GetVar(ctx);
    u16 *result = ScriptContext_GetVarPointer(ctx);
    *result = 0;
    Party *party = SaveData_GetParty(ctx->fieldSystem->saveData);
    if (slot >= Party_GetCurrentCount(party)) return FALSE;
    Pokemon *mon = Party_GetPokemonBySlotIndex(party, slot);
    int species = Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL);
    BOOL first = TRUE;
    for (int i = 0; i < NELEMS(options); ++i) {
        if (options[i].species != species || !options[i].group) continue;
        if (mode == 1) { *result = TRUE; break; }
        if (mode == 2 && (!selection || selection == options[i].form)) {
            Cfru_SetPartyForm(mon, species, selection);
            *result = TRUE;
            break;
        }
        if (mode == 3) {
            FieldMenuManager *menu = *(FieldMenuManager **)FieldSystem_GetScriptMemberPtr(ctx->fieldSystem, SCRIPT_MANAGER_FIELD_MENU_MANAGER);
            if (first) FieldMenuManager_AddListMenuEntry(menu, CommonStrings_Text_CfruForm0 + options[i].baseLabel, 255, 0);
            FieldMenuManager_AddListMenuEntry(menu, CommonStrings_Text_CfruForm0 + options[i].formLabel, 255, options[i].form);
            first = FALSE;
        }
    }
    return FALSE;
}

BOOL ScrCmd_CfruTools(ScriptContext *ctx)
{
    static const u16 fossils[] = {ITEM_OLD_AMBER, ITEM_HELIX_FOSSIL, ITEM_DOME_FOSSIL, ITEM_ROOT_FOSSIL,
        ITEM_CLAW_FOSSIL, ITEM_ARMOR_FOSSIL, ITEM_SKULL_FOSSIL, ITEM_COVER_FOSSIL, ITEM_PLUME_FOSSIL, ITEM_JAW_FOSSIL, ITEM_SAIL_FOSSIL};
    int operation = ScriptContext_ReadHalfWord(ctx);
    switch (operation) {
    case 0: {
        u16 stock[ITEM_TM100 - ITEM_KEY_STONE + 2];
        unsigned count = 0;
        for (u16 i = ITEM_KEY_STONE; i <= ITEM_TM100; ++i) stock[count++] = i == ITEM_CFRU_GRISEOUS_ORB ? ITEM_GRISEOUS_ORB : i;
        stock[count] = 0xffff;
        Shop_Start(ctx->task, ctx->fieldSystem, stock, MART_TYPE_NORMAL, FALSE);
        return TRUE;
    }
    case 1: return ScrCmd_CfruRadarTarget(ctx);
    case 2: return ScrCmd_CfruRaid(ctx);
    case 3: return ScrCmd_CfruFacilityBattle(ctx);
    case 4: return ScrCmd_CfruFacilityResult(ctx);
    case 5: {
        u16 choice = ScriptContext_GetVar(ctx);
        *ScriptContext_GetVarPointer(ctx) = Cfru_FuseParty(SaveData_GetParty(ctx->fieldSystem->saveData), choice);
        return FALSE;
    }
    case 6: return Cfru_FieldOptions(ctx);
    case 7: return ScrCmd_CfruRaidResult(ctx);
    case 8: return ScrCmd_CfruTotem(ctx);
    case 9: {
        int from = ScriptContext_GetVar(ctx);
        int to = ScriptContext_GetVar(ctx);
        *ScriptContext_GetVarPointer(ctx) = Cfru_SwapPartyItems(SaveData_GetParty(ctx->fieldSystem->saveData), from, to);
        return FALSE;
    }
    case 10: return ScrCmd_CfruBoxSelection(ctx);
    case 11: return Cfru_RegionalOptions(ctx);
    case 15: {
        FS_EXTERN_OVERLAY(journal_display);
        const ApplicationManagerTemplate editor = {
            PokemonCreator_Init, PokemonCreator_Main, PokemonCreator_Exit, FS_OVERLAY_ID(journal_display)
        };
        FieldSystem_StartChildProcess(ctx->fieldSystem, &editor, ctx->fieldSystem->saveData);
        ScriptContext_Pause(ctx, ScriptContext_WaitForApplicationExit);
        return TRUE;
    }
    case 13: {
        FieldMenuManager *menu = *(FieldMenuManager **)FieldSystem_GetScriptMemberPtr(ctx->fieldSystem, SCRIPT_MANAGER_FIELD_MENU_MANAGER);
        Bag *bag = SaveData_GetBag(ctx->fieldSystem->saveData);
        for (int i = 0; i < NELEMS(fossils); i++) {
            if (Bag_CanRemoveItem(bag, fossils[i], 1, HEAP_ID_FIELD2)) FieldMenuManager_AddListMenuEntry(menu, MiningMuseum_Text_Fossil0 + i, 255, i);
        }
        FieldMenuManager_AddListMenuEntry(menu, MiningMuseum_Text_FossilCancel, 255, 255);
        break;
    }
    case 14: {
        u16 slot = ScriptContext_GetVar(ctx);
        *ScriptContext_GetVarPointer(ctx) = slot < NELEMS(fossils) ? fossils[slot] : ITEM_NONE;
        break;
    }
    case 12: {
        u16 use = ScriptContext_GetVar(ctx);
        u16 *result = ScriptContext_GetVarPointer(ctx);
        SaveData *save = ctx->fieldSystem->saveData;
        Bag *bag = SaveData_GetBag(save);
        u16 item = SaveData_GetFieldOverworldState(save)->padding_9A[5];
        *result = ITEM_NONE;
        if (item != ITEM_REPEL && item != ITEM_SUPER_REPEL && item != ITEM_MAX_REPEL) break;
        if (use) {
            if (!Bag_TryRemoveItem(bag, item, 1, HEAP_ID_FIELD2)) break;
            *SpecialEncounter_GetRepelSteps(SaveData_GetSpecialEncounters(save)) = Item_LoadParam(item, ITEM_PARAM_EFFECT_PARAM, HEAP_ID_FIELD2);
        } else if (!Bag_CanRemoveItem(bag, item, 1, HEAP_ID_FIELD2)) break;
        *result = item;
        break;
    }
    }
    return FALSE;
}
#endif
