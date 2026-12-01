#ifdef CFRU
#include "battle/cfru/engine.h"

/* All damage, AI and UI checks read this overlay-local table of type triples. */
extern u8 gCfruTypeChart[][3];

extern const u32 gCfruBattleContextSize;
extern void Cfru_LoadScript(u8 *ctx,int bank,int script);

BOOL Cfru_FrontierWelcome(void *system,u8 *ctx) {
#pragma unused(system)
    CfruMegaState *state=(CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
    unsigned msg=0;
    switch (Cfru_FacilityMode()) {
    case FACILITY_SANDS:
        if (!state->facilityWelcome) msg=1380;
        break;
    case FACILITY_MINE:
        if (!state->facilityWelcome) {
            int rule=Cfru_MineRule();
            msg=rule<MINE_BENJAMIN ? 1381+rule : 1501+rule-MINE_BENJAMIN;
        }
        break;
    case FACILITY_CIRCUS: {
        u32 pending=Cfru_CircusFlags() & ~state->announcedCircus;
        for (int i=0;pending && i<32;i++) if (pending & (1u<<i)) {
            state->announcedCircus |= 1u<<i;
            msg=1386+i;
            break;
        }
        break;
    }
    }
    if (!msg) return FALSE;
    state->facilityWelcome=TRUE;
    Cfru_LoadScript(ctx,1,341);
    *(u32 *)(ctx+0x2704)=msg; // first command is PrintMessage; substitute its message argument.
    *(u32 *)(ctx+0xC)=*(u32 *)(ctx+8);
    *(u32 *)(ctx+8)=21;
    return TRUE;
}

extern Party *BattleSystem_GetParty(void *system,int battler);
extern void BattleController_EmitShowPartyMenu(void *system,u8 *ctx,int battler,int forced,int partyMode,int slot);
void Cfru_SandsReplacement(void *system,u8 *ctx,int battler,int forced,int partyMode,int slot) {
    if (!(battler&1) && Cfru_FacilityMode()==FACILITY_SANDS) {
        Party *team=BattleSystem_GetParty(system,battler);
        int best=-1, bestHP=-1;
        for (int i=0;i<Party_GetCount(team);i++) {
            Pokemon *mon=Party_GetMonByIndex(team,i);
            int hp=(int)GetMonData(mon,MON_DATA_HP,NULL);
            if (!hp || GetMonData(mon,MON_DATA_IS_EGG,NULL) || i==ctx[0x219C+battler]) continue;
            if (hp>bestHP) { best=i; bestHP=hp; }
        }
        if (best>=0) {
            ctx[0x2300+0x100*battler]=(u8)(best+1);
            return;
        }
    }
    BattleController_EmitShowPartyMenu(system,ctx,battler,forced,partyMode,slot);
}

extern u32 BattleSystem_CheckInvalidMoves(void *system,void *ctx,int battler,u32 mask,u32 checks);
extern BOOL Battler_CanPickCommand(void *ctx,int battler);

static CfruMoveState *MoveState(u8 *ctx) {
    return (CfruMoveState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState)-sizeof(CfruMoveState));
}

extern int Battler_Ability(void *ctx, int battler);

int Cfru_BadThoughts(u8 *ctx, int battler) {
    u8 *mon = ctx+0x2D40+0xC0*battler;
    if (!(Cfru_CircusFlags() & (1u<<16)) || *(s32 *)(mon+0x4C)<=0) return 0;
    for (int i=0; i<3; ++i) {
        int type = i==2 ? Cfru_ExtraType(ctx,battler) : mon[0x24+i];
        if (type==TYPE_DARK || type==TYPE_GHOST || type==TYPE_PSYCHIC) return 0;
    }
    int ability = Battler_Ability(ctx,battler);
    if (ability==ABILITY_MAGIC_GUARD || ability==ABILITY_OBLIVIOUS || ability==ABILITY_UNAWARE) return 0;
    const CfruMegaState *state=(CfruMegaState *)(ctx+gCfruBattleContextSize-sizeof(CfruMegaState));
    int divisor = 12*(state->hpMultiplier[battler] ? state->hpMultiplier[battler] : 1);
    int damage = *(s32 *)(mon+0x50)/divisor;
    return damage ? damage : 1;
}

void Cfru_RefreshCircus(u8 *ctx) {
    u32 rules=Cfru_CircusFlags();
    u32 *field=(u32 *)(ctx+0x180);
    CfruMoveState *moves;
    if (!rules) return;
    moves=MoveState(ctx);
    for (int bit=0;bit<4;bit++) {
        static const u8 terrain[]={TYPE_ELECTRIC,TYPE_GRASS,TYPE_FAIRY,TYPE_PSYCHIC};
        static const u8 weather[]={2,32,8,128};
        if (rules&(1u<<bit)) {
            *field &= ~((15u<<19)|(15u<<23));
            Cfru_SetTerrain(ctx,terrain[bit],15);
        }
        if (rules&(1u<<(bit+4))) *field=(*field&~0xFFu)|weather[bit];
    }
    if (rules&(1u<<8)) *field &= ~0xFFu;
    if (rules&(1u<<9)) *field=(*field&~(7u<<16))|(7u<<16);
    if (rules&(1u<<10)) moves->magicRoom=15;
    if (rules&(1u<<11)) moves->wonderRoom=15;
    if (rules&(1u<<12)) *field=(*field&~(7u<<12))|(7u<<12);
    for (int side=0;side<2;side++) {
        u32 *condition=(u32 *)(ctx+0x1BC+4*side);
        u32 *turns=(u32 *)(ctx+0x1C4+8*side);
        if (rules&(1u<<20)) { *condition|=8; *turns|=7u<<17; }
        if (rules&(1u<<21)) { *condition|=64; *turns|=7u<<12; }
        if (rules&(1u<<22)) moves->pledgeTurns[PLEDGE_FIRE][side]=15;
        if (rules&(1u<<23)) moves->pledgeTurns[PLEDGE_RAINBOW][side]=15;
    }
}

// Automate the player side of the Sands battle without opening the Fight
// screen. The stock validity mask handles Encore, Choice, Taunt, PP and Disable.
BOOL Cfru_SandsSelect(void *system,u8 *ctx,int battler) {
    if (Cfru_FacilityMode()!=FACILITY_SANDS || (battler&1) || ctx[battler] ||
        (ctx[0x3108]&(1<<battler)) || !Battler_CanPickCommand(ctx,battler)) return FALSE;
    u8 *mon=ctx+0x2D40+0xC0*battler, *def=ctx+0x2D40+0xC0*(battler^1);
    u16 *moves=(u16 *)(mon+0xC);
    MoveTable *data=(MoveTable *)((u8 *)Cfru_GetMoveTable(ctx));
    u32 blocked=BattleSystem_CheckInvalidMoves(system,ctx,battler,0,~0u);
    int best=-1,bestScore=-1;
    for (int slot=0;slot<4;slot++) {
        u16 move=moves[slot];
        if (!move || blocked&(1<<slot)) continue;
        int score=data[move].power;
        if (data[move].class==CLASS_STATUS) score=15+LCRandom()%45;
        else {
            int type=data[move].type;
            if (type==mon[0x24] || type==mon[0x25]) score+=score/2;
            for (int i=0;gCfruTypeChart[i][0]!=255;i++) {
                u8 *row=gCfruTypeChart[i];
                if (row[0]!=type) continue;
                if (row[1]==def[0x24] || row[1]==def[0x25]) score=score*row[2]/10;
            }
            score=score*(data[move].accuracy ? data[move].accuracy : 100)/100;
        }
        score+=LCRandom()%8;
        if (score>bestScore) { bestScore=score; best=slot; }
    }
    *(int *)(ctx+0x21A8+16*battler)=13;
    *(int *)(ctx+0x21B4+16*battler)=1;
    *(int *)(ctx+0x21AC+16*battler)=battler^1;
    if (best<0) {
        *(u32 *)(ctx+0x1D4+0x40*battler)|=1;
    } else {
        if (*(u16 *)(mon+0xAC)) best=*(u8 *)(mon+0xAE);
        if ((unsigned)best>3) best=0;
        *(u16 *)(ctx+0x30BC+2*battler)=(u16)best;
        *(u16 *)(ctx+0x30B4+2*battler)=moves[best];
        *(int *)(ctx+0x21B0+16*battler)=best+1;
    }
    ctx[battler]=12;
    return TRUE;
}

void Cfru_ApplyMineTypes(u8 *ctx,u8 *mon) {
    if (Cfru_MineCamo(Cfru_MineRule())) {
        u16 *attacks=(u16 *)(mon+0xC);
        MoveTable *data=(MoveTable *)((u8 *)Cfru_GetMoveTable(ctx));
        if (attacks[0]) mon[0x24]=data[attacks[0]].type;
        mon[0x25]=attacks[1] ? data[attacks[1]].type : mon[0x24];
    }
}

void Cfru_ApplyFacilityRules(void *system, u8 *ctx, int battler) {
#pragma unused(system)
    static u8 original[192];
    static BOOL saved;
    static BOOL inverted;
    BOOL inverse=Cfru_FacilityInverse();
    u8 *mon=ctx+0x2D40+0xC0*battler;
    u32 rules=Cfru_CircusFlags();
    Cfru_ApplyMineTypes(ctx,mon);
    if (rules) {
        Cfru_RefreshCircus(ctx);
        if ((rules&(1u<<15)) && (mon[0x24]==TYPE_FAIRY || mon[0x25]==TYPE_FAIRY)) {
            int defense=*(u16 *)(mon+4), specialDefense=*(u16 *)(mon+10);
            int stage=defense<specialDefense || (defense==specialDefense && !*(u32 *)(ctx+0x150)) ? 2 : 5;
            if (mon[0x18+stage]<12) ++mon[0x18+stage];
        }
        if (rules&(1u<<24)) *(u32 *)(mon+0x70)|=2u+(LCRandom()&1);
        if (rules&(1u<<25)) *(u32 *)(mon+0x88)|=3u<<8;
        if (rules&(1u<<26)) *(u32 *)(mon+0x70)|=1u<<31;
        if (rules&(1u<<27)) *(u32 *)(mon+0x8C)|=5u<<14;
        if (rules&(1u<<28)) MoveState(ctx)->throatUntil[battler]=~0u;
        if (rules&(1u<<31)) *(u32 *)(mon+0x74+12)|=1u<<21;
    }
    if (inverse == inverted) return;
    for (int i = 0; gCfruTypeChart[i][0] != 255; ++i) {
        GF_ASSERT(i < NELEMS(original));
        if (gCfruTypeChart[i][0] == 254) continue;
        if (!saved) original[i] = gCfruTypeChart[i][2];
        u8 factor = original[i];
        gCfruTypeChart[i][2] = inverse ? (factor == 20 ? 5 : factor == 10 ? 10 : 20) : factor;
    }
    saved = TRUE;
    inverted = inverse;
}
#endif
