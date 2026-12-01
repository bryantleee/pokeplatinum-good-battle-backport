#ifdef CFRU_FOLLOWERS
#include "cfru_follower.h"

#include <stdlib.h>

#include "constants/cfru_data.h"
#include "generated/genders.h"
#include "generated/movement_types.h"
#include "generated/object_events_gfx.h"
#include "generated/species.h"

#include "field/field_system.h"

#include "cfru_field.h"
#include "inlines.h"
#include "map_header.h"
#include "map_object.h"
#include "math_util.h"
#include "party.h"
#include "pokemon.h"
#include "script_manager.h"
#include "string_template.h"
#include "system_flags.h"
#include "vars_flags.h"

#define FOLLOWER_GFX_BASE      0x4000
#define FIRST_FOLLOWER_TEXTURE 470

typedef struct {
    u16 species;
    u8 form;
    u8 female;
    u16 variant;
} FollowerArt;

static const FollowerArt sArt[] = {
#include "../backport/followers/forms.inc"
};

static u32 ArtKey(u32 species, u32 form, u32 female)
{
    return (species << 8) | (form << 1) | female;
}

static int FindArt(int species, int form, BOOL female)
{
    u32 key = ArtKey(species, form, female);
    int lo = 0;
    int hi = NELEMS(sArt);

    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        const FollowerArt *art = &sArt[mid];
        u32 entry = ArtKey(art->species, art->form, art->female);
        if (entry == key) {
            return art->variant;
        }
        if (entry < key) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return -1;
}

int CfruFollower_Texture(int graphicsID)
{
    unsigned int index = (unsigned int)graphicsID - FOLLOWER_GFX_BASE;
    return index < 2 * NELEMS(sArt) ? FIRST_FOLLOWER_TEXTURE + index : 0;
}

int CfruFollower_Renderer(int graphicsID)
{
    return CfruFollower_Texture(graphicsID) ? OBJ_EVENT_GFX_PIKACHU : graphicsID;
}

static int GetGraphicsID(Pokemon *mon)
{
    static struct {
        int species, form, gfx;
        u32 trainer, personality;
    } cache;
    BOOL decrypt = Pokemon_EnterDecryptionContext(mon);
    int species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
    int form = Pokemon_GetValue(mon, MON_DATA_FORM, NULL);
    u32 personality = Pokemon_GetValue(mon, MON_DATA_PERSONALITY, NULL);
    u32 trainer = Pokemon_GetValue(mon, MON_DATA_OT_ID, NULL);

    if (cache.species != species || cache.form != form || cache.trainer != trainer || cache.personality != personality) {
        BOOL female = Pokemon_GetGender(mon) == GENDER_FEMALE;
        int art = FindArt(species, form, female);
        if (art < 0 && female) {
            art = FindArt(species, form, FALSE);
        }
        if (art < 0 && form != 0) {
            art = FindArt(species, 0, female);
            if (art < 0 && female) {
                art = FindArt(species, 0, FALSE);
            }
        }
        cache.gfx = art < 0 ? 0 : FOLLOWER_GFX_BASE + 2 * art + Pokemon_IsPersonalityShiny(trainer, personality);
        cache.species = species;
        cache.form = form;
        cache.trainer = trainer;
        cache.personality = personality;
    }
    Pokemon_ExitDecryptionContext(mon, decrypt);
    return cache.gfx;
}

#ifdef CFRU_EXTRA_ENHANCED
static Pokemon *LeadPokemon(SaveData *save, int *graphicsID)
#else
static Pokemon *LeadPokemon(SaveData *save)
#endif
{
    Party *party = SaveData_GetParty(save);
    for (int i = 0; i < Party_GetCurrentCount(party); i++) {
        Pokemon *mon = Party_GetPokemonBySlotIndex(party, i);
        BOOL decrypt = Pokemon_EnterDecryptionContext(mon);
        BOOL eligible = Pokemon_GetValue(mon, MON_DATA_HP, NULL)
            && Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL)
            && !Pokemon_GetValue(mon, MON_DATA_IS_EGG, NULL);
#ifdef CFRU_EXTRA_ENHANCED
        if (eligible && graphicsID) {
            // The lead's party and box data are already decrypted for the eligibility check.
            *graphicsID = GetGraphicsID(mon);
        }
#endif
        Pokemon_ExitDecryptionContext(mon, decrypt);
        if (eligible) {
            return mon;
        }
    }
    return NULL;
}

BOOL CfruFollower_IsObject(const MapObject *object)
{
    return object && MapObject_GetLocalID(object) == CFRU_FOLLOWER_LOCAL_ID && MapObject_GetScript(object) == CFRU_FOLLOWER_SCRIPT;
}

MapObject *CfruFollower_Find(const MapObjectManager *manager)
{
    MapObject *object = MapObjMan_LocalMapObjByIndex(manager, CFRU_FOLLOWER_LOCAL_ID);
    return CfruFollower_IsObject(object) ? object : NULL;
}

void CfruFollower_Recall(PlayerAvatar *avatar)
{
    MapObject *player = PlayerAvatar_GetMapObject(avatar);
    if (player != NULL) {
        MapObject *object = CfruFollower_Find(MapObject_MapObjectManager(player));
        if (object != NULL) {
            MapObject_Delete(object);
        }
    }
}

static BOOL AllowsFollower(FieldSystem *field)
{
    enum MapHeaderID map = field->location->mapHeaderID;
    VarsFlags *flags = SaveData_GetVarsFlags(field->saveData);
    if (!CfruField_FollowingEnabled(field->saveData) || CfruField_Partner(field->saveData) || PlayerAvatar_GetPlayerState(field->playerAvatar) != PLAYER_AVATAR_WALKING
        || SystemFlag_CheckHasPartner(flags) || SystemFlag_CheckSafariGameActive(flags) || SystemFlag_CheckInPalPark(flags)
        || MapHeader_IsUnionRoom(map) || MapHeader_IsPokemonCenter2F(map) || MapHeader_IsAmitySquare(map)) {
        return FALSE;
    }

    if (map == MAP_HEADER_UNDERGROUND || map == MAP_HEADER_GLOBAL_TERMINAL_1F || map == MAP_HEADER_GLOBAL_TERMINAL_2F || map == MAP_HEADER_GLOBAL_TERMINAL_3F
        || map == MAP_HEADER_CONTEST_HALL_STAGE_ONGOING_CONTEST || map == MAP_HEADER_CONTEST_HALL_STAGE_NO_CONTEST
        || (map >= MAP_HEADER_BATTLE_TOWER_ELEVATOR && map <= MAP_HEADER_COMMUNICATION_CLUB_COLOSSEUM_4P)
        || (map >= MAP_HEADER_BATTLE_FACTORY && map <= MAP_HEADER_BATTLE_ARCADE) || map == MAP_HEADER_BATTLE_TOWER_BATTLE_SALON
        || (map >= MAP_HEADER_DISTORTION_WORLD_1F && map <= MAP_HEADER_DISTORTION_WORLD_TURNBACK_CAVE_ROOM)
        || map == MAP_HEADER_WIFI_PLAZA_ENTRANCE || map == MAP_HEADER_POKEMON_LEAGUE_HALL_OF_FAME) {
        return FALSE;
    }
    // Story scripts can add their companion before setting the persistent partner flag.
    return MapObjMan_GetLocalMapObjByMovementType(field->mapObjMan, MOVEMENT_TYPE_FOLLOW_PLAYER) == NULL;
}

void CfruFollower_Sync(FieldSystem *field)
{
    if (!field->mapObjMan || !field->location || !field->playerAvatar) {
        return;
    }
    MapObject *object = CfruFollower_Find(field->mapObjMan);
#ifdef CFRU_EXTRA_ENHANCED
    int gfx = 0;
    if (AllowsFollower(field)) {
        LeadPokemon(field->saveData, &gfx);
    }
#else
    Pokemon *lead = AllowsFollower(field) ? LeadPokemon(field->saveData) : NULL;
    int gfx = lead ? GetGraphicsID(lead) : 0;
#endif
    PlayerAvatar *avatar = field->playerAvatar;
    int x = PlayerAvatar_GetXPos(avatar);
    int z = PlayerAvatar_GetZPos(avatar);

    if (object && (MapObject_GetGraphicsID(object) != gfx || MapObject_GetMapHeaderID(object) != field->location->mapHeaderID
                      || abs(MapObject_GetX(object) - x) + abs(MapObject_GetZ(object) - z) > 3)) {
        MapObject_Delete(object);
        object = NULL;
    }
    if (gfx && !object && MapObjMan_LocalMapObjByIndex(field->mapObjMan, CFRU_FOLLOWER_LOCAL_ID) == NULL) {
        int prevX = PlayerAvatar_XPosPrev(avatar);
        int prevZ = PlayerAvatar_ZPosPrev(avatar);
        ObjectEvent event = { 0 };
        event.localID = CFRU_FOLLOWER_LOCAL_ID;
        event.graphicsID = gfx;
        event.script = CFRU_FOLLOWER_SCRIPT;
        event.movementType = MOVEMENT_TYPE_FOLLOW_PLAYER;
        event.dir = PlayerAvatar_GetFacingDir(avatar);
        event.movementRangeX = event.movementRangeZ = -1;
        event.x = x;
        event.z = z;
        if (abs(prevX - x) + abs(prevZ - z) == 1) {
            event.x = prevX;
            event.z = prevZ;
        }
        event.y = MapObject_GetPosY(PlayerAvatar_GetMapObject(avatar));
        object = MapObjectMan_AddMapObjectFromHeader(field->mapObjMan, &event, field->location->mapHeaderID);
        if (object != NULL) {
            MapObject_SetStatusFlagOn(object, MAP_OBJ_STATUS_18);
        }
    }
}

BOOL ScrCmd_CfruFollowerGreeting(ScriptContext *ctx)
{
    u16 *species = ScriptContext_GetVarPointer(ctx);
    u16 *mood = ScriptContext_GetVarPointer(ctx);
#ifdef CFRU_EXTRA_ENHANCED
    Pokemon *mon = LeadPokemon(ctx->fieldSystem->saveData, NULL);
#else
    Pokemon *mon = LeadPokemon(ctx->fieldSystem->saveData);
#endif
    *species = SPECIES_NONE;
    *mood = 0;
    if (mon) {
        StringTemplate **template = FieldSystem_GetScriptMemberPtr(ctx->fieldSystem, SCRIPT_MANAGER_STR_TEMPLATE);
        StringTemplate_SetNickname(*template, 0, Pokemon_GetBoxPokemon(mon));
        *species = Pokemon_GetValue(mon, MON_DATA_SPECIES, NULL);
        if (Pokemon_GetValue(mon, MON_DATA_STATUS, NULL)) {
            *mood = 0;
        } else if (4 * Pokemon_GetValue(mon, MON_DATA_HP, NULL) <= Pokemon_GetValue(mon, MON_DATA_MAX_HP, NULL)) {
            *mood = 1;
        } else if (Pokemon_GetValue(mon, MON_DATA_FRIENDSHIP, NULL) >= 200) {
            *mood = 2;
        } else {
            *mood = 3 + LCRNG_Next() % 3;
        }
    }
    return FALSE;
}
#endif
