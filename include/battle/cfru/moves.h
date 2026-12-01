#ifndef POKEPLATINUM_CFRU_MOVES_H
#define POKEPLATINUM_CFRU_MOVES_H

typedef struct {
    u16 species, attack, defense, speed, specialAttack, specialDefense, moves[4];
    u32 ivs;
    u8 stages[8];
    u32 weight;
    u8 types[2], form, ability;
    u32 flags;
    u8 pp[4];
    u8 beforeHp[0x4C - 0x30];
    s32 hp, maxHp;
    u8 beforeStatus[0x6C - 0x54];
    u32 status, volatileStatus, trainerId;
    u16 item;
    u8 tail[0xC0 - 0x7A];
} BattleMoveMon;

struct Pokemon;
void Cfru_PartyBattleStats(BattleMoveMon *dest, struct Pokemon *source);
int Cfru_ChooseSwitch(void *system, u8 *ctx, int battler, BOOL voluntary);

enum {PLEDGE_FIRE, PLEDGE_SWAMP, PLEDGE_RAINBOW, PLEDGE_KINDS};

typedef struct {
    u32 lastIncrease[4], lastPlannedSwitch[4];
    u8 noRetreat[4];
    u8 happyHour;
    u8 magicRoom, wonderRoom;
    u8 tarred[4];
    u32 focusUntil[4], throatUntil[4], electrifiedTurn[4];
    u32 normalToElectricTurn, fusionTurn, lastFaintTurn[2];
    u16 lastFusion;
    u16 padding;
    u32 shieldTurn[4], teamGuardTurn[2], lastDrop[4], actedTurn[4], failedTurn[4];
    u32 echoTurn, roundTurn, fairyLockUntil;
    u16 shieldMove[4], teamGuardMove[2];
    u8 grounded[4], octolock[4], web[2], veil[2];
    u8 echoes, extraType[4], previousTarget[4], instructedBy, partingStages;
    u8 berryParty[4], skyTarget[4], skyCaptor[4], pledgeTurns[PLEDGE_KINDS][2];
    u16 waitingPledge[4];
    u32 pledgeTurn[4], powderTurn[4], telekinesisUntil[4], redirectTurn[4];
    void *hpBarAnimation;
    u8 hiddenHudSprites, renderedTerrain;
    u8 splinterTurns[4], splinterSource[4], splinterSlot[4];
    u16 splinterMove[4];
    u8 gmaxBinder[4], gmaxBinderSlot[4], gmaxBand[4];
} CfruMoveState;

void Cfru_ClearMoveVolatiles(void *context, int battler);
u32 Cfru_HeldMatchup(int move, const u8 *row, void *ctx, int target);
u32 Cfru_PreviewHeldMatchup(int move, const u8 *row, int holdEffect);
BOOL Cfru_BlockNewRain(void *context);
u32 Cfru_LocalWeather(void *ctx, int battler, u32 field);
int Cfru_BindingLoss(void *ctx, int target);
void Cfru_GmaxBind(void *ctx, int source, int target, int move);
u32 Cfru_MoveMatchup(int move, const u8 *typeRow);
u32 Cfru_TerrainMoveRule(void *context, unsigned rule, u32 original);
int Cfru_FieldMoveType(void *ctx, int move, int attacker, int type);
BOOL Cfru_SmackDownActive(void *ctx, int battler);
int Cfru_BattleWeight(void *ctx, int battler);
int Cfru_ExtraType(void *ctx, int battler);
BOOL Cfru_UsesTypeRow(int move, int attackType, int rowType);
BOOL Cfru_BansInstruct(unsigned move);
BOOL Cfru_BansMetronome(unsigned move);
BOOL Cfru_BansCalledMove(unsigned move, unsigned rules);
BOOL Cfru_HitsMinimized(int move);
BOOL Cfru_BeakBlastReady(void *ctx, int battler);
BOOL Cfru_MagicRoomActive(void *ctx);
void Cfru_WonderRoomDefense(void *ctx, u32 *frame);
void Cfru_ApplyLaserFocus(void *ctx);
BOOL Cfru_IgnoreEvasion(int move);
u32 Cfru_ActiveScreens(void *ctx, int defender, u32 nativeScreens);
BOOL Cfru_IgnoreTargetAbility(void *ctx);
BOOL Cfru_IsGrounded(void *ctx, int battler);
void Cfru_RecordMoveResult(void *ctx);
BOOL Cfru_CanCopyAbility(void *ctx, BOOL swap);
BOOL Cfru_SwitchItemAction(void *system, void *context, int action);
void Cfru_QueueStatResponse(void *context, int battler);
BOOL Cfru_StatResponse(void *context, BOOL restore);
void Cfru_RecordStatDrop(void *ctx, int battler);
int Cfru_ShieldRule(void *ctx, int attacker, int defender, int move);
BOOL Cfru_IsProtection(int move);
int Cfru_AdaptiveCategory(void *ctx, int move, int attacker, int target, int category);
BOOL Cfru_BlocksSound(void *ctx, int attacker);
BOOL Cfru_MoveScriptCommand(void *system, u8 *context);
void Cfru_RecordStatIncrease(void *context, int battler);
#endif
