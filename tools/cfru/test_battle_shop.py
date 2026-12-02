"""Run PokéTools' packed Battle Shop, its UI and the real field heap in Unicorn.

Usage: python tools/cfru/test_battle_shop.py build-extra-enhanced
"""

import struct
import unittest

from ndspy.narc import NARC

from native_menu import NativeMenu
from test_starter_abilities import message

FIELD_HEAP = 11
FIELD, SCRIPT_CONTEXT, SCRIPT = 0x02371000, 0x02372000, 0x02372500
BAG, TRAINER, MAP_MODE, LOCATION = 0x02373000, 0x02374e00, 0x02374f00, 0x02374f20
ITEMS = [112 if i == 620 else i for i in range(468, 709)]
CANCEL = 0xfffffffe


class BattleShop(NativeMenu):
    # Gym and Distortion World maps use different extensions in overlay 7's slot.
    # PokéTools must be callable with only the common field overlay present.
    overlay_ids = (5,)

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.messages = NARC(cls.cartridge.rom.getFileByName("msgdata/pl_msg.narc")).files

    def setUp(self):
        super().setUp()
        self.call("Heap_Create", 3, FIELD_HEAP, 0x1c000)
        self.confirm_choice = 0
        self.cpu.mem_write(SCRIPT_CONTEXT + 8, struct.pack("<I", SCRIPT))
        self.cpu.mem_write(SCRIPT_CONTEXT + 128, struct.pack("<I", FIELD))
        self.cpu.mem_write(FIELD + 28, struct.pack("<I", LOCATION))
        self.cpu.mem_write(FIELD + 116, struct.pack("<I", MAP_MODE))

        # Only card hardware, the enclosing field, rendering and async input are
        # simulated. Stock construction, memory, list input, strings, item data,
        # prices, quantity, purchase confirmation, Bag and money are native.
        for name, result in {
            "SaveData_GetTrainerInfo": TRAINER, "SaveData_GetBag": BAG,
            "SaveData_GetOptions": 0, "SaveData_GetGameRecords": 0,
            "SaveData_GetVarsFlags": 0, "FontSpecialChars_Init": 1,
            "PlayerAvatar_GetFacingDir": 0, "FieldMessage_FinishedPrinting": 1,
            "Font_GetAttribute": 16,
        }.items():
            self.g.hook(name, lambda *_, result=result: result)
        for name in (
            "FontSpecialChars_Free", "FontSpecialChars_DrawPartyScreenText", "Font_CalcStringWidth",
            "Window_FillTilemap", "Window_Scroll", "Window_FillRectWithColor", "Window_CopyToVRAM",
            "Window_ScheduleCopyToVRAM", "Window_ClearAndCopyToVRAM", "Window_DrawMessageBoxWithScrollCursor",
            "Window_Remove", "Window_EraseMessageBox", "Window_DrawStandardFrame",
            "Text_AddPrinterWithParamsColorAndSpacing", "Text_AddPrinterWithParams",
            "Sprite_SetDrawFlag", "Sprite_GetDrawFlag", "Sprite_SetPositionXY",
            "Sound_PlayEffect", "Shop_SetCursorSpritePalette", "Shop_SetScrollSpritesPositionXY",
            "Shop_DestroyStaticWindows", "Shop_RestoreBgPriorities", "Bg_ClearTilemap",
            "GameRecords_AddToRecordValue", "TVSegment_Save_SinnohShoppingChampCorner",
            "MapHeader_GetMapLabelTextID", "JournalEntry_SaveData", "JournalEntry_CreateEventShoppedAtMart",
            "JournalEntry_CreateEventLotsOfShopping",
        ):
            self.g.hook(name, lambda *_: 0)
        self.icons, self.printed, self.descriptions = [], [], []
        self.g.hook("Shop_ChangeItemIconGfx", lambda shop, item, *_: self.icons.append(item))
        self.g.hook("Menu_ProcessInputAndHandleExit", lambda *_: self.confirm_choice)

        def print_text(window, font, string, x):
            if x == 0:
                self.descriptions.append(self.label(string))
        self.g.hook("Text_AddPrinterWithParamsAndColor", print_text)
        self.g.hook("FieldMessage_Print", lambda win, string, *_: self.printed.append(self.label(string)))
        self.g.hook("FieldTask_InitCall", self.accept_shop_task)
        self.call("Bag_Init", BAG)
        self.call("TrainerInfo_SetMoney", TRAINER, 45000)

    def accept_shop_task(self, task, func, env, _):
        self.assertEqual(func & ~1, self.g.symbols["FieldTask_InitShop"])
        self.shop = env

    def joy(self, pressed=0, repeat=0):
        self.cpu.mem_write(self.g.symbols["gSystem"] + 0x48, struct.pack("<2I", pressed, repeat))

    def open_shop(self):
        self.assertEqual(self.call("ScrCmd_CfruTools", SCRIPT_CONTEXT), 1)
        self.assertTrue(self.shop)
        self.call("Shop_InitStringUtil", self.shop)
        self.call("Shop_InitItemsList", self.shop)

    def test_catalogue_cursor_purchases_and_cleanup(self):
        # Leave 32 KiB for menu state and all 241 choices. Retail-sized menus
        # used to load a 32,974-byte move bank before creating the choices.
        available = self.call("HeapExp_FndGetTotalFreeSize", FIELD_HEAP)
        reserve = self.call("Heap_Alloc", FIELD_HEAP, available - 0x8000)
        self.assertTrue(reserve)
        prior = self.call("HeapExp_FndGetTotalFreeSize", FIELD_HEAP)
        self.open_shop()
        self.assertEqual(self.read(self.shop + 0x230, 1), len(ITEMS))
        menu = self.read(self.shop + 0x78)
        rows = self.read(menu)
        self.assertEqual(self.call("ListMenu_GetAttribute", menu, 2), len(ITEMS) + 1)
        for i, expected in enumerate(ITEMS):
            label, item = struct.unpack("<2I", self.cpu.mem_read(rows + 8 * i, 8))
            self.assertEqual(item, expected)
            self.assertEqual(self.label(label), message(self.messages[392], item))
        self.assertEqual(self.read(rows + 8 * len(ITEMS) + 4), CANCEL)
        self.assertEqual(self.icons[-1], ITEMS[0])
        self.assertEqual(self.descriptions[-1], message(self.messages[391], ITEMS[0]))

        self.joy(pressed=1)
        self.purchase(ITEMS[0], 0)
        self.joy(repeat=0x80)
        for expected in ITEMS[1:]:
            self.assertEqual(self.call("ListMenu_ProcessInput", menu), 0xffffffff)
            self.assertEqual(self.icons[-1], expected)
            self.assertEqual(self.descriptions[-1], message(self.messages[391], expected))
        for _ in range(3):
            self.assertEqual(self.call("ListMenu_ProcessInput", menu), 0xffffffff)
        self.assertEqual(self.icons[-1], 0xffff)
        self.assertEqual(self.icons[-2], ITEMS[-1])
        self.joy(pressed=1)
        self.assertEqual(self.call("ListMenu_ProcessInput", menu), CANCEL)
        self.joy(repeat=0x40)
        self.call("ListMenu_ProcessInput", menu)
        self.assertEqual(self.icons[-1], 708)
        self.joy(pressed=1)
        self.purchase(708, 3000)
        self.joy(pressed=2)
        self.assertEqual(self.call("Shop_SelectBuyMenu", self.shop), 12)
        self.assertEqual(self.call("Shop_Exit", FIELD, self.shop), 1)
        self.assertEqual(self.call("HeapExp_FndGetTotalFreeSize", FIELD_HEAP), prior)
        self.call("Heap_Free", reserve)
        self.assertEqual(self.call("HeapExp_FndGetTotalFreeSize", FIELD_HEAP), available)
        self.assertFalse(self.files)

    def purchase(self, item, price):
        money = self.call("TrainerInfo_Money", TRAINER)
        self.assertEqual(self.call("Shop_SelectBuyMenu", self.shop), 5)
        self.assertEqual(self.read(self.shop + 0x24a, 2), 1 if price == 0 else min(99, money // price))
        self.assertEqual(self.call("Shop_ShowPurchaseMessage", self.shop), 7)
        self.assertIn(message(self.messages[392], item), self.printed[-1])
        self.confirm_choice = CANCEL
        self.assertEqual(self.call("Shop_SelectConfirmPurchase", self.shop), 4)
        self.assertEqual(self.call("Bag_GetItemQuantity", BAG, item, FIELD_HEAP), 0)
        self.assertEqual(self.call("TrainerInfo_Money", TRAINER), money)
        self.confirm_choice = 0
        self.assertEqual(self.call("Shop_SelectBuyMenu", self.shop), 5)
        self.assertEqual(self.call("Shop_ShowPurchaseMessage", self.shop), 7)
        self.assertEqual(self.call("Shop_SelectConfirmPurchase", self.shop), 9)
        self.assertEqual(self.call("Shop_ConfirmItemPurchase", self.shop), 10)
        self.assertEqual(self.call("Bag_GetItemQuantity", BAG, item, FIELD_HEAP), 1)
        self.assertEqual(self.call("TrainerInfo_Money", TRAINER), money - price)


if __name__ == "__main__":
    unittest.main()
