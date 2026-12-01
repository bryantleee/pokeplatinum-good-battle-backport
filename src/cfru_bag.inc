#include "cfru_storage.h"
#include "math_util.h"

typedef struct RetailBag {
    BagItem items[165], keys[50], machines[100], mail[12], medicine[40], berries[64], balls[15], battle[30];
    u32 registeredItem;
} RetailBag;

typedef struct BagOverflow {
    u32 epoch, generation;
    BagItem machines[TMHM_POCKET_SIZE - 100], berries[BERRY_POCKET_SIZE - 64], balls[POKEBALL_POCKET_SIZE - 15];
    u16 checksum, reserved;
} BagOverflow;

static Bag sPlayerBag;
#define BAG_TAG 0x434D0000u
/* Sector 56 follows the box extension. Each copy belongs to its normal block. */
#define BAG_ADDRESS(slot) (0x38000u + 0x40000u * (slot))

void CfruBag_InitSave(void *bag)
{
    MI_CpuClearFast(bag, sizeof(RetailBag));
    Bag_Init(&sPlayerBag);
}

BOOL CfruBag_Read(SaveData *save, u8 *body, int slot, const SaveBlockFooter *footer, BOOL selected)
{
    RetailBag *base = (RetailBag *)(body + save->pageInfo[SAVE_TABLE_ENTRY_BAG].location);
    BagOverflow extra;
    BOOL enhanced = (base->registeredItem & 0xffff0000u) == BAG_TAG;
    if (enhanced && (!SaveData_CardLoad(BAG_ADDRESS(slot), &extra, sizeof(extra)) || extra.epoch != footer->saveCounter
        || extra.generation != footer->blockCounter || extra.checksum != CalcCRC16Checksum(&extra, (u8 *)&extra.checksum - (u8 *)&extra))) {
        return FALSE;
    }
    if (!selected) return TRUE;
    Bag_Init(&sPlayerBag);
#define READ_POCKET(dst, src) memcpy(sPlayerBag.dst, base->src, sizeof(base->src))
    READ_POCKET(items, items);
    READ_POCKET(keyItems, keys);
    READ_POCKET(tmHms, machines);
    READ_POCKET(mail, mail);
    READ_POCKET(medicine, medicine);
    READ_POCKET(berries, berries);
    READ_POCKET(pokeballs, balls);
    READ_POCKET(battleItems, battle);
#undef READ_POCKET
    if (enhanced) {
        memcpy(sPlayerBag.tmHms + 100, extra.machines, sizeof(extra.machines));
        memcpy(sPlayerBag.berries + 64, extra.berries, sizeof(extra.berries));
        memcpy(sPlayerBag.pokeballs + 15, extra.balls, sizeof(extra.balls));
    }
    sPlayerBag.registeredItem = (u16)base->registeredItem;
    return TRUE;
}

BOOL CfruBag_Write(SaveData *save, int slot)
{
    RetailBag *base = SaveData_SaveTable(save, SAVE_TABLE_ENTRY_BAG);
    BagOverflow extra;
    extra.epoch = save->globalCounter;
    extra.generation = save->blockCounters[SAVE_BLOCK_ID_NORMAL];
    extra.reserved = 0;
    memcpy(extra.machines, sPlayerBag.tmHms + 100, sizeof(extra.machines));
    memcpy(extra.berries, sPlayerBag.berries + 64, sizeof(extra.berries));
    memcpy(extra.balls, sPlayerBag.pokeballs + 15, sizeof(extra.balls));
    extra.checksum = CalcCRC16Checksum(&extra, (u8 *)&extra.checksum - (u8 *)&extra);
    if (!SaveData_CardSave(BAG_ADDRESS(slot), &extra, sizeof(extra))) return FALSE;
#define WRITE_POCKET(dst, src) memcpy(base->dst, sPlayerBag.src, sizeof(base->dst))
    WRITE_POCKET(items, items);
    WRITE_POCKET(keys, keyItems);
    WRITE_POCKET(machines, tmHms);
    WRITE_POCKET(mail, mail);
    WRITE_POCKET(medicine, medicine);
    WRITE_POCKET(berries, berries);
    WRITE_POCKET(balls, pokeballs);
    WRITE_POCKET(battle, battleItems);
#undef WRITE_POCKET
    base->registeredItem = BAG_TAG | (u16)sPlayerBag.registeredItem;
    return TRUE;
}
