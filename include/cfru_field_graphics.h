#ifndef POKEPLATINUM_CFRU_FIELD_GRAPHICS_H
#define POKEPLATINUM_CFRU_FIELD_GRAPHICS_H

#include "field/field_system_decl.h"
#include "overlay005/area_light.h"
#include "struct_decls/map_object.h"

int CfruVisual_TravelTrainer(FieldSystem *field);
BOOL CfruVisual_IsTravelPartner(const MapObject *object);
void CfruVisual_SyncPartner(FieldSystem *field);
void CfruVisual_SetSeason(AreaLightManager *manager, FieldSystem *field);

#endif
