#include "constants/charcode.h"
#include "graphics.h"
#include "heap.h"
#include "item.h"
#include "cfru_storage.h"
#include "cfru_field_item.h"
#include "res/text/bank/common_strings.h"

enum { ICON_BG = 3, ICON_FIRST_TILE = 551, ICON_X = 2, ICON_Y = 13 };
static struct {
    BgConfig *bg;
    int paletteSlot;
    u16 tiles[16];
    u16 palette[16];
    u32 pixels[128];
} sIcon;
static u16 sFormattedItem[2];

void Cfru_BufferFieldItem(u32 slot, u16 item) {
    if (slot < NELEMS(sFormattedItem)) sFormattedItem[slot] = item;
}

void Cfru_CloseFieldItem(FieldSystem *field) {
    if (!sIcon.bg) return;
    if (sIcon.bg == field->bgConfig) {
        u16 *map = Bg_GetTilemapBuffer(sIcon.bg, ICON_BG);
        for (int row = 0; row < 4; ++row)
            MI_CpuCopy16(&sIcon.tiles[row * 4], &map[(ICON_Y + row) * 32 + ICON_X], 8);
        Bg_LoadTiles(sIcon.bg, ICON_BG, sIcon.pixels, sizeof(sIcon.pixels), ICON_FIRST_TILE);
        Bg_LoadPalette(BG_LAYER_MAIN_0, sIcon.palette, 32, (u16)(sIcon.paletteSlot * 32));
        Bg_CopyTilemapBufferToVRAM(sIcon.bg, ICON_BG);
    }
    sIcon.bg = NULL;
}

static u16 ObtainedItem(u16 bank, unsigned message) {
    if (bank != TEXT_BANK_COMMON_STRINGS) return 0;
    switch (message) {
    case CommonStrings_Text_ObtainedItem: return sFormattedItem[0];
    case CommonStrings_Text_ObtainedKeyItem: case CommonStrings_Text_00029: case CommonStrings_Text_PutItemInPocket: case CommonStrings_Text_PutItemInPocket_ArrowPrompt: return sFormattedItem[1];
    case CommonStrings_Text_Cfru210: return ITEM_RARE_CANDY;
    case CommonStrings_Text_Cfru287: return sFormattedItem[0];
    default: return 0;
    }
}

void Cfru_AppendFieldItemDescription(String *text, const MessageLoader *bank, unsigned message) {
    u16 item = ObtainedItem(bank->bankID, message);
    if (!item || Cfru_ItemDescriptionSeen(item, FALSE)) return;
    String *desc = String_Init(256, HEAP_ID_FIELD2);
    if (!desc) return;
    Item_LoadDescription(desc, item, HEAP_ID_FIELD2);
    if (desc->size && text->size + desc->size + 1 < text->maxSize) {
        const u16 waitAndClear = 0x25bc;
        int line = 0;
        String_AppendChar(text, waitAndClear);
        for (unsigned i = 0; i < desc->size; ++i) {
            u16 glyph = desc->data[i];
            if (glyph == CHAR_CR && (++line % 2) == 0) glyph = waitAndClear;
            String_AppendChar(text, glyph);
        }
        Cfru_ItemDescriptionSeen(item, TRUE);
    }
    String_Free(desc);
}

static int AvailablePalette(const BgConfig *config) {
    // Dialogue frames and text reserve the high slots, even before the next page is drawn.
    u16 used = 0xfc01;
    for (int layer = 0; layer < 4; ++layer) {
        const Background *bg = &config->bgs[layer];
        const u16 *tiles = bg->tilemapBuffer;
        if (!tiles || bg->type != BG_TYPE_STATIC || bg->colorMode != BG_COLOR_MODE_4BPP) continue;
        for (unsigned i = 0; i < bg->bufferSize / sizeof(*tiles); ++i) used |= 1 << (tiles[i] >> 12);
    }
    for (int slot = 9; slot >= 1; --slot) if (!(used & (1 << slot))) return slot;
    return -1;
}

void Cfru_ShowFieldItem(ScriptContext *ctx, u16 bank, u16 message) {
    FieldSystem *field = ctx->fieldSystem;
    Cfru_CloseFieldItem(field);
    u16 item = ObtainedItem(bank, message);
    if (!item) return;
    int slot = AvailablePalette(field->bgConfig);
    if (slot < 0) return;
    NNSG2dCharacterData *graphic = NULL;
    NNSG2dPaletteData *palette = NULL;
    void *chars = Graphics_GetCharData(NARC_INDEX_ITEMTOOL__ITEMDATA__ITEM_ICON,
        Item_FileID(item, 1), FALSE, &graphic, HEAP_ID_FIELD2);
    void *colors = Graphics_GetPlttData(NARC_INDEX_ITEMTOOL__ITEMDATA__ITEM_ICON,
        Item_FileID(item, 2), &palette, HEAP_ID_FIELD2);
    if (chars && graphic && graphic->szByte >= 512 && colors && palette && palette->szByte >= 32) {
        sIcon.bg = field->bgConfig;
        sIcon.paletteSlot = slot;
        MI_CpuCopy16((u8 *)Bg_GetCharPtr(ICON_BG) + ICON_FIRST_TILE * 32, sIcon.pixels, sizeof(sIcon.pixels));
        MI_CpuCopy16((const u8 *)HW_BG_PLTT + slot * 32, sIcon.palette, 32);
        u16 *map = Bg_GetTilemapBuffer(sIcon.bg, ICON_BG);
        for (int row = 0; row < 4; ++row) {
            u16 *line = &map[(ICON_Y + row) * 32 + ICON_X];
            MI_CpuCopy16(line, &sIcon.tiles[row * 4], 8);
            for (int col = 0; col < 4; ++col)
                line[col] = (u16)((slot << 12) | (ICON_FIRST_TILE + row * 4 + col));
        }
        Bg_LoadTiles(sIcon.bg, ICON_BG, graphic->pRawData, 512, ICON_FIRST_TILE);
        Bg_LoadPalette(BG_LAYER_MAIN_0, palette->pRawData, 32, (u16)(slot * 32));
        Bg_CopyTilemapBufferToVRAM(sIcon.bg, ICON_BG);
    }
    if (colors) Heap_Free(colors);
    if (chars) Heap_Free(chars);
}
