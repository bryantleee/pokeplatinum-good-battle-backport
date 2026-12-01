#ifndef POKEPLATINUM_CFRU_TOOLS_H
#define POKEPLATINUM_CFRU_TOOLS_H
#include "field_script_context.h"
#include "field_battle_data_transfer.h"
#include "bag.h"
#include "party.h"
int Cfru_StockMegaStones(u16 *stock, int count, int capacity, const Party *party, Bag *bag);
int Cfru_SwapPartyItems(Party *party, int from, int to);
void Cfru_StartWildPair(FieldTask *task, u16 boss, u8 bossLevel, u16 ally, u8 allyLevel, int *result);
void Cfru_PrepareFacilityTeams(FieldBattleDTO *dto);
void Cfru_ConfigureRaidPokemon(Pokemon *mon);
BOOL Cfru_ChoosingBoxMon(void);
void Cfru_ChooseBoxMon(u16 box, u16 slot);
BOOL ScrCmd_CfruTools(ScriptContext *ctx);
#endif
