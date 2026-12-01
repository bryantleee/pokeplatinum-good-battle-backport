#ifndef POKEPLATINUM_CFRU_STORAGE_H
#define POKEPLATINUM_CFRU_STORAGE_H

#include "party.h"
#include "savedata.h"

BOOL CfruStorage_Read(SaveData *save, u8 *body, int slot, const SaveBlockFooter *footer, BOOL selected);
BOOL CfruStorage_Write(SaveData *save, int slot);
void CfruBag_InitSave(void *bag);
BOOL CfruBag_Read(SaveData *save, u8 *body, int slot, const SaveBlockFooter *footer, BOOL selected);
BOOL CfruBag_Write(SaveData *save, int slot);
void *Cfru_ExpandedPokedex(void);
int Cfru_FuseParty(Party *party, int choice);
BOOL Cfru_TransferBlocked(BoxPokemon *mon);
u16 Cfru_FacilityStreak(unsigned format, BOOL finish, BOOL win);
u16 Cfru_RadarTarget(void);
void Cfru_SetRadarTarget(u16 species);
u8 Cfru_RadarSearchLevel(u16 species, BOOL increment);
BOOL Cfru_ItemDescriptionSeen(u16 item, BOOL mark);
#endif
