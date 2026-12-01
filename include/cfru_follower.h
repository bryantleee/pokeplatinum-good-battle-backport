#ifndef POKEPLATINUM_CFRU_FOLLOWER_H
#define POKEPLATINUM_CFRU_FOLLOWER_H

#include <nitro/types.h>

#include "field/field_system_decl.h"
#include "struct_decls/map_object.h"
#include "struct_decls/map_object_manager.h"

#include "field_script_context.h"
#include "player_avatar.h"

#define CFRU_FOLLOWER_LOCAL_ID 0xec
#define CFRU_FOLLOWER_SCRIPT   2059

void CfruFollower_Sync(FieldSystem *field);
void CfruFollower_Recall(PlayerAvatar *avatar);
BOOL CfruFollower_IsObject(const MapObject *object);
MapObject *CfruFollower_Find(const MapObjectManager *manager);
int CfruFollower_Texture(int graphicsID);
int CfruFollower_Renderer(int graphicsID);
BOOL ScrCmd_CfruFollowerGreeting(ScriptContext *ctx);

#endif
