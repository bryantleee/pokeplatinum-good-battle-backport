.equ choice, 0x800c
.equ hundreds, 0x8000
.equ tens, 0x8001
.equ units, 0x8002
.equ species, 0x8003
.equ level, 0x8004


.macro cfru_message id
    MessageFromBank TEXT_BANK_COMMON_STRINGS, (CommonStrings_Text_Cfru129 + \id - 129)
.endm
.macro list result
    InitLocalTextListMenu 1, 1, 0, \result
.endm
.macro option msg, value
    AddListMenuEntry (CommonStrings_Text_Cfru129 + \msg - 129), \value
.endm
.macro if_equal var, value, target
    GoToIfEq \var, \value, \target
.endm
.macro jump target
    GoTo \target
.endm
.macro yes_no result
    ShowYesNoMenu \result
.endm
.macro finish
    WaitABPress
    CloseMessage
    ReleaseAll
    End
.endm
.macro digits result
    list \result
    .irp num,0,1,2,3,4,5,6,7,8,9
    option (150+\num), \num
    .endr
        ShowListMenu
    if_equal \result, 0xfffe, close
.endm

CommonScript_CfruPokeTools:
    LockAll
menu:
cfru_message 131
list choice
option 132, 0
option 133, 1
    AddListMenuEntry CommonStrings_Text_CreatorOpen, 14
option 134, 2
option 135, 3
option 160, 4
option 168, 5
option 177, 6
option 190, 7
option 226, 9
option 238, 10
option 246, 11
option 255, 12
option 260, 13
option 136, 8
    ShowListMenu
if_equal choice, 14, creator
if_equal choice, 0, dexnav
if_equal choice, 1, pc
if_equal choice, 2, shop
if_equal choice, 3, settings
if_equal choice, 4, raid
if_equal choice, 5, facility
if_equal choice, 6, fusion
if_equal choice, 7, field_options
if_equal choice, 9, totem
if_equal choice, 10, move_item
if_equal choice, 11, box_select
if_equal choice, 12, regional_forms
if_equal choice, 13, travel_partner
close:
.short 0x34, 0x61, 2
creator:
    CloseMessage
    FadeScreen 6, 1, 0, 0
    WaitFadeScreen
    .short SCRCMD_CFRUTOOLS, 15
    ReturnToField
    FadeScreen 6, 1, 1, 0
    WaitFadeScreen
    ReleaseAll
    End
pc:
.short 0x34, 0xbc, 6, 1, 0, 0, 0xbd
.short 0xab
.byte 2
.short 0xa1, 0xbc, 6, 1, 1, 0, 0xbd, 0x61, 2
shop:
.short 0x34, SCRCMD_CFRUTOOLS, 0, 0x61, 2
settings:
cfru_message 137
yes_no choice
if_equal choice, 1, trainer_off
.short SCRCMD_CFRUTOOLS, 6, 10, 1
jump ask_wild
trainer_off:
.short SCRCMD_CFRUTOOLS, 6, 10, 0
ask_wild:
cfru_message 138
yes_no choice
if_equal choice, 1, wild_off
.short SCRCMD_CFRUTOOLS, 6, 11, 1
jump saved
wild_off:
.short SCRCMD_CFRUTOOLS, 6, 11, 0
saved:
cfru_message 139
finish
dexnav:
cfru_message 140
digits hundreds
cfru_message 141
digits tens
cfru_message 142
digits units
.short SCRCMD_CFRUTOOLS, 1, hundreds, tens, units, species, level
if_equal species, 0xffff, invalid
if_equal species, 0, cleared
.short 0xda
.byte 0
.short species, 0
.byte 0
.short 0xd5
.byte 1
.short level
cfru_message 143
finish
invalid:
cfru_message 144
finish
cleared:
cfru_message 145
finish

raid:
cfru_message 161
list choice
.irp stars,1,2,3,4,5
option (161+\stars), \stars
.endr
option 283, 10
    ShowListMenu
if_equal choice, 0xfffe, close
if_equal choice, 10, den_menu
jump start_raid
den_menu:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru284
list choice
option 283, 10
option 285, 20
    ShowListMenu
if_equal choice, 0xfffe, close
if_equal choice, 20, wishing_rank
list choice
.irp rank,1,2,3,4,5
option (161+\rank), (10+\rank)
.endr
option 286, 16
jump select_rank
wishing_rank:
list choice
.irp rank,1,2,3,4,5
option (161+\rank), (20+\rank)
.endr
option 286, 26
select_rank:
    ShowListMenu
if_equal choice, 0xfffe, close
start_raid:
.short SCRCMD_CFRUTOOLS, 2, choice, species, level
if_equal species, 0xffff, missing_piece
if_equal species, 0, no_party
.short 0x34, 0x124, species, level, 0xec, choice
if_equal choice, 1, raid_won
.short 0xeb, 0x61, 2
raid_won:
.short SCRCMD_CFRUTOOLS, 7, 0, 0, choice, units
if_equal choice, 0, close
if_equal units, 0, raid_full_bag
.short 0xd5
.byte 0
.short units
cfru_message 210
jump raid_offer
raid_full_bag:
cfru_message 211
raid_offer:
.short SCRCMD_CFRUTOOLS, 7, 4, 0, tens, units
if_equal tens, 0, raid_offer_capture
.short 0xd1
.byte 0
.short tens, 0xd5
.byte 1
.short units, SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru287, 0x30
jump raid_offer
raid_offer_capture:
if_equal choice, 2, close
cfru_message 212
yes_no choice
if_equal choice, 1, raid_release
.short 0x28, units, 0
raid_next_ball:
.short SCRCMD_CFRUTOOLS, 7, 1, units, units, level
if_equal units, 0, raid_no_ball
.short 0xD1
.byte 0
.short units
cfru_message 213
list choice
option 214, 0
option 215, 1
option 216, 2
    ShowListMenu
if_equal choice, 1, raid_next_ball
if_equal choice, 0, raid_capture
raid_release:
.short SCRCMD_CFRUTOOLS, 7, 3, 0, choice, level
cfru_message 217
finish
raid_no_ball:
cfru_message 218
finish
raid_capture:
.short SCRCMD_CFRUTOOLS, 7, 2, units, choice, level
if_equal choice, 1, raid_party
if_equal choice, 2, raid_pc
cfru_message 219
finish
raid_party:
cfru_message 220
finish
raid_pc:
cfru_message 221
finish
missing_piece:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru288
finish
no_party:
cfru_message 167
finish

facility:
cfru_message 169
list choice
.irp format,1,2,3,4
option (169+\format), \format
.endr
option 146, 5
option 147, 6
option 148, 7
    ShowListMenu
if_equal choice, 0xfffe, close
if_equal choice, 7, mine
.short 0x34, SCRCMD_CFRUTOOLS, 3, choice, units
if_equal units, 0, ineligible
facility_result:
.short SCRCMD_CFRUTOOLS, 4, level, units
if_equal units, 0, streak_end
.short 0xd5
.byte 0
.short level, 0xd5
.byte 1
.short units
cfru_message 174
finish
mine:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru304
list choice
.irp group,0,1,2,3
option (300+\group), (17+\group)
.endr
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 3, choice, units
if_equal units, 0, mine_six
if_equal units, 1, mine_round
.short 0xd5
.byte 0
.short hundreds, SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru306
finish
mine_six:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru305
finish
mine_round:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, hundreds, 0x30
.short 0xd5
.byte 0
.short species, 0xd5
.byte 1
.short level, SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, tens, 0x30
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, 0x8005
yes_no choice
if_equal choice, 1, close
.short 0x34, SCRCMD_CFRUTOOLS, 3, 27, units
jump facility_result
ineligible:
cfru_message 175
finish
streak_end:
cfru_message 176
finish

fusion:
cfru_message 178
list choice
.irp pair,0,1,2,3,4,5
option (179+\pair), \pair
.endr
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 5, choice, units
if_equal units, 1, fused
if_equal units, 2, separated
if_equal units, 4, full
if_equal units, 5, away
if_equal units, 6, other_pair
cfru_message 185
finish
fused:
cfru_message 186
finish
separated:
cfru_message 187
finish
full:
cfru_message 188
finish
away:
cfru_message 189
finish
other_pair:
cfru_message 209
finish

field_options:
cfru_message 191
list choice
option 192, 0
option 193, 1
option 205, 2
option 222, 3
option 251, 4
option 270, 5
option 274, 6
#ifdef CFRU_FOLLOWERS
AddListMenuEntry CommonStrings_Text_Cfru328, 7
#endif
    ShowListMenu
if_equal choice, 0, wardrobe
if_equal choice, 1, menu_keys
if_equal choice, 2, dex_page
if_equal choice, 3, wild_pairs
if_equal choice, 4, blackout_spawn
if_equal choice, 5, animation_bars
if_equal choice, 6, trainer_sprite
#ifdef CFRU_FOLLOWERS
if_equal choice, 7, follower
#endif
jump close
#ifdef CFRU_FOLLOWERS
follower:
.short SCRCMD_CFRUTOOLS, 6, 9, units
if_equal units, 0, follower_off
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru329
jump follower_choice
follower_off:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru330
follower_choice:
list choice
AddListMenuEntry CommonStrings_Text_Cfru331, 1
AddListMenuEntry CommonStrings_Text_Cfru332, 0
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 6, 8, choice
jump close
#endif
wardrobe:
cfru_message 194
list choice
.irp look,0,1,2,3,4,5
option (195+\look), \look
.endr
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 6, 0, choice
cfru_message 201
finish
menu_keys:
cfru_message 202
yes_no choice
if_equal choice, 1, classic_keys
.short SCRCMD_CFRUTOOLS, 6, 1, 1
cfru_message 203
finish
classic_keys:
.short SCRCMD_CFRUTOOLS, 6, 1, 0
cfru_message 204
finish

dex_page:
cfru_message 206
yes_no choice
if_equal choice, 1, dex_flavor
.short SCRCMD_CFRUTOOLS, 6, 2, 1
cfru_message 207
finish
dex_flavor:
.short SCRCMD_CFRUTOOLS, 6, 2, 0
cfru_message 208
finish


totem:
cfru_message 227
list choice
.irp boss,0,1,2,3,4
option (228+\boss), \boss
.endr
    ShowListMenu
if_equal choice, 0xfffe, close
.short 0x34, SCRCMD_CFRUTOOLS, 8, choice, units
if_equal units, 0, totem_need_two
.short 0xec, choice
if_equal choice, 1, totem_win
.short 0xeb, 0x61, 2
totem_win:
cfru_message 233
finish
totem_need_two:
cfru_message 234
finish


wild_pairs:
cfru_message 223
yes_no choice
if_equal choice, 1, single_wild
.short SCRCMD_CFRUTOOLS, 6, 3, 1
cfru_message 224
finish
single_wild:
.short SCRCMD_CFRUTOOLS, 6, 3, 0
cfru_message 225
finish

.macro party_select output
.short 0x30, 0x34, 0xbc, 6, 1, 0, 0, 0xbd
.short 0x191, 0x193, \output
.short 0xa1, 0xbc, 6, 1, 1, 0, 0xbd
if_equal \output, 0xff, done_items
.endm

move_item:
cfru_message 239
party_select species
cfru_message 240
party_select level
.short SCRCMD_CFRUTOOLS, 9, species, level, choice
if_equal choice, 1, no_item
if_equal choice, 2, mail_item
if_equal choice, 3, item_moved
if_equal choice, 4, item_swap
cfru_message 241
finish
no_item:
cfru_message 242
finish
mail_item:
cfru_message 243
finish
item_moved:
cfru_message 244
finish
item_swap:
cfru_message 245
finish
done_items:
    ReleaseAll
    End

box_select:
cfru_message 247
.short 0x30, 0x34, 0xbc, 6, 1, 0, 0, 0xbd
.short SCRCMD_CFRUTOOLS, 10, 0, hundreds, tens, species, level
.short 0xab
.byte 2
.short 0xa1, 0xbc, 6, 1, 1, 0, 0xbd
.short SCRCMD_CFRUTOOLS, 10, 1, hundreds, tens, species, level
if_equal hundreds, 0xffff, done_items
if_equal species, 0, box_egg
.short 0xda
.byte 0
.short species, 0
.byte 0
.short 0xd5
.byte 1
.short level
cfru_message 248
yes_no choice
if_equal choice, 1, close
.short SCRCMD_CFRUTOOLS, 10, 2, hundreds, tens, species, level
if_equal species, 0, box_denied
.short 0xd5
.byte 1
.short level
cfru_message 143
finish
box_egg:
cfru_message 249
finish
box_denied:
cfru_message 250
finish

blackout_spawn:
cfru_message 252
yes_no choice
if_equal choice, 1, blackout_default
.short SCRCMD_CFRUTOOLS, 6, 4, 1
cfru_message 253
finish
blackout_default:
.short SCRCMD_CFRUTOOLS, 6, 4, 0
cfru_message 254
finish

travel_partner:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru261
list choice
.irp partner,1,2,3,4,5
option (261+\partner), \partner
.endr
option 267, 0
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 6, 5, choice
if_equal choice, 0, travel_alone
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru268
finish
travel_alone:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru269
finish

animation_bars:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru271
yes_no choice
if_equal choice, 1, keep_bars
.short SCRCMD_CFRUTOOLS, 6, 6, 1
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru272
finish
keep_bars:
.short SCRCMD_CFRUTOOLS, 6, 6, 0
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru273
finish

trainer_sprite:
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru275
list choice
option 276, 0
option 277, 1
option 278, 2
option 279, 3
.irp partner,1,2,3,4,5
option (261+\partner), (3+\partner)
.endr
option 280, 9
option 281, 10
    ShowListMenu
if_equal choice, 0xfffe, close
.short SCRCMD_CFRUTOOLS, 6, 7, choice
.short SCRCMD_MESSAGEFROMBANK, TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_Cfru282
finish

regional_forms:
    MessageFromBank TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_CfruForm0
    party_select species
    .short SCRCMD_CFRUTOOLS, 11, 1, species, 0, units
    if_equal units, 0, unavailable_form
    list choice
    .short SCRCMD_CFRUTOOLS, 11, 3, species, 0, units
    ShowListMenu
    if_equal choice, 0xfffe, close
    .short SCRCMD_CFRUTOOLS, 11, 2, species, choice, units
    jump close
unavailable_form:
    MessageFromBank TEXT_BANK_COMMON_STRINGS, CommonStrings_Text_CfruFormUnavailable
    finish
