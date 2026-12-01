#ifdef CFRU
#include "cfru_field_graphics.h"

#include <stdlib.h>

#include "generated/movement_types.h"
#include "generated/object_events_gfx.h"
#include "generated/trainers.h"

#include "field/field_system.h"

#include "cfru_field.h"
#include "map_header.h"
#include "map_object.h"
#include "rtc.h"
#include "system_flags.h"
#include "system_vars.h"
#include "vars_flags.h"

#define TRAVEL_PARTNER_OBJECT 0xed
#define TOOLS_SCRIPT          2058

BOOL CfruVisual_IsTravelPartner(const MapObject *object)
{
    return object && MapObject_GetLocalID(object) == TRAVEL_PARTNER_OBJECT && MapObject_GetScript(object) == TOOLS_SCRIPT;
}

static int ChosenPartner(FieldSystem *field)
{
    int choice = CfruField_Partner(field->saveData);
    if (!choice || choice > 5 || !field->playerAvatar || !field->location) {
        return 0;
    }
    enum MapHeaderID map = field->location->mapHeaderID;
    int state = PlayerAvatar_GetPlayerState(field->playerAvatar);
    VarsFlags *flags = SaveData_GetVarsFlags(field->saveData);
    if ((state != PLAYER_AVATAR_WALKING && state != PLAYER_AVATAR_CYCLING)
        || MapHeader_IsAmitySquare(map) || MapHeader_IsUnionRoom(map) || MapHeader_IsPokemonCenter2F(map)
        || (map >= MAP_HEADER_DISTORTION_WORLD_1F && map <= MAP_HEADER_DISTORTION_WORLD_TURNBACK_CAVE_ROOM)
        || SystemFlag_CheckSafariGameActive(flags) || SystemFlag_CheckInPalPark(flags)) {
        return 0;
    }
    // A cutscene may create its partner before setting the save flag.
    if (field->mapObjMan) {
        int index = 0;
        MapObject *object;
        while (MapObjectMan_FindObjectWithStatus(field->mapObjMan, &object, &index, MAP_OBJ_STATUS_0)) {
            if (MapObject_GetMovementType(object) == MOVEMENT_TYPE_FOLLOW_PLAYER
                && !CfruVisual_IsTravelPartner(object) && MapObject_GetScript(object) != 2059) {
                return 0;
            }
        }
    }
    return choice;
}

int CfruVisual_TravelTrainer(FieldSystem *field)
{
    VarsFlags *flags = SaveData_GetVarsFlags(field->saveData);
    if (SystemFlag_CheckHasPartner(flags)) {
        return SystemVars_GetPartnerTrainerID(flags);
    }
    int choice = ChosenPartner(field);
    return choice ? TRAINER_CHERYL_ETERNA_FOREST + choice - 1 : 0;
}

void CfruVisual_SyncPartner(FieldSystem *field)
{
    if (!field->mapObjMan || !field->playerAvatar || !field->location) {
        return;
    }
    int choice = SystemFlag_CheckHasPartner(SaveData_GetVarsFlags(field->saveData)) ? 0 : ChosenPartner(field);
    MapObject *object = MapObjMan_LocalMapObjByIndex(field->mapObjMan, TRAVEL_PARTNER_OBJECT);
    if (object && !CfruVisual_IsTravelPartner(object)) {
        return;
    }
    int gfx = OBJ_EVENT_GFX_CHERYL + choice - 1;
    if (object && (!choice || MapObject_GetGraphicsID(object) != gfx || MapObject_GetMapHeaderID(object) != field->location->mapHeaderID)) {
        MapObject_Delete(object);
        object = NULL;
    }
    if (choice && !object) {
        PlayerAvatar *avatar = field->playerAvatar;
        int x = PlayerAvatar_GetXPos(avatar), z = PlayerAvatar_GetZPos(avatar);
        int px = PlayerAvatar_XPosPrev(avatar), pz = PlayerAvatar_ZPosPrev(avatar);
        ObjectEvent event = { 0 };
        event.localID = TRAVEL_PARTNER_OBJECT;
        event.graphicsID = gfx;
        event.movementType = MOVEMENT_TYPE_FOLLOW_PLAYER;
        event.script = TOOLS_SCRIPT;
        event.dir = PlayerAvatar_GetFacingDir(avatar);
        event.x = x;
        event.z = z;
        if (abs(px - x) + abs(pz - z) == 1) {
            event.x = px;
            event.z = pz;
        }
        event.y = MapObject_GetPosY(PlayerAvatar_GetMapObject(avatar));
        MapObjectMan_AddMapObjectFromHeader(field->mapObjMan, &event, field->location->mapHeaderID);
    }
}

static GXRgb SeasonalColor(GXRgb color, int season)
{
    static const u8 channels[4][3] = { { 30, 33, 30 }, { 34, 33, 29 }, { 35, 30, 26 }, { 29, 31, 36 } };
    GXRgb result = 0;
    for (int i = 0; i < 3; ++i) {
        u32 value = (((color >> (5 * i)) & 31) * channels[season][i] + 16) / 32;
        result |= (value > 31 ? 31 : value) << (5 * i);
    }
    return result;
}

void CfruVisual_SetSeason(AreaLightManager *manager, FieldSystem *field)
{
    if (!MapHeader_IsOutdoors(field->location->mapHeaderID)) {
        return;
    }
    RTCDate date;
    GetCurrentDate(&date);
    if (date.month < 1 || date.month > 12) {
        return;
    }
    int season = (date.month - 1) % 4;
    for (u32 i = 0; i < manager->templateCount; ++i) {
        AreaLightTemplate *frame = &manager->templates[i];
        for (int light = 0; light < GX_LIGHTS_COUNT; ++light) {
            if (frame->validLightsMask & (1 << light)) {
                frame->lightColors[light] = SeasonalColor(frame->lightColors[light], season);
            }
        }
        frame->diffuseReflectColor = SeasonalColor(frame->diffuseReflectColor, season);
        frame->ambientReflectColor = SeasonalColor(frame->ambientReflectColor, season);
        frame->specularReflectColor = SeasonalColor(frame->specularReflectColor, season);
        frame->emissionColor = SeasonalColor(frame->emissionColor, season);
    }
    AreaLightTemplate_ApplyToModelAttributes(&manager->templates[manager->activeTemplateIndex], manager->areaModelAttrs);
}
#endif
