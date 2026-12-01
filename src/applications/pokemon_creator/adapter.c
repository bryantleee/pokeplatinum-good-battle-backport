#ifdef CFRU
#include <nitro.h>

#include "cfru_creator.h"
#include "character_sprite.h"
#include "gx_layers.h"
#include "heap.h"
#include "pokemon.h"
#include "pokemon_sprite.h"
#include "system.h"

#include "../../../backport/creator/creator.h"

#define SCREEN_PIXELS (256 * 192)

typedef struct CreatorApp {
    void *editor;
    GXDispSelect oldDisplay;
    volatile BOOL ready;
    u16 screen[2][SCREEN_PIXELS];
} CreatorApp;

static void DrawEditor(CreatorApp *app)
{
    // Never copy a half-drawn frame to the visible screens.
    app->ready = FALSE;
    CrUiDraw(app->editor, app->screen[0], app->screen[1]);
    DC_FlushRange(app->screen, sizeof(app->screen));
    app->ready = TRUE;
}

static void PresentEditor(void *data)
{
    CreatorApp *app = data;
    if (app->ready) {
        GX_LoadBG2Scr(app->screen[0], 0, sizeof(app->screen[0]));
        GXS_LoadBG2Scr(app->screen[1], 0, sizeof(app->screen[1]));
        app->ready = FALSE;
    }
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

BOOL PokemonCreator_Init(ApplicationManager *manager, int *state)
{
    static const GXBanks banks = {
        GX_VRAM_BG_128_A, GX_VRAM_BGEXTPLTT_NONE,
        GX_VRAM_SUB_BG_128_C, GX_VRAM_SUB_BGEXTPLTT_NONE,
        GX_VRAM_OBJ_NONE, GX_VRAM_OBJEXTPLTT_NONE,
        GX_VRAM_SUB_OBJ_NONE, GX_VRAM_SUB_OBJEXTPLTT_NONE,
        GX_VRAM_TEX_NONE, GX_VRAM_TEXPLTT_NONE
    };
    MtxFx22 identity;
    SetVBlankCallback(NULL, NULL);
    DisableHBlank();
    GXLayers_DisableEngineALayers();
    GXLayers_DisableEngineBLayers();
    Heap_Create(HEAP_ID_APPLICATION, HEAP_ID_JOURNAL, 0x60000);
    CreatorApp *app = ApplicationManager_NewData(manager, sizeof(CreatorApp), HEAP_ID_JOURNAL);
    app->ready = FALSE;
    app->oldDisplay = GX_GetDispSelect();
    app->editor = Heap_Alloc(HEAP_ID_JOURNAL, CrUiSize());
    CrUiInit(app->editor, ApplicationManager_Args(manager));

    GXLayers_SetBanks(&banks);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_5);
    G2_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x00000);
    G2S_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x00000);
    MTX_Identity22(&identity);
    G2_SetBG2Affine(&identity, 0, 0, 0, 0);
    G2S_SetBG2Affine(&identity, 0, 0, 0, 0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetMasterBrightness(0);
    GXS_SetMasterBrightness(0);
    DrawEditor(app);
    PresentEditor(app);
    GXLayers_EngineAToggleLayers(GX_PLANEMASK_BG2, TRUE);
    GXLayers_EngineBToggleLayers(GX_PLANEMASK_BG2, TRUE);
    GXLayers_TurnBothDispOn();
    SetVBlankCallback(PresentEditor, app);
    return TRUE;
}

BOOL PokemonCreator_Main(ApplicationManager *manager, int *state)
{
    CreatorApp *app = ApplicationManager_Data(manager);
    u32 keys = gSystem.pressedKeys | (gSystem.pressedKeysRepeatable & (PAD_KEY_UP | PAD_KEY_DOWN | PAD_KEY_LEFT | PAD_KEY_RIGHT));
    int result = CrUiInput(app->editor, keys, gSystem.touchPressed, gSystem.touchX, gSystem.touchY);
    if (result == 1) {
        DrawEditor(app);
    }
    return result == 2;
}

BOOL PokemonCreator_Exit(ApplicationManager *manager, int *state)
{
    CreatorApp *app = ApplicationManager_Data(manager);
    SetVBlankCallback(NULL, NULL);
    GXLayers_DisableEngineALayers();
    GXLayers_DisableEngineBLayers();
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GX_SetDispSelect(app->oldDisplay);
    Heap_Free(app->editor);
    ApplicationManager_FreeData(manager);
    Heap_Destroy(HEAP_ID_JOURNAL);
    return TRUE;
}

void CrPortrait(void *context, const CrMon *mon, u16 *pixels)
{
    PokemonSpriteTemplate sprite;
    BuildPokemonSpriteTemplate(&sprite, mon->species, mon->gender, FACE_FRONT, mon->shiny, mon->form, 0);
    u8 *tiles = Heap_Alloc(HEAP_ID_JOURNAL, 10 * 10 * 32);
    CharacterSprite_LoadTiledData(sprite.narcID, sprite.character, HEAP_ID_JOURNAL, 0, 0, 10, 10, tiles);
    u16 *palette = CharacterSprite_LoadPalette(sprite.narcID, sprite.palette, HEAP_ID_JOURNAL);
    for (int y = 0; y < 80; y++) {
        for (int x = 0; x < 80; x++) {
            int tile = (y / 8) * 10 + (x / 8);
            int pair = tiles[tile * 32 + (y % 8) * 4 + (x % 8) / 2];
            int ink = (pair >> (4 * (x & 1))) & 15;
            pixels[y * 80 + x] = ink ? 0x8000 | palette[ink] : 0;
        }
    }
    Heap_Free(palette);
    Heap_Free(tiles);
}
#endif
