// Source task effects which operate on Platinum's BG palette, SPL billboards,
// or an ordinary native 80×80 Pokémon sprite allocated by the stock script.
typedef struct CfruPaletteCycle {
    BattleAnimSystem *system;
    SysTask *task;
    int tick;
} CfruPaletteCycle;

static void CfruCyclePalette(SysTask *task, void *data)
{
    CfruPaletteCycle *cycle = data;
    if (++cycle->tick < 4) {
        return;
    }
    cycle->tick = 0;
    u16 *palette = PaletteData_GetFadedBuffer(cycle->system->paletteData, PLTTBUF_MAIN_BG)
        + PLTT_DEST(BATTLE_BG_PALETTE_EFFECT);
    u16 last = palette[11];
    for (int i = 11; i > 1; i--) {
        palette[i] = palette[i - 1];
    }
    palette[1] = last;
}

static void CfruStopPaletteCycle(BattleAnimSystem *system)
{
    CfruPaletteCycle *cycle = system->cfruPaletteCycle;
    if (cycle) {
        SysTask_Done(cycle->task);
        Heap_Free(cycle);
        system->cfruPaletteCycle = NULL;
    }
}

// The GBA spotlight assigns the lower quarter of the screen to WIN1 and
// disables brightness there. Preserve other windows across the nested effect.
static void CfruSpotlightWindow(BattleAnimSystem *system, BOOL enable)
{
    u16 *saved = system->cfruSpotlightRegs;
    if (enable && !system->cfruSpotlightActive) {
        saved[0] = GX_GetVisibleWnd();
        saved[1] = reg_G2_WININ;
        saved[2] = reg_G2_WINOUT;
        saved[3] = reg_G2_WIN1H;
        saved[4] = reg_G2_WIN1V;
        saved[5] = reg_G2_BLDCNT;
        saved[6] = reg_G2_BLDALPHA;
        saved[7] = reg_G2_BLDY;
        system->cfruSpotlightActive = TRUE;
        int planes = GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2
            | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ;
        G2_SetWnd1InsidePlane(planes, FALSE);
        G2_SetWndOutsidePlane(planes, TRUE);
        G2_SetWnd1Position(system->isContest ? 162 : 0, system->isContest ? 0 : 144, 255, 192);
        GX_SetVisibleWnd(saved[0] | GX_WNDMASK_W1);
    } else if (!enable && system->cfruSpotlightActive) {
        reg_G2_WININ = saved[1];
        reg_G2_WINOUT = saved[2];
        reg_G2_WIN1H = saved[3];
        reg_G2_WIN1V = saved[4];
        reg_G2_BLDCNT = saved[5];
        reg_G2_BLDALPHA = saved[6];
        reg_G2_BLDY = saved[7];
        GX_SetVisibleWnd(saved[0]);
        system->cfruSpotlightActive = FALSE;
    }
}

typedef struct CfruVisualEffect {
    BattleAnimSystem *system;
    int kind, step, life, start, end;
    s16 x, y;
    u16 planes, blendControl, blendAlpha;
} CfruVisualEffect;

static void CfruVisualTick(SysTask *task, void *data)
{
    CfruVisualEffect *effect = data;
    BattleAnimSystem *system = effect->system;
    int t = ++effect->step;
    if (effect->kind == 1) {
        system->cfruObjAlpha = effect->start + (effect->end - effect->start) * t / effect->life;
        system->cfruObjAlphaActive = TRUE;
    } else if (effect->kind == 4) {
        int alpha = effect->start + (effect->end - effect->start) * t / effect->life;
        G2_SetBlendBrightness(effect->planes, alpha);
    } else if (effect->kind == 5) {
        static const s16 offsets[] = {120, 80, 40, 0};
        int stage = t < 57 ? t / 19 : 3;
        int progress = t - stage * 19;
        int hold = stage == 3 ? 51 : 1;
        int opacity = progress < 9 ? 13 - progress : progress <= 9 + hold ? 5 : 5 + progress - 9 - hold;
        if (opacity < 5) opacity = 5;
        if (opacity > 13) opacity = 13;
        int mirror = BattleAnimUtil_GetBattlerSide(system, system->context->defender) == BTLSCR_PLAYER ? -1 : 1;
        Bg_SetOffset(system->bgConfig, BATTLE_BG_EFFECT, BG_OFFSET_UPDATE_SET_X,
            effect->end + mirror * offsets[stage]);
        G2_SetBlendAlpha(GX_BLEND_PLANEMASK_BG3, GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1
            | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD, 3, opacity);
        if (t >= effect->life) {
            Bg_SetOffset(system->bgConfig, BATTLE_BG_EFFECT, BG_OFFSET_UPDATE_SET_X, effect->x);
            reg_G2_BLDCNT = effect->blendControl;
            reg_G2_BLDALPHA = effect->blendAlpha;
        }
    } else {
        ManagedSprite *sprite = system->pokemonSprites[0];
        if (sprite) {
            int x = (s16)effect->end * t / effect->life;
            int y = (s16)(effect->end >> 16) * t / effect->life;
            ManagedSprite_SetPositionXY(sprite, effect->x + x, effect->y + y);
            ManagedSprite_SetDrawFlag(sprite, t < effect->life);
            SpriteSystem_DrawSprites(system->pokemonSpriteManager);
        }
    }
    if (t >= effect->life) {
        BattleAnimSystem_EndAnimTask(system, task);
        Heap_Free(effect);
    }
}

static void BattleAnimScriptCmd_CfruVisual(BattleAnimSystem *system)
{
    int kind = system->scriptPtr[1];
    int start = system->scriptPtr[2];
    int end = system->scriptPtr[3];
    int life = system->scriptPtr[4];
    int tint = system->scriptPtr[5];
    system->scriptPtr += 6;
    if (kind == 3) {
        CfruSpotlightWindow(system, start);
        return;
    }
    if (kind == 0) {
        CfruStopPaletteCycle(system);
        if (start) {
            CfruPaletteCycle *cycle = Heap_Alloc(system->heapID, sizeof(*cycle));
            cycle->system = system;
            cycle->tick = 0;
            cycle->task = SysTask_Start(CfruCyclePalette, cycle, 1101);
            system->cfruPaletteCycle = cycle;
        }
        return;
    }
    CfruVisualEffect *effect = Heap_Alloc(system->heapID, sizeof(*effect));
    effect->system = system;
    effect->kind = kind;
    effect->step = 0;
    effect->life = life > 0 ? life : 1;
    effect->start = start;
    effect->end = end;
    if (kind == 1) {
        system->cfruObjAlpha = start;
        system->cfruObjAlphaActive = TRUE;
    } else if (kind == 4) {
        effect->planes = tint;
    } else if (kind == 5) {
        int defender = system->context->defender;
        BOOL player = BattleAnimUtil_GetBattlerSide(system, defender) == BTLSCR_PLAYER;
        effect->end = system->isContest ? -56 : player ? 14 : -155;
        if ((system->context->battleType & BATTLE_TYPE_DOUBLES) && (defender & 2)) {
            effect->end = player ? -20 : -115;
        }
        effect->x = Bg_GetXOffset(system->bgConfig, BATTLE_BG_EFFECT);
        effect->blendControl = reg_G2_BLDCNT;
        effect->blendAlpha = reg_G2_BLDALPHA;
    } else if (system->pokemonSprites[0]) {
        ManagedSprite *sprite = system->pokemonSprites[0];
        ManagedSprite_GetPositionXY(sprite, &effect->x, &effect->y);
        effect->x += (s16)start;
        effect->y += (s16)(start >> 16);
        ManagedSprite_SetDrawFlag(sprite, TRUE);
        int palette = ManagedSprite_GetExplicitPaletteOffset(sprite);
        PaletteData_Blend(system->paletteData, PLTTBUF_MAIN_OBJ, PLTT_DEST(palette),
            16, (tint >> 16) & 31, tint & 0x7fff);
    }
    BattleAnimSystem_StartAnimTask(system, CfruVisualTick, effect);
}
