#ifndef SINNOH_POKEMON_CREATOR_H
#define SINNOH_POKEMON_CREATOR_H

/* Include the title's normal Nitro types before this header. Native u16 IDs
 * are only interpreted by the ROM that produced them. UTF-8 text buffers. */
enum CrCatalog {
    CR_SPECIES, CR_FORM, CR_ABILITY, CR_GENDER, CR_NATURE, CR_ITEM, CR_BALL,
    CR_MOVE, CR_PARTY, CR_LANGUAGE, CR_ORIGIN, CR_STATUS, CR_RIBBON
};
enum CrOutcome { CR_ADDED, CR_FULL_PARTY, CR_FULL_BOXES, CR_INVALID };
typedef struct CrMon {
    u16 species, form, item, ball, moves[4];
    u8 level, nature, ability, gender, shiny, friendship, gmax;
    u8 iv[6], ev[6], ppUps[4], pp[4]; /* HP, Atk, Def, Speed, SpAtk, SpDef; pp=255 fills to max */
    u16 tid, sid;
    u8 otGender, language, pokerus;
    char nickname[41], otName[33];
    /* Advanced pages. Origin/status/ribbon values are enumerated by CrValue.
     * HP=65535 means full, metLocation=65535 means the current map. Years are
     * 0..99 for 2000..2099; use native RTC today for initial met date. */
    u16 hp, metLocation, eggLocation;
    u8 status, markings, isEgg, fateful, origin, metLevel, metTerrain;
    u8 metYear, metMonth, metDay, eggYear, eggMonth, eggDay;
    u8 contest[6]; /* Cool, Beauty, Cute, Smart, Tough, Sheen */
    u8 ribbons[12]; /* compact ribbon ordinal from CrValue, not MON_DATA_* */

} CrMon;

/* Data backend implements these in each game. context is the native SaveData*.
 * Species/form changes use CrPrepareSpecies: change identity + reset identity-dependent
 * traits and moves. Keep level, OT, EVs, IVs, shiny, etc. CrDefaults starts a new draft.
 * Ability values are 0/1 normal slots, 2 hidden. Gender is 0 male/1 female/2 genderless.
 * CrCount/Value enumerate allowed native IDs for each field for the current draft.
 * For CR_PARTY value denotes a party slot, including eggs; for CR_MOVE include 0 (empty).
 * CrLabel writes UTF-8 with termination. CrAdd moves a chosen party member to free
 * storage only after explicit approval and only when party is full. Pass -1 normally. */
void CrDefaults(void *context, CrMon *mon);
void CrPrepareSpecies(void *context, CrMon *mon, int species, int form);
void CrLevelMoves(void *context, CrMon *mon);
void CrHeldItem(void *context, CrMon *mon, int item);
int CrCount(void *context, const CrMon *mon, int catalog);
int CrValue(void *context, const CrMon *mon, int catalog, int index);
void CrLabel(void *context, const CrMon *mon, int catalog, int value, char *dst, int cap);
int CrMaxPP(void *context, int move, int ups);
int CrMaxHP(void *context, const CrMon *mon);
int CrCanGmax(void *context, const CrMon *mon);
int CrAdd(void *context, const CrMon *mon, int depositSlot);

/* The game adapter paints native front art into 80x80 linear RGB555 pixels.
 * Transparent pixels have bit 15 clear. Other colors have bit 15 set. */
void CrPortrait(void *context, const CrMon *mon, u16 *pixels);

/* The shared user interface manages its own state within adapter-allocated memory.
 * Keys use standard Nintendo DS PAD masks (pressed/repeat, active high).
 * Draw writes 256x192 opaque RGB555 pixels into each display's writable bitmap.
 * The adapter may supply offscreen RAM or active VRAM. It calls draw once on open
 * and when CrUiInput returns 1. Return 2 closes, zero preserves the previous frame. */
unsigned CrUiSize(void);
void CrUiInit(void *state, void *context);
int CrUiInput(void *state, u32 keys, int stylusHeld, int x, int y);
void CrUiDraw(void *state, u16 *top, u16 *bottom);
#endif
