#ifdef CFRU
#include "battle/cfru/engine.h"

#include <stddef.h>
#include "battle/message_defs.h"
#include "constants/battle/battle_controller.h"

#define CFRU_CHECK_PACKET(type, member, address) typedef char Check_##type##_##member[offsetof(type, member) == address ? 1 : -1]
CFRU_CHECK_PACKET(MonShowMessage, battleMonSpecies, 0x50);
CFRU_CHECK_PACKET(MonReturnMessage, battleMonSpecies, 8);
CFRU_CHECK_PACKET(FaintingSequenceMessage, monSpecies, 0xC);
CFRU_CHECK_PACKET(ToggleVanishMessage, species, 4);
CFRU_CHECK_PACKET(HealthBoxData, selectedPartySlot, 6);
CFRU_CHECK_PACKET(UpdatePartyMonMessage, curHP, 2);
extern const u32 gCfruBattleContextSize;
extern void *BattleSystem_GetBattleContext(void *system);
extern Party *BattleSystem_GetParty(void *system, int battler);
extern int BattleSystem_GetBattleType(void *system);
extern int Battler_Ability(void *ctx, int battler);

static CfruMegaState *State(u8 *ctx) {
    return (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
}

void Cfru_BeginIllusion(void *system, u8 *ctx, int battler, int slot) {
    CfruMegaState *state = State(ctx);
    CfruIllusion *view = &state->illusion[battler];
    view->species = 0;
    if (ctx[0x2D67 + battler*0xC0] != ABILITY_ILLUSION || Battler_Ability(ctx,battler) != ABILITY_ILLUSION ||
        ((battler & 1) && !(BattleSystem_GetBattleType(system) & BATTLE_TYPE_TRAINER))) return;
    Party *party = BattleSystem_GetParty(system,battler);
    for (int i = (int)Party_GetCount(party)-1; i > slot; i--) {
        Pokemon *mon = Party_GetMonByIndex(party,i);
        if (!GetMonData(mon,MON_DATA_HP,NULL) || GetMonData(mon,MON_DATA_IS_EGG,NULL)) continue;
        view->species = (u16)GetMonData(mon,MON_DATA_SPECIES,NULL);
        view->form = view->species == SPECIES_XERNEAS ? 0 : (u8)GetMonData(mon,MON_DATA_FORM,NULL);
        view->gender = GetMonGender(mon);
        view->shiny = MonIsShiny(mon);
        view->pid = GetMonData(mon,MON_DATA_PERSONALITY,NULL);
        view->slot = (u8)i;
        view->ball = (u8)GetMonData(mon,MON_DATA_POKEBALL,NULL);
        GetMonData(mon,MON_DATA_NICKNAME,ctx+0x2D76+battler*0xC0);
        return;
    }
}

BOOL Cfru_BreakIllusion(void *system, u8 *ctx, int battler) {
    CfruIllusion *view = &State(ctx)->illusion[battler];
    if (!view->species) return FALSE;
    view->species = 0;
    Party *party = BattleSystem_GetParty(system,battler);
    Pokemon *mon = Party_GetMonByIndex(party,ctx[0x219C+battler]);
    GetMonData(mon,MON_DATA_NICKNAME,ctx+0x2D76+battler*0xC0);
    Cfru_QueueAbilityPopup(ctx,battler,ABILITY_ILLUSION);
    return TRUE;
}

Pokemon *Cfru_PresentedMon(void *system, int battler, int slot) {
    Party *party=BattleSystem_GetParty(system,battler);
    u8 *ctx=BattleSystem_GetBattleContext(system);
    if (ctx && (u32)battler<4 && slot==ctx[0x219C+battler]) {
        const CfruIllusion *view=&State(ctx)->illusion[battler];
        if (view->species) slot=view->slot;
        else if (!*(u16 *)(ctx+0x2D40+battler*0xC0) &&
                 (!(battler&1) || (BattleSystem_GetBattleType(system)&BATTLE_TYPE_TRAINER)) &&
                 GetMonData(Party_GetMonByIndex(party,slot),MON_DATA_ABILITY,NULL)==ABILITY_ILLUSION) {
            // The lead announcement can be built before Diamond loads its BattleMon.
            for (int i=Party_GetCount(party)-1;i>slot;i--) {
                Pokemon *candidate=Party_GetMonByIndex(party,i);
                if (GetMonData(candidate,MON_DATA_HP,NULL) && !GetMonData(candidate,MON_DATA_IS_EGG,NULL)) return candidate;
            }
        }
    }
    return Party_GetMonByIndex(party,slot);
}

u32 Cfru_IllusionMessageBattler(u8 *ctx, int battler) {
    if ((u32)battler >= 4) return (u32)battler;
    CfruIllusion *view = &State(ctx)->illusion[battler];
    int displayedSlot = view->species ? view->slot : ctx[0x219C+battler];
    return (u32)(battler | (displayedSlot << 8));
}

// Several client commands contain four parallel arrays in this order.
static void UpdateSpriteList(CfruMegaState *state, u8 *list) {
    for (int i=0; i<4; i++) {
        const CfruIllusion *view = &state->illusion[i];
        if (!view->species) continue;
        ((u16 *)list)[i] = view->species;
        list[8+i] = view->gender;
        list[12+i] = view->shiny;
        list[16+i] = view->form;
        ((u32 *)(list+20))[i] = view->pid;
    }
}

void Cfru_IllusionPacket(void *system, int channel, int battler, u8 *packet) {
    if (channel != 1 || (unsigned)battler >= 4) return;
    u8 *ctx = BattleSystem_GetBattleContext(system);
    if (!ctx) return;
    CfruMegaState *state = State(ctx);
    const CfruIllusion *view = &state->illusion[battler];
    switch (packet[0]) {
    case BATTLE_COMMAND_PRINT_LEAD_MON_MESSAGE: // Both leads can be named in a single announcement.
        for (int i=0; i<4; ++i) if (state->illusion[i].species) packet[4+i] = state->illusion[i].slot;
        break;
    case BATTLE_COMMAND_SHOW_POKEMON: UpdateSpriteList(state,packet+0x50); break;
    case BATTLE_COMMAND_RETURN_POKEMON: UpdateSpriteList(state,packet+8); break;
    case BATTLE_COMMAND_PLAY_FAINTING_SEQUENCE: UpdateSpriteList(state,packet+0xC); break;
    case BATTLE_COMMAND_TOGGLE_VANISH: UpdateSpriteList(state,packet+4); break;
    case BATTLE_COMMAND_RESTORE_SPRITE: case BATTLE_COMMAND_REFRESH_SPRITE: UpdateSpriteList(state,packet+0x18); break;
    }
    if (!view->species) return;
    switch (packet[0]) {
    case BATTLE_COMMAND_SET_ENCOUNTER: case BATTLE_COMMAND_SHOW_ENCOUNTER: case BATTLE_COMMAND_SHOW_POKEMON:
        packet[1] = (u8)(view->gender | (view->shiny << 2) | (view->form << 3));
        *(u16 *)(packet+2) = view->species;
        *(u32 *)(packet+4) = view->pid;
        if (packet[0] != 2) *(u32 *)(packet+0x10) = view->ball;
        break;
    case BATTLE_COMMAND_SET_COMMAND_SELECTION: case BATTLE_COMMAND_PRINT_ATTACK_MESSAGE: case BATTLE_COMMAND_PRINT_RECALL_MESSAGE: case BATTLE_COMMAND_PRINT_SEND_OUT_MESSAGE:
        // Command prompt, attack announcement, recall and send-out.
        packet[1] = view->slot;
        break;
    case BATTLE_COMMAND_SLIDE_HEALTHBOX_IN:
        packet[6] = view->slot;
        packet[7] = (u8)((packet[7]&~0x60) | (view->gender<<5));
        break;
    case BATTLE_COMMAND_UPDATE_HP_GAUGE: packet[7] = view->gender; break;
    case BATTLE_COMMAND_PLAY_FAINTING_SEQUENCE:
        packet[1] = view->gender;
        *(u16 *)(packet+2) = view->species;
        *(u32 *)(packet+4) = view->pid;
        packet[8] = view->form;
        break;
    case BATTLE_COMMAND_CHANGE_WEATHER_FORM:
        packet[1] = view->form;
        *(u16 *)(packet+2) = view->species;
        packet[4] = view->gender;
        packet[5] = view->shiny;
        *(u32 *)(packet+8) = view->pid;
        break;
    }
}
#endif
