#!/usr/bin/env python3
"""Generate OoT SRAM files that spawn Link directly in specific scenes.

Each save is produced in two formats:

    <name>.srm  raw 32 KiB SRAM image. Used by mupen64plus, RetroArch
                (mupen64plus-next) and ares.
    <name>.sra  the same image with every 4-byte word byte-reversed, which is
                how Project64 3.x stores SRAM. Other emulators that expect a
                raw `.sra` should use the `.srm` renamed instead.

Both are 32 KiB (the N64 SRAM size).

Normally `Sram_OpenSave` ignores the entrance index stored in a save and picks
a spawn point from `playerData.savedSceneId`, which restricts saves to dungeon
front doors, Link's House and the Temple of Time. These saves carry the marker
"OOTW" in `playerData.unk_58`, which `PERF_DEV_SAVE_WARP` (include/perf.h) uses
to keep the exact entrance index instead. See tools/perf_saves/README.md.

Layout notes (see include/save.h and src/code/z_sram.c):

    SRAM image      0x8000 bytes
    header          0x00 .. 0x0B (sound, z-target, language, magic "ZELDA")
    slot n          0x20 + n * 0x1450
    slot contents   `Save` only, sizeof(Save) == 0x1354
    backup slots    slots 3..5 mirror slots 0..2

The stored checksum is the 16-bit sum of the `Save` bytes interpreted as
big-endian u16 values, with the checksum field itself taken as zero.
"""

import argparse
import os
import re
import struct
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))

# --------------------------------------------------------------------------
# Save layout
# --------------------------------------------------------------------------

SAVE_SIZE = 0x1354  # sizeof(Save)
SLOT_SIZE = 0x1450  # sizeof(SaveContext) + 0x28
SLOT_BASE = 0x20
SRAM_SIZE = 0x8000
BACKUP_SLOT_DELTA = 3

# Save
OFF_ENTRANCE_INDEX = 0x00
OFF_LINK_AGE = 0x04
OFF_CUTSCENE_INDEX = 0x08
OFF_DAY_TIME = 0x0C
OFF_NIGHT_FLAG = 0x10
OFF_TOTAL_DAYS = 0x14
OFF_BGS_DAY_COUNT = 0x18
OFF_INFO = 0x1C

# SaveInfo
INFO_PLAYER_DATA = 0x000
INFO_EQUIPS = 0x04C
INFO_INVENTORY = 0x058
INFO_QUEST_FLAGS = 0x0EB8  # eventChkInf[14]
INFO_CHECKSUM = 0x1336

# SavePlayerData
PD_NEWF = 0x00
PD_DEATHS = 0x06
PD_PLAYER_NAME = 0x08
PD_HEALTH_CAPACITY = 0x12
PD_HEALTH = 0x14
PD_MAGIC_LEVEL = 0x16
PD_MAGIC = 0x17
PD_RUPEES = 0x18
PD_SWORD_HEALTH = 0x1A
PD_IS_MAGIC_ACQUIRED = 0x1E
PD_IS_DOUBLE_MAGIC = 0x20
PD_IS_DOUBLE_DEFENSE = 0x21
PD_UNK_58 = 0x3C  # char[0x0E], unused by the game
PD_SAVED_SCENE_ID = 0x4A

# Inventory
INV_ITEMS = 0x00
INV_AMMO = 0x18
INV_EQUIPMENT = 0x28
INV_UPGRADES = 0x2C
INV_QUEST_ITEMS = 0x30
INV_DUNGEON_ITEMS = 0x34
INV_DUNGEON_KEYS = 0x48
INV_DEFENSE_HEARTS = 0x5B
INV_GS_TOKENS = 0x5C

# --------------------------------------------------------------------------
# Constants (values from include/item.h and include/save.h)
# --------------------------------------------------------------------------

ITEM_NONE = 0xFF
ITEM_STICK = 0x00
ITEM_NUT = 0x01
ITEM_BOMB = 0x02
ITEM_BOW = 0x03
ITEM_ARROW_FIRE = 0x04
ITEM_DINS_FIRE = 0x05
ITEM_SLINGSHOT = 0x06
ITEM_OCARINA_FAIRY = 0x07
ITEM_OCARINA_OF_TIME = 0x08
ITEM_BOMBCHU = 0x09
ITEM_HOOKSHOT = 0x0A
ITEM_ARROW_ICE = 0x0C
ITEM_FARORES_WIND = 0x0D
ITEM_BOOMERANG = 0x0E
ITEM_LENS_OF_TRUTH = 0x0F
ITEM_HAMMER = 0x11
ITEM_ARROW_LIGHT = 0x12
ITEM_NAYRUS_LOVE = 0x13
ITEM_BOTTLE_POTION_RED = 0x15
ITEM_BOTTLE_POTION_GREEN = 0x16
ITEM_BOTTLE_POTION_BLUE = 0x17
ITEM_BOTTLE_FAIRY = 0x18
ITEM_SWORD_KOKIRI = 0x3B
ITEM_SWORD_MASTER = 0x3C
ITEM_SHIELD_DEKU = 0x3E
ITEM_SHIELD_HYLIAN = 0x3F

# Inventory slots (index into items[]/ammo[])
SLOT_DEKU_STICK = 0
SLOT_DEKU_NUT = 1
SLOT_BOMB = 2
SLOT_BOW = 3
SLOT_ARROW_FIRE = 4
SLOT_DINS_FIRE = 5
SLOT_SLINGSHOT = 6
SLOT_OCARINA = 7
SLOT_BOMBCHU = 8
SLOT_HOOKSHOT = 9
SLOT_ARROW_ICE = 10
SLOT_FARORES_WIND = 11
SLOT_BOOMERANG = 12
SLOT_LENS_OF_TRUTH = 13
SLOT_MAGIC_BEAN = 14
SLOT_HAMMER = 15
SLOT_ARROW_LIGHT = 16
SLOT_NAYRUS_LOVE = 17
SLOT_BOTTLE_1 = 18
SLOT_BOTTLE_2 = 19
SLOT_BOTTLE_3 = 20
SLOT_BOTTLE_4 = 21
SLOT_TRADE_ADULT = 22
SLOT_TRADE_CHILD = 23

# EquipValue* (nibble values in ItemEquips.equipment)
EQUIP_VALUE_SWORD_NONE = 0
EQUIP_VALUE_SWORD_KOKIRI = 1
EQUIP_VALUE_SWORD_MASTER = 2
EQUIP_VALUE_SHIELD_NONE = 0
EQUIP_VALUE_SHIELD_DEKU = 1
EQUIP_VALUE_SHIELD_HYLIAN = 2
EQUIP_VALUE_TUNIC_KOKIRI = 1
EQUIP_VALUE_TUNIC_GORON = 2
EQUIP_VALUE_BOOTS_KOKIRI = 1
EQUIP_VALUE_BOOTS_HOVER = 3

# QuestItem bits
QUEST_MEDALLION_FOREST = 1 << 0
QUEST_MEDALLION_FIRE = 1 << 1
QUEST_MEDALLION_WATER = 1 << 2
QUEST_MEDALLION_SHADOW = 1 << 4
QUEST_ALL_SONGS = 0xFFF << 6
QUEST_KOKIRI_EMERALD = 1 << 0x12
QUEST_GORON_RUBY = 1 << 0x13
QUEST_ZORA_SAPPHIRE = 1 << 0x14

# Upgrade bit fields (see gUpgradeMasks/gUpgradeShifts in src/code/z_inventory.c)
UPG_QUIVER = 1 << 0  # 1 = 30 arrows
UPG_BOMB_BAG = 1 << 3  # 1 = 20 bombs
UPG_STRENGTH = 1 << 6
UPG_SCALE = 1 << 9
UPG_WALLET = 1 << 12  # 1 = 200 rupees
UPG_BULLET_BAG = 1 << 14

MAGIC_NORMAL_METER = 0x30
MAGIC_DOUBLE_METER = 0x60

LINK_AGE_ADULT = 0
LINK_AGE_CHILD = 1

# eventChkInf flags for the "adult temples warped out of" state, which is what
# activates the Kakariko thunderstorm (see z_en_weather_tag.c).
EVENTCHKINF_FOREST_WARP = 0x48
EVENTCHKINF_FIRE_WARP = 0x49
EVENTCHKINF_WATER_WARP = 0x4A

MARKER = b"OOTW"

# --------------------------------------------------------------------------
# Helpers
# --------------------------------------------------------------------------


def clock_time(hour, minute=0):
    """CLOCK_TIME from include/save.h."""
    return int(((hour * 60 + minute) * 0x10000) / (24 * 60) + 0.5)


def put_u8(buf, off, value):
    buf[off] = value & 0xFF


def put_u16(buf, off, value):
    struct.pack_into(">H", buf, off, value & 0xFFFF)


def put_s16(buf, off, value):
    struct.pack_into(">h", buf, off, value)


def put_u32(buf, off, value):
    struct.pack_into(">I", buf, off, value & 0xFFFFFFFF)


def put_s32(buf, off, value):
    struct.pack_into(">i", buf, off, value)


def load_entrance_table(header_path):
    """Parse tables/entrance_table.h into {name: (index, scene, spawn)}."""
    pattern = re.compile(
        r"/\* (0x[0-9A-Fa-f]+) \*/ DEFINE_ENTRANCE\((\w+), (\w+), (\d+),"
    )
    entries = {}
    next_index = 0
    with open(header_path, "r", encoding="utf-8") as f:
        for line in f:
            m = pattern.search(line)
            if not m:
                continue
            index = int(m.group(1), 16)
            if index != next_index:
                raise SystemExit(
                    "entrance table is not contiguous at 0x%X (got 0x%X)"
                    % (next_index, index)
                )
            next_index += 1
            entries[m.group(2)] = (index, m.group(3), int(m.group(4)))
    if not entries:
        raise SystemExit("failed to parse entrance table")
    return entries


def load_scene_table(header_path):
    """Parse tables/scene_table.h into {name: id}."""
    pattern = re.compile(r"/\* (0x[0-9A-Fa-f]+) \*/ DEFINE_SCENE\([^,]+, [^,]+, (\w+),")
    scenes = {}
    with open(header_path, "r", encoding="utf-8") as f:
        for line in f:
            m = pattern.search(line)
            if m:
                scenes[m.group(2)] = int(m.group(1), 16)
    if not scenes:
        raise SystemExit("failed to parse scene table")
    return scenes


def build_inventory(adult, quest_items, storm):
    """Return a 0x5E-byte Inventory."""
    inv = bytearray(0x5E)
    items = [ITEM_NONE] * 24
    ammo = [0] * 16

    if adult:
        items[SLOT_DEKU_STICK] = ITEM_STICK
        items[SLOT_DEKU_NUT] = ITEM_NUT
        items[SLOT_BOMB] = ITEM_BOMB
        items[SLOT_BOW] = ITEM_BOW
        items[SLOT_ARROW_FIRE] = ITEM_ARROW_FIRE
        items[SLOT_DINS_FIRE] = ITEM_DINS_FIRE
        items[SLOT_OCARINA] = ITEM_OCARINA_OF_TIME
        items[SLOT_BOMBCHU] = ITEM_BOMBCHU
        items[SLOT_HOOKSHOT] = ITEM_HOOKSHOT
        items[SLOT_ARROW_ICE] = ITEM_ARROW_ICE
        items[SLOT_FARORES_WIND] = ITEM_FARORES_WIND
        items[SLOT_LENS_OF_TRUTH] = ITEM_LENS_OF_TRUTH
        items[SLOT_HAMMER] = ITEM_HAMMER
        items[SLOT_ARROW_LIGHT] = ITEM_ARROW_LIGHT
        items[SLOT_NAYRUS_LOVE] = ITEM_NAYRUS_LOVE
        items[SLOT_BOTTLE_1] = ITEM_BOTTLE_POTION_RED
        items[SLOT_BOTTLE_2] = ITEM_BOTTLE_POTION_GREEN
        items[SLOT_BOTTLE_3] = ITEM_BOTTLE_POTION_BLUE
        items[SLOT_BOTTLE_4] = ITEM_BOTTLE_FAIRY
        ammo[SLOT_DEKU_STICK] = 10
        ammo[SLOT_DEKU_NUT] = 20
        ammo[SLOT_BOMB] = 20
        ammo[SLOT_BOW] = 30
        ammo[SLOT_BOMBCHU] = 10
        equipment = 0x7333  # Kokiri+Master sword, Deku+Hylian shield, all tunics/boots
        upgrades = (
            UPG_QUIVER | UPG_BOMB_BAG | UPG_STRENGTH | UPG_SCALE | UPG_WALLET | UPG_BULLET_BAG
        )
    else:
        items[SLOT_DEKU_STICK] = ITEM_STICK
        items[SLOT_DEKU_NUT] = ITEM_NUT
        items[SLOT_BOMB] = ITEM_BOMB
        items[SLOT_SLINGSHOT] = ITEM_SLINGSHOT
        items[SLOT_OCARINA] = ITEM_OCARINA_FAIRY
        items[SLOT_BOOMERANG] = ITEM_BOOMERANG
        ammo[SLOT_DEKU_STICK] = 10
        ammo[SLOT_DEKU_NUT] = 20
        ammo[SLOT_BOMB] = 20
        ammo[SLOT_SLINGSHOT] = 30
        equipment = 0x1111  # Kokiri sword, Deku shield, Kokiri tunic and boots
        upgrades = UPG_QUIVER | UPG_BOMB_BAG | UPG_SCALE | UPG_WALLET

    if storm:
        # The Kakariko thunderstorm needs an adult mid/late file: the three
        # adult temple warp flags set, but no Shadow medallion yet.
        quest_items = (
            QUEST_MEDALLION_FOREST | QUEST_MEDALLION_FIRE | QUEST_MEDALLION_WATER | QUEST_ALL_SONGS
        )

    inv[INV_ITEMS : INV_ITEMS + 24] = bytes(items)
    inv[INV_AMMO : INV_AMMO + 16] = bytes(ammo)
    put_u16(inv, INV_EQUIPMENT, equipment)
    put_u32(inv, INV_UPGRADES, upgrades)
    put_u32(inv, INV_QUEST_ITEMS, quest_items)
    inv[INV_DUNGEON_KEYS : INV_DUNGEON_KEYS + 19] = b"\xFF" * 19
    put_s16(inv, INV_GS_TOKENS, 50)
    return inv


def build_equips(adult):
    """Return a 0x0A-byte ItemEquips."""
    equips = bytearray(0x0A)
    if adult:
        button_items = [ITEM_SWORD_MASTER, ITEM_BOW, ITEM_HOOKSHOT, ITEM_OCARINA_OF_TIME]
        c_slots = [SLOT_BOW, SLOT_HOOKSHOT, SLOT_OCARINA]
        equipment = (
            (EQUIP_VALUE_SWORD_MASTER << 0)
            | (EQUIP_VALUE_SHIELD_HYLIAN << 4)
            | (EQUIP_VALUE_TUNIC_KOKIRI << 8)
            | (EQUIP_VALUE_BOOTS_HOVER << 12)
        )
    else:
        button_items = [ITEM_SWORD_KOKIRI, ITEM_SLINGSHOT, ITEM_BOOMERANG, ITEM_OCARINA_FAIRY]
        c_slots = [SLOT_SLINGSHOT, SLOT_BOOMERANG, SLOT_OCARINA]
        equipment = (
            (EQUIP_VALUE_SWORD_KOKIRI << 0)
            | (EQUIP_VALUE_SHIELD_DEKU << 4)
            | (EQUIP_VALUE_TUNIC_KOKIRI << 8)
            | (EQUIP_VALUE_BOOTS_KOKIRI << 12)
        )
    equips[0:4] = bytes(button_items)
    equips[4:7] = bytes(c_slots)
    put_u16(equips, 0x08, equipment)
    return equips


def build_save(entrance, scene_id, adult, hour, storm, quest_items):
    save = bytearray(SAVE_SIZE)

    put_s32(save, OFF_ENTRANCE_INDEX, entrance)
    put_s32(save, OFF_LINK_AGE, LINK_AGE_ADULT if adult else LINK_AGE_CHILD)
    put_s32(save, OFF_CUTSCENE_INDEX, 0)  # CS_INDEX_NONE
    put_u16(save, OFF_DAY_TIME, clock_time(hour))
    put_s32(save, OFF_NIGHT_FLAG, 1 if (hour >= 18 or hour < 6) else 0)
    put_s32(save, OFF_TOTAL_DAYS, 0)
    put_s32(save, OFF_BGS_DAY_COUNT, 0)

    info = OFF_INFO
    pd = info + INFO_PLAYER_DATA

    save[pd + PD_NEWF : pd + PD_NEWF + 6] = b"ZELDAZ"  # marks the slot occupied
    put_u16(save, pd + PD_DEATHS, 0)
    name = "TEST    "[:8].encode("ascii")
    save[pd + PD_PLAYER_NAME : pd + PD_PLAYER_NAME + 8] = name
    put_s16(save, pd + PD_HEALTH_CAPACITY, 0x140 if adult else 0x60)
    put_s16(save, pd + PD_HEALTH, 0x140 if adult else 0x60)
    put_u8(save, pd + PD_MAGIC_LEVEL, 2 if adult else 0)
    put_u8(save, pd + PD_MAGIC, MAGIC_DOUBLE_METER if adult else 0)
    put_s16(save, pd + PD_RUPEES, 200)
    put_u16(save, pd + PD_SWORD_HEALTH, 8)
    put_u8(save, pd + PD_IS_MAGIC_ACQUIRED, 1 if adult else 0)
    put_u8(save, pd + PD_IS_DOUBLE_MAGIC, 1 if adult else 0)
    put_u8(save, pd + PD_IS_DOUBLE_DEFENSE, 0)
    save[pd + PD_UNK_58 : pd + PD_UNK_58 + 4] = MARKER
    put_s16(save, pd + PD_SAVED_SCENE_ID, scene_id)

    save[info + INFO_EQUIPS : info + INFO_EQUIPS + 0x0A] = build_equips(adult)
    inv = build_inventory(adult, quest_items, storm)
    save[info + INFO_INVENTORY : info + INFO_INVENTORY + 0x5E] = inv

    if storm:
        # eventChkInf[4] bits 8..10 (flags 0x48, 0x49, 0x4A)
        put_u16(save, info + INFO_QUEST_FLAGS + 4 * 2, (1 << 8) | (1 << 9) | (1 << 10))

    # Stored checksum: sum of the Save as big-endian u16, checksum field zero.
    put_u16(save, info + INFO_CHECKSUM, 0)
    words = struct.unpack_from(">%dH" % (SAVE_SIZE // 2), save, 0)
    checksum = sum(words) & 0xFFFF
    put_u16(save, info + INFO_CHECKSUM, checksum)

    return save


def swap_words(image):
    """Return `image` with the bytes of every 32-bit word reversed.

    Project64 3.x stores SRAM as an array of native-endian 32-bit words, so on
    a little-endian host the on-disk `.sra` is the N64 (big-endian) SRAM image
    with each word byte-swapped. The game's default header makes this easy to
    verify: raw bytes `00 00 00 98 09 10 21 5A ...` appear on disk as
    `98 00 00 00 5A 21 10 09 ...`.
    """
    if len(image) % 4 != 0:
        raise ValueError("SRAM image size must be a multiple of 4")
    swapped = bytearray(len(image))
    for i in range(0, len(image), 4):
        swapped[i : i + 4] = image[i : i + 4][::-1]
    return swapped


def build_sram(save):
    """Return a full 0x8000-byte raw SRAM image with the save in slot 1."""
    header = bytes(
        [
            0,  # SRAM_HEADER_SOUND = SOUND_SETTING_STEREO
            0,  # SRAM_HEADER_Z_TARGET = Z_TARGET_SETTING_SWITCH
            0,  # SRAM_HEADER_LANGUAGE = LANGUAGE_JPN (NTSC)
            0x98,
            0x09,
            0x10,
            0x21,
            ord("Z"),
            ord("E"),
            ord("L"),
            ord("D"),
            ord("A"),
        ]
    )
    sram = bytearray(SRAM_SIZE)
    sram[0 : len(header)] = header

    slot = SLOT_BASE
    sram[slot : slot + SAVE_SIZE] = save
    backup = SLOT_BASE + BACKUP_SLOT_DELTA * SLOT_SIZE
    sram[backup : backup + SAVE_SIZE] = save
    return sram


# --------------------------------------------------------------------------
# Save definitions
# --------------------------------------------------------------------------

# `hour` is only used to derive the day/night scene layer and lights. Note that
# child Link in Hyrule Field always uses the child layer chosen by story flags
# (see Play_Init in src/code/z_play.c), so the night variant sets the three
# spiritual stones to select the child-night layer.
SAVES = [
    dict(
        name="01_hyrule_field_day",
        title="Hyrule Field (adult, day)",
        entrance="ENTR_HYRULE_FIELD_0",
        scene="SCENE_HYRULE_FIELD",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="02_hyrule_field_night",
        title="Hyrule Field (child, night)",
        entrance="ENTR_HYRULE_FIELD_0",
        scene="SCENE_HYRULE_FIELD",
        adult=False,
        hour=22,
        stones=True,
    ),
    dict(
        name="03_market_day",
        title="Market (child, day)",
        entrance="ENTR_MARKET_DAY_0",
        scene="SCENE_MARKET_DAY",
        adult=False,
        hour=10,
        stones=False,
    ),
    dict(
        name="04_market_night",
        title="Market (child, night)",
        entrance="ENTR_MARKET_NIGHT_0_1",
        scene="SCENE_MARKET_NIGHT",
        adult=False,
        hour=22,
        stones=False,
    ),
    dict(
        name="05_kakariko_storm",
        title="Kakariko Village (adult, thunderstorm)",
        entrance="ENTR_KAKARIKO_VILLAGE_5",
        scene="SCENE_KAKARIKO_VILLAGE",
        adult=True,
        hour=10,
        stones=False,
        storm=True,
    ),
    dict(
        # Lake Hylia's rain is an adult, drained-lake feature. The rain weather
        # tag only exists in the adult day scene layer (room 0 alternate header),
        # and it kills itself once EVENTCHKINF_4A (warped out of Water Temple) is
        # set. So this must be an adult daytime save with the Water Temple warp
        # flag clear. ENTR_LAKE_HYLIA_1 is the layer-0 base entrance; the game
        # adds SCENE_LAYER_ADULT_DAY (2) to reach the adult day variant.
        name="06_lake_hylia_rain",
        title="Lake Hylia (adult, rain)",
        entrance="ENTR_LAKE_HYLIA_1",
        scene="SCENE_LAKE_HYLIA",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        # Zora's Domain is frozen and snowing only as an adult (before Morpha is
        # defeated). The snow weather tag lives in the adult day room headers,
        # and it kills itself once EVENTCHKINF_4A (warped out of Water Temple) is
        # set, so this must be an adult daytime save with that flag clear.
        # ENTR_ZORAS_DOMAIN_0 is the layer-0 base entrance; the game adds
        # SCENE_LAYER_ADULT_DAY (2) to reach the adult day variant.
        name="07_zoras_domain_snow",
        title="Zora's Domain (adult, snow)",
        entrance="ENTR_ZORAS_DOMAIN_0",
        scene="SCENE_ZORAS_DOMAIN",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="08_deku_tree_boss",
        title="Deku Tree boss (Gohma)",
        entrance="ENTR_DEKU_TREE_BOSS_0",
        scene="SCENE_DEKU_TREE_BOSS",
        adult=False,
        hour=10,
        stones=False,
    ),
    dict(
        name="09_dodongos_cavern_boss",
        title="Dodongo's Cavern boss (King Dodongo)",
        entrance="ENTR_DODONGOS_CAVERN_BOSS_0",
        scene="SCENE_DODONGOS_CAVERN_BOSS",
        adult=False,
        hour=10,
        stones=False,
    ),
    dict(
        name="10_jabu_jabu_boss",
        title="Jabu-Jabu boss (Barinade)",
        entrance="ENTR_JABU_JABU_BOSS_0",
        scene="SCENE_JABU_JABU_BOSS",
        adult=False,
        hour=10,
        stones=False,
    ),
    dict(
        name="11_forest_temple_boss",
        title="Forest Temple boss (Phantom Ganon)",
        entrance="ENTR_FOREST_TEMPLE_BOSS_0",
        scene="SCENE_FOREST_TEMPLE_BOSS",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="12_fire_temple_boss",
        title="Fire Temple boss (Volvagia)",
        entrance="ENTR_FIRE_TEMPLE_BOSS_0",
        scene="SCENE_FIRE_TEMPLE_BOSS",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="13_water_temple_boss",
        title="Water Temple boss (Morpha)",
        entrance="ENTR_WATER_TEMPLE_BOSS_0",
        scene="SCENE_WATER_TEMPLE_BOSS",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="14_shadow_temple_boss",
        title="Shadow Temple boss (Bongo Bongo)",
        entrance="ENTR_SHADOW_TEMPLE_BOSS_0",
        scene="SCENE_SHADOW_TEMPLE_BOSS",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        # Spawn 0 lands in room 1 (the Nabooru Iron Knuckle fight). Spawn 2
        # (ENTR_SPIRIT_TEMPLE_BOSS_2) lands in room 3, which contains only
        # Boss_Tw, i.e. the actual Twinrova fight.
        name="15_spirit_temple_boss",
        title="Spirit Temple boss (Twinrova)",
        entrance="ENTR_SPIRIT_TEMPLE_BOSS_2",
        scene="SCENE_SPIRIT_TEMPLE_BOSS",
        adult=True,
        hour=10,
        stones=False,
    ),
    dict(
        name="16_ganons_tower",
        title="Ganon's Tower (adult)",
        entrance="ENTR_GANONS_TOWER_0",
        scene="SCENE_GANONS_TOWER",
        adult=True,
        hour=10,
        stones=False,
    ),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--out",
        default=os.path.join(REPO_ROOT, "perf_saves"),
        help="output directory (default: <repo>/perf_saves)",
    )
    args = parser.parse_args()

    entrances = load_entrance_table(os.path.join(REPO_ROOT, "include", "tables", "entrance_table.h"))
    scenes = load_scene_table(os.path.join(REPO_ROOT, "include", "tables", "scene_table.h"))

    os.makedirs(args.out, exist_ok=True)

    print("%-26s %-8s %-6s %-6s %s" % ("file", "entrance", "spawn", "age", "scene"))
    for spec in SAVES:
        if spec["entrance"] not in entrances:
            raise SystemExit("unknown entrance: %s" % spec["entrance"])
        entrance_index, entrance_scene, spawn = entrances[spec["entrance"]]
        if entrance_scene != spec["scene"]:
            raise SystemExit(
                "%s: entrance %s belongs to %s, not %s"
                % (spec["name"], spec["entrance"], entrance_scene, spec["scene"])
            )
        if spec["scene"] not in scenes:
            raise SystemExit("unknown scene: %s" % spec["scene"])

        quest_items = 0
        if spec["adult"]:
            quest_items |= 0x3F | QUEST_ALL_SONGS  # all medallions + songs
        if spec["stones"]:
            # The child-night Hyrule Field layer is chosen from the three
            # spiritual stones rather than the clock (see Play_Init).
            quest_items |= QUEST_KOKIRI_EMERALD | QUEST_GORON_RUBY | QUEST_ZORA_SAPPHIRE

        save = build_save(
            entrance_index,
            scenes[spec["scene"]],
            spec["adult"],
            spec["hour"],
            spec.get("storm", False),
            quest_items,
        )

        sram = build_sram(save)
        base = os.path.join(args.out, spec["name"])
        with open(base + ".srm", "wb") as f:
            f.write(sram)
        with open(base + ".sra", "wb") as f:
            f.write(swap_words(sram))

        print(
            "%-26s 0x%03X   %-6d %-6s %s  # %s"
            % (
                spec["name"],
                entrance_index,
                spawn,
                "adult" if spec["adult"] else "child",
                spec["scene"],
                spec["title"],
            )
        )

    print("\nWrote %d saves to %s" % (len(SAVES), args.out))


if __name__ == "__main__":
    main()
