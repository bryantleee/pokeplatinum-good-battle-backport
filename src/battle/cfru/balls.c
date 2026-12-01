#ifdef CFRU
#include "battle/cfru/engine.h"
#include "battle/cfru/battle.h"
#include "battle/battle_lib.h"
#include "battle/battle_system.h"
#include "pokedex.h"
int Cfru_CriticalCaptureThreshold(unsigned caught, unsigned rate, BOOL charm) {
    if (caught <= 30) return 0;
    unsigned tier = caught <= 150 ? 1 : caught <= 300 ? 2 : caught <= 450 ? 3 : caught <= 600 ? 4 : 5;
    if (rate > 255) rate = 255;
    return (int)(rate * tier * (charm ? 2 : 1) / 12);
}

int Cfru_CaptureChecks(void *system, void *ctx, unsigned rate) {
    if (!rate || Cfru_RaidCatchBlocked(ctx)) return 4;
    unsigned caught = Pokedex_CountCaught_National(BattleSystem_GetPokedex(system));
    if (caught <= 30) return 4;
    BOOL charm = Bag_HasItem(BattleSystem_GetBag(system), ITEM_CATCHING_CHARM, 1, HEAP_ID_5);
    return (LCRandom() & 255) < Cfru_CriticalCaptureThreshold(caught, rate, charm) ? 2 : 4;
}

int Cfru_BallCatchRate(void *context, void *system, int multiplier, int *rate) {
    u8 *ctx = context;
    int item = *(int *)(ctx + 0x128);
    int attacker = *(int *)(ctx + 0x64), target = *(int *)(ctx + 0x6c);
    u8 *mon = ctx + 0x2d40 + 0xc0 * target;
    int species = *(u16 *)mon;
    u32 turn = *(u32 *)(ctx + 0x150);
    switch (item) {
    case ITEM_PARK_BALL:
        // Even at full HP the rate is 255 * 4 / 3, above Diamond's guaranteed catch threshold.
        *rate = 255;
        return 40;
    case ITEM_QUICK_BALL: return turn == 0 ? 50 : 10;
    case ITEM_TIMER_BALL: return turn >= 10 ? 40 : 10 + 3 * turn;
    case ITEM_NET_BALL: case ITEM_REPEAT_BALL: return multiplier == 30 ? 35 : multiplier;
    case ITEM_FAST_BALL: return SpeciesData_GetSpeciesValue(species, SPECIES_DATA_BASE_SPEED) >= 100 ? 40 : 10;
    case ITEM_LEVEL_BALL: {
        int lead = BattleMon_Get(context, attacker, 43, NULL);
        int wild = BattleMon_Get(context, target, 43, NULL);
        return lead <= wild ? 10 : lead >= 4*wild ? 80 : lead >= 2*wild ? 40 : 20;
    }
    case ITEM_LURE_BALL: return BattleSystem_GetTerrain(system) == TERRAIN_WATER ? 40 : 10;
    case ITEM_HEAVY_BALL: {
        int weight = *(int *)(mon + 0x20);
        if (weight < 1000) *rate -= 20;
        else if (weight >= 3000) *rate += 30;
        else if (weight >= 2000) *rate += 20;
        if (*rate < 1) *rate = 1;
        if (*rate > 255) *rate = 255;
        return 10;
    }
    case ITEM_LOVE_BALL: {
        int gender = BattleMon_Get(context, attacker, 29, NULL);
        int other = BattleMon_Get(context, target, 29, NULL);
        return species == *(u16 *)(ctx + 0x2d40 + 0xc0 * attacker) && gender < 2 && other < 2 && gender != other ? 80 : 10;
    }
    case ITEM_MOON_BALL:
        if ((species >= SPECIES_NIDORAN_F && species <= SPECIES_NIDOKING) ||
            species == SPECIES_CLEFFA || species == SPECIES_CLEFAIRY || species == SPECIES_CLEFABLE ||
            species == SPECIES_IGGLYBUFF || species == SPECIES_JIGGLYPUFF || species == SPECIES_WIGGLYTUFF ||
            species == SPECIES_SKITTY || species == SPECIES_DELCATTY ||
            species == SPECIES_MUNNA || species == SPECIES_MUSHARNA) return 40;
        return 10;
    case ITEM_SPORT_BALL: return 15;
    case ITEM_DREAM_BALL: return (*(u32 *)(mon + 0x6c) & 7) || mon[0x27] == 213 ? 40 : 10;
    case ITEM_BEAST_BALL:
        return (species >= SPECIES_NIHILEGO && species <= SPECIES_GUZZLORD) ||
               (species >= SPECIES_POIPOLE && species <= SPECIES_BLACEPHALON) ? 50 : 1;
    default: return multiplier;
    }
}
#endif
