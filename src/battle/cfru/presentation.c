#ifdef CFRU
#include "battle/cfru/engine.h"
#include "battle/battle_system.h"
#include "battle/battle_context.h"
#include "battle/cfru/display.h"
#include "battle/healthbox.h"
#include "sprite_system.h"
#include "palette.h"
#include "narc.h"
#include "bg_window.h"
#include "font.h"
#include "text.h"
#include "message.h"
#include "generated/text_banks.h"
#include "generated/trainers.h"
typedef struct {
    u16 palette[16];
    u8 runs[1];
} TerrainLandscape;

void Cfru_RenderTerrain(BattleSystem *battleSys, BOOL force)
{
    BattleContext *ctx = BattleSystem_GetBattleContext(battleSys);
    u8 *original = BattleSystem_GetBgTileSnapshot(battleSys);
    u16 *palette = BattleSystem_GetBgPaletteSnapshot(battleSys);
    BgConfig *bg = BattleSystem_GetBgConfig(battleSys);
    if (!ctx || !original || !palette || !bg || !Bg_GetTilemapBuffer(bg, BG_LAYER_MAIN_3)) return;
    int kind = 0;
    switch (Cfru_TerrainMoveRule(ctx, 0, TYPE_NONE)) {
    case TYPE_ELECTRIC: kind = 1; break;
    case TYPE_GRASS: kind = 2; break;
    case TYPE_FAIRY: kind = 3; break;
    case TYPE_PSYCHIC: kind = 4; break;
    }
    if (ctx->cfruMoveState.renderedTerrain == kind && (!force || !kind)) return;
    TerrainLandscape *landscape = NULL;
    if (kind) {
        landscape = NARC_AllocAtEndAndReadWholeMemberByIndexPair(NARC_INDEX_BATTLE__GRAPHIC__PL_BATT_BG, 341 + kind, HEAP_ID_BATTLE);
        if (!landscape) return;
        const u8 *run = landscape->runs;
        // The GX transfer uses DMA, which cannot read the ARM9 DTCM stack.
        static u32 tiles[256] __attribute__((aligned(32)));
        u8 *pixels = (u8 *)tiles;
        int remaining = 0;
        u8 color = 0;
        for (unsigned base = 0; base < 0x10000; base += sizeof(tiles)) {
            for (unsigned i = 0; i < sizeof(tiles); i++) {
                if (!remaining) {
                    remaining = *run++ + 1;
                    color = *run++;
                }
                u8 native = original[base + i];
                pixels[i] = (native >> 4) == 7 ? native : color;
                remaining--;
            }
            Bg_LoadTiles(bg, BG_LAYER_MAIN_3, tiles, sizeof(tiles), base / 64);
        }
        palette = landscape->palette;
    } else {
        Bg_LoadTiles(bg, BG_LAYER_MAIN_3, original, 0x10000, 0);
        palette += 16;
    }
    PaletteData_LoadBuffer(BattleSystem_GetPaletteData(battleSys), palette, PLTTBUF_MAIN_BG, 16, 32);
    Bg_LoadPalette(BG_LAYER_MAIN_0, palette, 32, 32);
    if (landscape) Heap_Free(landscape);
    ctx->cfruMoveState.renderedTerrain = kind;
}

static void SetAnimationBars(BattleSystem *battleSys, CfruMoveState *state, BOOL hide)
{
    for (int i = 0; i < BattleSystem_GetMaxBattlers(battleSys); i++) {
        if (!BattleSystem_GetBattlerData(battleSys, i)) continue;
        HealthBox *box = BattleSystem_GetHealthBox(battleSys, i);
        ManagedSprite *parts[] = { box->mainSprite, box->arrowSprite };
        for (int j = 0; j < NELEMS(parts); j++) {
            ManagedSprite *part = parts[j];
            if (!part || !part->sprite) continue;
            u8 bit = 1 << (2 * i + j);
            if (hide && ManagedSprite_GetDrawFlag(part)) {
                state->hiddenHudSprites |= bit;
                ManagedSprite_SetDrawFlag(part, FALSE);
            } else if (!hide && box->curHP > 0 && (state->hiddenHudSprites & bit)) {
                ManagedSprite_SetDrawFlag(part, TRUE);
            }
        }
    }
}

void Cfru_RestoreAnimationBars(BattleSystem *battleSys, void *animation)
{
    BattleContext *ctx = BattleSystem_GetBattleContext(battleSys);
    if (!ctx) return;
    CfruMoveState *state = &ctx->cfruMoveState;
    if (!state->hpBarAnimation || (animation && state->hpBarAnimation != animation)) return;
    SetAnimationBars(battleSys, state, FALSE);
    state->hiddenHudSprites = 0;
    state->hpBarAnimation = NULL;
}

void Cfru_HideAnimationBars(BattleSystem *battleSys, void *animation)
{
    BattleContext *ctx = BattleSystem_GetBattleContext(battleSys);
    if (!ctx || ctx->cfruMoveState.hpBarAnimation == animation) return;
    Cfru_RestoreAnimationBars(battleSys, NULL);
    ctx->cfruMoveState.hpBarAnimation = animation;
    SetAnimationBars(battleSys, &ctx->cfruMoveState, TRUE);
}

static CfruAbilityPopup *Popup(void *ctx) {
    CfruMegaState *state = (CfruMegaState *)((u8 *)ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
    return &state->abilityPopup;
}

void Cfru_QueueScriptAbility(void *context, int archive, int script) {
    if (archive != NARC_BATTLE_SKILL_SUB_SEQ) return;
    const u8 *ctx = context;
    int battler;
    switch (script) {
    case 177: case 183: case 184: case 185: case 186: case 187:
    case 190: case 194: case 195: case 196: case 197: case 252:
        battler = *(const int *)(ctx + 0x118);
        break;
    case 178: case 179: case 181: case 182: case 188: case 189: case 193:
        battler = *(const int *)(ctx + 0x6C);
        break;
    default: return;
    }
    if ((unsigned)battler < 4) {
        Cfru_QueueAbilityPopup(context, battler, ctx[0x2D67 + 0xC0 * battler]);
    }
}

void Cfru_QueueAbilityPopup(void *context, int battler, int ability) {
    if ((unsigned)battler >= 4 || !ability) return;
    const u8 *mon = (const u8 *)context + 0x2D40 + 0xC0 * battler;
    u16 species = *(u16 *)mon;
    if (!species) return;
    int message = Cfru_BattleAbilityName(context,battler,ability);
    CfruAbilityPopup *popup = Popup(context);
    if ((popup->frames || popup->cooldown) && popup->active.battler == battler
        && popup->active.species == species && popup->active.ability == message) return;
    for (int i = 0; i < popup->count; ++i) {
        if (popup->entries[i].battler == battler && popup->entries[i].ability == message) return;
    }
    if (popup->count == NELEMS(popup->entries)) return;
    CfruAbilityNotice *entry = &popup->entries[popup->count++];
    entry->battler = (u8)battler;
    entry->ability = (u16)message;
    entry->species = species;
    MI_CpuCopy16(mon + 0x36, entry->name, sizeof(entry->name));
    entry->name[10] = 0xFFFF;
}

int Cfru_BattleAbilityName(void *context, int battler, int ability) {
    if ((unsigned)battler < 4) {
        const u8 *mon = (const u8 *)context + 0x2D40 + 0xC0 * battler;
        if (mon[0x27] == ability) return Cfru_RawBattleAbility(context,battler);
    }
    return ability;
}

static void CopyBackground(CfruAbilityPopup *popup, BgConfig *bg, BOOL restore) {
    u16 *tilemap = Bg_GetTilemapBuffer(bg, 1);
    for (int row = 0; row < 4; ++row) {
        u16 *map = tilemap + (popup->y + row) * 32 + popup->x;
        u16 *saved = &popup->background[16 * row];
        if (restore) MI_CpuCopy16(saved, map, 2 * popup->width);
        else MI_CpuCopy16(map, saved, 2 * popup->width);
    }
    if (restore) Bg_ScheduleTilemapTransfer(bg, 1);
}

void Cfru_UpdateAbilityPopup(void *system, void *context) {
    CfruAbilityPopup *popup = Popup(context);
    if (popup->cooldown) --popup->cooldown;
    if (!popup->frames && !popup->count) return;
    BgConfig *bg = BattleSystem_GetBgConfig(system);
    if (!bg || !Bg_GetTilemapBuffer(bg, 1)) return;
    if (popup->frames && --popup->frames) return;
    if (popup->width) {
        CopyBackground(popup, bg, TRUE);
        popup->width = 0;
        popup->cooldown = 100;
    }
    if (!popup->count || *(int *)((u8 *)context + 8) >= 41) return;
    popup->active = popup->entries[0];
    for (int i = 1; i < popup->count; ++i) popup->entries[i-1] = popup->entries[i];
    --popup->count;

    Window *chat = BattleSystem_GetWindow(system, 0);
    if (!chat || !Window_IsInUse(chat)) return;
    String *name = String_Init(12, HEAP_ID_5);
    String_CopyNumChars(name, popup->active.name, 11);
    if (!String_Length(name) || !popup->active.name[0]) {
        String_Free(name);
        name = MessageBank_GetNewStringFromNARC(NARC_INDEX_MSGDATA__PL_MSG,TEXT_BANK_SPECIES_NAME,popup->active.species,HEAP_ID_BATTLE);
    }
    String *ability = MessageBank_GetNewStringFromNARC(NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_ABILITY_NAMES, popup->active.ability, HEAP_ID_5);
    int nameWidth = (int)Font_CalcStringWidth(0, name, 0);
    int abilityWidth = (int)Font_CalcStringWidth(0, ability, 0);
    int width = ((nameWidth > abilityWidth ? nameWidth : abilityWidth) + 19) / 8;
    if (width > 16) width = 16;
    if (width < 8) width = 8;
    popup->width = (u8)width;
    popup->x = (u8)((popup->active.battler & 1) ? 0 : 32 - width);
    popup->y = (u8)((popup->active.battler & 1) ? 8 : 7);
    CopyBackground(popup, bg, FALSE);

    // BG1 tiles 31–138 hold the retail dialogue. The panel uses the following
    // 64 tiles and the same fixed font palette. The transient Window owns only
    // the CPU pixel buffer; the VRAM tiles remain until the tilemap is restored.
    Window panel;
    Window_Init(&panel);
    Window_Add(bg, &panel, 1, popup->x, popup->y, (u8)width, 4, chat->palette, 139);
    Window_FillTilemap(&panel, 1);
    Window_FillRectWithColor(&panel, 15, 1, 1, (u16)(width * 8 - 2), 29);
    Window_FillRectWithColor(&panel, 2, 1, 30, (u16)(width * 8 - 2), 1);
    Text_AddPrinterWithParamsAndColor(&panel, 0, name, 5, 0, TEXT_SPEED_NO_TRANSFER, TEXT_COLOR(3, 2, 15), NULL);
    Text_AddPrinterWithParamsAndColor(&panel, 0, ability, 5, 14, TEXT_SPEED_NO_TRANSFER, TEXT_COLOR(1, 2, 15), NULL);
    Window_CopyToVRAM(&panel);
    Window_Remove(&panel);
    String_Free(ability);
    String_Free(name);
    popup->frames = 72;
}
// The controller transports the trainer-message key in one byte. Retail uses
// small keys for trainer dialogue and 100/101 for win/loss messages.
enum { SLIDE_KEY = 192, FIRST_SLIDE_MESSAGE = 3000 };

static int FirstLossLine(int trainer, BOOL tower) {
    static const struct { u16 trainer; u8 line; } speech[] = {
        {TRAINER_LEADER_ROARK, 0}, {TRAINER_LEADER_GARDENIA, 1},
        {TRAINER_LEADER_MAYLENE, 2}, {TRAINER_LEADER_WAKE, 3},
        {TRAINER_LEADER_FANTINA, 4}, {TRAINER_LEADER_BYRON, 5},
        {TRAINER_LEADER_CANDICE, 6}, {TRAINER_LEADER_VOLKNER, 7},
        {TRAINER_ELITE_FOUR_AARON, 8}, {TRAINER_ELITE_FOUR_BERTHA, 9},
        {TRAINER_ELITE_FOUR_FLINT, 10}, {TRAINER_ELITE_FOUR_LUCIAN, 11},
        {TRAINER_CHAMPION_CYNTHIA, 12}, {TRAINER_GALACTIC_BOSS_CYRUS_GALACTIC_HQ, 13},
        {TRAINER_GALACTIC_BOSS_CYRUS_DISTORTION_WORLD, 13}
    };
    if (tower) return 14;
    for (int i = 0; i < NELEMS(speech); ++i)
        if (speech[i].trainer == trainer) return speech[i].line;
    return -1;
}

BOOL Cfru_TrainerSlide(void *system, u8 *ctx, int battler, BOOL dynamax) {
    int type = BattleSystem_GetBattleType(system);
    if (!(type & BATTLE_TYPE_TRAINER) || (type & (BATTLE_TYPE_LINK | BATTLE_TYPE_2vs2 | BATTLE_TYPE_TAG))
        || !(battler & 1) || (unsigned)battler >= 4) return FALSE;
    CfruMegaState *state = (CfruMegaState *)(ctx + gCfruBattleContextSize - sizeof(CfruMegaState));
    int flag = dynamax ? 2 : 1;
    if (state->trainerSlides & flag) return FALSE;
    int trainer = Battler_GetTrainerID(system, battler);
    int line;
    if (dynamax) {
        line = trainer == TRAINER_CHAMPION_CYNTHIA ? 16 : 15;
    } else {
        line = FirstLossLine(trainer, (type & BATTLE_TYPE_FRONTIER) != 0);
        if (line < 0) return FALSE;
        Party *party = BattleSystem_GetParty(system, battler);
        int count = Party_GetCount(party), alive = 0;
        for (int i = 0; i < count; ++i) {
            if (i == ctx[0x219C + battler]) continue;
            Pokemon *mon = Party_GetMonByIndex(party, i);
            if (GetMonData(mon, MON_DATA_HP, NULL)) ++alive;
        }
        if (!alive || alive != count - 1) return FALSE;
    }
    state->trainerSlides |= (u8)flag;
    *(int *)(ctx + 0x130) = SLIDE_KEY + line;
    return TRUE;
}

void Cfru_ReadSlideMessage(int key, String *dest)
{
    MessageBank_GetStringFromNARC(NARC_INDEX_MSGDATA__PL_MSG, TEXT_BANK_BATTLE_STRINGS, FIRST_SLIDE_MESSAGE + key - SLIDE_KEY, HEAP_ID_BATTLE, dest);
}
#endif
