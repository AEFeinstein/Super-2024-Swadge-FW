from enum import Enum

# Bits used for tile type construction, topmost bit
BG = 0x00
OBJ = 0x80
# Types of background, next two top bits
META = 0x00
FLOOR = 0x20
WALL = 0x40
DOOR = 0x60
# Types of objects, next two top bits
ITEM = 0x00
ENEMY = 0x20
BULLET = 0x40
SCENERY = 0x60
# Bottom five bits are used for uniqueness


class tileType(Enum):
    # Special empty type
    EMPTY = BG | META | 0
    # Special delete tile
    DELETE = BG | META | 1
    # Floor tiles
    BG_FLOOR_HOLE = BG | FLOOR | 0
    BG_FLOOR_GRASS = BG | FLOOR | 1
    BG_FLOOR_DUNGEON = BG | FLOOR | 2
    BG_FLOOR_TOWN = BG | FLOOR | 3
    BG_FLOOR_4 = BG | FLOOR | 4
    BG_FLOOR_5 = BG | FLOOR | 5
    BG_FLOOR_6 = BG | FLOOR | 6
    BG_FLOOR_7 = BG | FLOOR | 7
    BG_FLOOR_8 = BG | FLOOR | 8
    BG_FLOOR_9 = BG | FLOOR | 9
    BG_FLOOR_10 = BG | FLOOR | 10
    BG_FLOOR_11 = BG | FLOOR | 11
    BG_FLOOR_12 = BG | FLOOR | 12
    BG_FLOOR_13 = BG | FLOOR | 13
    BG_FLOOR_14 = BG | FLOOR | 14
    BG_FLOOR_15 = BG | FLOOR | 15
    BG_FLOOR_16 = BG | FLOOR | 16
    BG_FLOOR_17 = BG | FLOOR | 17
    BG_FLOOR_18 = BG | FLOOR | 18
    BG_FLOOR_19 = BG | FLOOR | 19
    BG_FLOOR_20 = BG | FLOOR | 20
    BG_FLOOR_21 = BG | FLOOR | 21
    BG_FLOOR_22 = BG | FLOOR | 22
    BG_FLOOR_23 = BG | FLOOR | 23
    BG_FLOOR_24 = BG | FLOOR | 24
    BG_FLOOR_25 = BG | FLOOR | 25
    BG_FLOOR_26 = BG | FLOOR | 26
    BG_FLOOR_27 = BG | FLOOR | 27
    BG_FLOOR_28 = BG | FLOOR | 28
    BG_FLOOR_29 = BG | FLOOR | 29
    BG_FLOOR_30 = BG | FLOOR | 30
    BG_FLOOR_31 = BG | FLOOR | 31
    # Wall tiles
    BG_WALL_TARGET = BG | WALL | 0
    BG_WALL_TREES = BG | WALL | 1
    BG_WALL_DUNGEON_H = BG | WALL | 2
    BG_WALL_DUNGEON_V = BG | WALL | 3
    BG_WALL_DUNGEON_UL = BG | WALL | 4
    BG_WALL_DUNGEON_UR = BG | WALL | 5
    BG_WALL_DUNGEON_DR = BG | WALL | 6
    BG_WALL_DUNGEON_DL = BG | WALL | 7
    BG_WALL_BOX = BG | WALL | 8
    BG_WALL_WATER = BG | WALL | 9
    BG_WALL_FENCE = BG | WALL | 10
    BG_WALL_K0 = BG | WALL | 11
    BG_WALL_K1 = BG | WALL | 12
    BG_WALL_K2 = BG | WALL | 13
    BG_WALL_K3 = BG | WALL | 14
    BG_WALL_K4 = BG | WALL | 15
    BG_WALL_K5 = BG | WALL | 16
    BG_WALL_TOWN_H  = BG | WALL | 17
    BG_WALL_TOWN_V  = BG | WALL | 18
    BG_WALL_TOWN_UL = BG | WALL | 19
    BG_WALL_TOWN_UR = BG | WALL | 20
    BG_WALL_TOWN_DR = BG | WALL | 21
    BG_WALL_TOWN_DL = BG | WALL | 22
    BG_WALL_23 = BG | WALL | 23
    BG_WALL_24 = BG | WALL | 24
    BG_WALL_25 = BG | WALL | 25
    BG_WALL_26 = BG | WALL | 26
    BG_WALL_27 = BG | WALL | 27
    BG_WALL_28 = BG | WALL | 28
    BG_WALL_29 = BG | WALL | 29
    BG_WALL_30 = BG | WALL | 30
    BG_WALL_31 = BG | WALL | 31
    # Door tiles
    BG_DOOR_BUSH = BG | DOOR | 0
    BG_DOOR_CRACK_H = BG | DOOR | 1
    BG_DOOR_CRACK_V = BG | DOOR | 2
    BG_DOOR_R_KEY_LOCKED = BG | DOOR | 3
    BG_DOOR_ROCKS = BG | DOOR | 4
    BG_DOOR_SCRIPT_LOCKED = BG | DOOR | 5
    BG_DOOR_G_KEY_LOCKED = BG | DOOR | 6
    BG_DOOR_B_KEY_LOCKED = BG | DOOR | 7
    BG_DOOR_K_KEY_LOCKED = BG | DOOR | 8
    BG_DOOR_DUNGEON = BG | DOOR | 9
    BG_DOOR_TREES = BG | DOOR | 10
    BG_DOOR_ROCKS_DUNGEON = BG | DOOR | 11
    BG_DOOR_12 = BG | DOOR | 12
    BG_DOOR_13 = BG | DOOR | 13
    BG_DOOR_14 = BG | DOOR | 14
    BG_DOOR_15 = BG | DOOR | 15
    BG_DOOR_16 = BG | DOOR | 16
    BG_DOOR_17 = BG | DOOR | 17
    BG_DOOR_18 = BG | DOOR | 18
    BG_DOOR_19 = BG | DOOR | 19
    BG_DOOR_20 = BG | DOOR | 20
    BG_DOOR_21 = BG | DOOR | 21
    BG_DOOR_22 = BG | DOOR | 22
    BG_DOOR_23 = BG | DOOR | 23
    BG_DOOR_24 = BG | DOOR | 24
    BG_DOOR_25 = BG | DOOR | 25
    BG_DOOR_26 = BG | DOOR | 26
    BG_DOOR_27 = BG | DOOR | 27
    BG_DOOR_28 = BG | DOOR | 28
    BG_DOOR_29 = BG | DOOR | 29
    BG_DOOR_30 = BG | DOOR | 30
    BG_DOOR_31 = BG | DOOR | 31
    # Self and Enemies
    OBJ_ENEMY_CAMEL = OBJ | ENEMY | 0
    OBJ_ENEMY_BOX = OBJ | ENEMY | 1
    OBJ_ENEMY_ELEPHANT = OBJ | ENEMY | 2
    OBJ_ENEMY_BANANAROK = OBJ | ENEMY | 3
    # Forest NPCs
    OBJ_ENEMY_NPC_FAIRY_KAITIE      = OBJ | ENEMY | 4
    OBJ_ENEMY_NPC_FAIRY_SABLE       = OBJ | ENEMY | 5
    OBJ_ENEMY_NPC_FAIRY_BEAN        = OBJ | ENEMY | 6
    OBJ_ENEMY_NPC_FAIRY_DACC        = OBJ | ENEMY | 7
    OBJ_ENEMY_NPC_FAIRY_KIKI        = OBJ | ENEMY | 8
    OBJ_ENEMY_NPC_FAIRY_BOUBA       = OBJ | ENEMY | 9
    OBJ_ENEMY_NPC_FAIRY_BARRY       = OBJ | ENEMY | 10
    OBJ_ENEMY_NPC_HYUT = OBJ | ENEMY | 11
    OBJ_ENEMY_NPC_GREAT_DEJAY_TREE = OBJ | ENEMY | 12
    # Field NPCs
    OBJ_ENEMY_NPC_LOOT = OBJ | ENEMY | 13
    OBJ_ENEMY_NPC_DORIA = OBJ | ENEMY | 14
    # Town NPCs
    OBJ_ENEMY_NPC_KING_DONUT = OBJ | ENEMY | 15
    OBJ_ENEMY_NPC_MEGA_PULSE = OBJ | ENEMY | 16
    OBJ_ENEMY_NPC_CHO = OBJ | ENEMY | 17
    OBJ_ENEMY_NPC_TRASH_MAN = OBJ | ENEMY | 18
    OBJ_ENEMY_NPC_EMBER_DEMON = OBJ | ENEMY | 19
    OBJ_ENEMY_NPC_THE_MAYOR = OBJ | ENEMY | 20
    OBJ_ENEMY_NPC_FREDWARD = OBJ | ENEMY | 21
    # Unallocated enemies
    OBJ_ENEMY_GOOSE = OBJ | ENEMY | 22
    OBJ_ENEMY_NINJA = OBJ | ENEMY | 23
    OBJ_ENEMY_BAT = OBJ | ENEMY | 24
    OBJ_ENEMY_OWL = OBJ | ENEMY | 25
    OBJ_ENEMY_SLIME = OBJ | ENEMY | 26
    OBJ_ENEMY_TURTLE = OBJ | ENEMY | 27
    OBJ_ENEMY_ROCKLION = OBJ | ENEMY | 28
    OBJ_ENEMY_TARGET = OBJ | ENEMY | 29
    OBJ_ENEMY_HANK = OBJ | ENEMY | 30
    OBJ_ENEMY_NPC_FAIRY_TOMI = OBJ | ENEMY | 31
    # Item pickups
    OBJ_ITEM_EWI = OBJ | ITEM | 0
    OBJ_ITEM_BOMB = OBJ | ITEM | 1
    OBJ_ITEM_BOOTS = OBJ | ITEM | 2
    OBJ_ITEM_SHIELD = OBJ | ITEM | 3
    OBJ_ITEM_BOW = OBJ | ITEM | 4
    OBJ_ITEM_BOOMERANG = OBJ | ITEM | 5
    OBJ_ITEM_TURNTABLES = OBJ | ITEM | 6
    OBJ_ITEM_LULLABY = OBJ | ITEM | 7
    OBJ_ITEM_HEART = OBJ | ITEM | 8
    OBJ_ITEM_MPOINT_1 = OBJ | ITEM | 9
    OBJ_ITEM_MPOINT_5 = OBJ | ITEM | 10
    OBJ_ITEM_MPOINT_10 = OBJ | ITEM | 11
    OBJ_ITEM_MPOINT_20 = OBJ | ITEM | 12
    OBJ_ITEM_R_KEY = OBJ | ITEM | 13
    OBJ_ITEM_G_KEY = OBJ | ITEM | 14
    OBJ_ITEM_B_KEY = OBJ | ITEM | 15
    OBJ_ITEM_K_KEY = OBJ | ITEM | 16
    OBJ_ITEM_HEART_CONTAINER = OBJ | ITEM | 17
    OBJ_ITEM_HEART_EMPTY = OBJ | ITEM | 18
    OBJ_ITEM_19 = OBJ | ITEM | 19
    OBJ_ITEM_20 = OBJ | ITEM | 20
    OBJ_ITEM_21 = OBJ | ITEM | 21
    OBJ_ITEM_22 = OBJ | ITEM | 22
    OBJ_ITEM_23 = OBJ | ITEM | 23
    OBJ_ITEM_24 = OBJ | ITEM | 24
    OBJ_ITEM_25 = OBJ | ITEM | 25
    OBJ_ITEM_26 = OBJ | ITEM | 26
    OBJ_ITEM_27 = OBJ | ITEM | 27
    OBJ_ITEM_28 = OBJ | ITEM | 28
    OBJ_ITEM_29 = OBJ | ITEM | 29
    OBJ_ITEM_30 = OBJ | ITEM | 30
    OBJ_ITEM_START_POINT = OBJ | ITEM | 31
    # Bullets
    OBJ_BULLET_0 = OBJ | BULLET | 0
    OBJ_BULLET_1 = OBJ | BULLET | 1
    OBJ_BULLET_2 = OBJ | BULLET | 2
    OBJ_BULLET_3 = OBJ | BULLET | 3
    OBJ_BULLET_4 = OBJ | BULLET | 4
    OBJ_BULLET_5 = OBJ | BULLET | 5
    OBJ_BULLET_6 = OBJ | BULLET | 6
    OBJ_BULLET_7 = OBJ | BULLET | 7
    OBJ_BULLET_8 = OBJ | BULLET | 8
    OBJ_BULLET_9 = OBJ | BULLET | 9
    OBJ_BULLET_10 = OBJ | BULLET | 10
    OBJ_BULLET_11 = OBJ | BULLET | 11
    OBJ_BULLET_12 = OBJ | BULLET | 12
    OBJ_BULLET_13 = OBJ | BULLET | 13
    OBJ_BULLET_14 = OBJ | BULLET | 14
    OBJ_BULLET_15 = OBJ | BULLET | 15
    OBJ_BULLET_16 = OBJ | BULLET | 16
    OBJ_BULLET_17 = OBJ | BULLET | 17
    OBJ_BULLET_18 = OBJ | BULLET | 18
    OBJ_BULLET_19 = OBJ | BULLET | 19
    OBJ_BULLET_20 = OBJ | BULLET | 20
    OBJ_BULLET_21 = OBJ | BULLET | 21
    OBJ_BULLET_22 = OBJ | BULLET | 22
    OBJ_BULLET_23 = OBJ | BULLET | 23
    OBJ_BULLET_24 = OBJ | BULLET | 24
    OBJ_BULLET_25 = OBJ | BULLET | 25
    OBJ_BULLET_26 = OBJ | BULLET | 26
    OBJ_BULLET_27 = OBJ | BULLET | 27
    OBJ_BULLET_28 = OBJ | BULLET | 28
    OBJ_BULLET_29 = OBJ | BULLET | 29
    OBJ_BULLET_30 = OBJ | BULLET | 30
    OBJ_BULLET_31 = OBJ | BULLET | 31
    # Scenery
    OBJ_SCENERY_SHOP_BOMB = OBJ | SCENERY | 0
    OBJ_SCENERY_CAVE = OBJ | SCENERY | 1
    OBJ_SCENERY_STAIRS = OBJ | SCENERY | 2
    OBJ_SCENERY_ITEM_SHOP = OBJ | SCENERY | 3
    OBJ_SCENERY_MAYORS_HOUSE = OBJ | SCENERY | 4
    OBJ_SCENERY_TURNTABLE = OBJ | SCENERY | 5
    OBJ_SCENERY_SIGNPOST = OBJ | SCENERY | 6
    OBJ_SCENERY_WARP_PAD = OBJ | SCENERY | 7
    OBJ_SCENERY_FOUNTAIN = OBJ | SCENERY | 8
    OBJ_SCENERY_SHOP_HEART_CONTAINER = OBJ | SCENERY | 9
    OBJ_SCENERY_SHOP_HEART = OBJ | SCENERY | 10
    OBJ_SCENERY_STATUE = OBJ | SCENERY | 11
    OBJ_SCENERY_CRYSTAL = OBJ | SCENERY | 12
    OBJ_SCENERY_TOMBSTONE = OBJ | SCENERY | 13
    OBJ_SCENERY_FLOWER_1 = OBJ | SCENERY | 14
    OBJ_SCENERY_HOUSE = OBJ | SCENERY | 15
    OBJ_SCENERY_GREAT_FAIRY = OBJ | SCENERY | 16
    OBJ_SCENERY_GREAT_FAIRIES = OBJ | SCENERY | 17
    OBJ_SCENERY_SM_FOUNTAIN_L = OBJ | SCENERY | 18
    OBJ_SCENERY_SM_FOUNTAIN_R = OBJ | SCENERY | 19
    OBJ_SCENERY_CAVE_2 = OBJ | SCENERY | 20
    OBJ_SCENERY_CAVE_3 = OBJ | SCENERY | 21
    OBJ_SCENERY_FLOWER_2 = OBJ | SCENERY | 22
    OBJ_SCENERY_FLOWER_3 = OBJ | SCENERY | 23
    OBJ_SCENERY_FLOWER_4 = OBJ | SCENERY | 24
    OBJ_SCENERY_FLOWER_5 = OBJ | SCENERY | 25
    OBJ_SCENERY_FLOWER_6 = OBJ | SCENERY | 26
    OBJ_SCENERY_27 = OBJ | SCENERY | 27
    OBJ_SCENERY_28 = OBJ | SCENERY | 28
    OBJ_SCENERY_29 = OBJ | SCENERY | 29
    OBJ_SCENERY_30 = OBJ | SCENERY | 30
    OBJ_SCENERY_31 = OBJ | SCENERY | 31


bgTiles: list[list[tileType]] = [
    [
        tileType.BG_FLOOR_HOLE,
        tileType.BG_FLOOR_GRASS,
        tileType.BG_FLOOR_DUNGEON,
        tileType.BG_FLOOR_TOWN,
        tileType.BG_FLOOR_4,
        tileType.BG_FLOOR_5,
        tileType.BG_FLOOR_6,
        tileType.BG_FLOOR_7,
        tileType.BG_FLOOR_8,
        tileType.BG_FLOOR_9,
        tileType.BG_FLOOR_10,
        tileType.BG_FLOOR_11,
        tileType.BG_FLOOR_12,
        tileType.BG_FLOOR_13,
        tileType.BG_FLOOR_14,
        tileType.BG_FLOOR_15,
        tileType.BG_FLOOR_16,
        tileType.BG_FLOOR_17,
        tileType.BG_FLOOR_18,
        tileType.BG_FLOOR_19,
        tileType.BG_FLOOR_20,
        tileType.BG_FLOOR_21,
        tileType.BG_FLOOR_22,
        tileType.BG_FLOOR_23,
        tileType.BG_FLOOR_24,
        tileType.BG_FLOOR_25,
        tileType.BG_FLOOR_26,
        tileType.BG_FLOOR_27,
        tileType.BG_FLOOR_28,
        tileType.BG_FLOOR_29,
        tileType.BG_FLOOR_30,
        tileType.BG_FLOOR_31,
    ],
    [
        tileType.BG_WALL_TARGET,
        tileType.BG_WALL_TREES,
        tileType.BG_WALL_DUNGEON_H,
        tileType.BG_WALL_DUNGEON_V,
        tileType.BG_WALL_DUNGEON_UL,
        tileType.BG_WALL_DUNGEON_UR,
        tileType.BG_WALL_DUNGEON_DL,
        tileType.BG_WALL_DUNGEON_DR,
        tileType.BG_WALL_BOX,
        tileType.BG_WALL_WATER,
        tileType.BG_WALL_FENCE,
        tileType.BG_WALL_K0,
        tileType.BG_WALL_K1,
        tileType.BG_WALL_K2,
        tileType.BG_WALL_K3,
        tileType.BG_WALL_K4,
        tileType.BG_WALL_K5,
        tileType.BG_WALL_TOWN_H,
        tileType.BG_WALL_TOWN_V,
        tileType.BG_WALL_TOWN_UL,
        tileType.BG_WALL_TOWN_UR,
        tileType.BG_WALL_TOWN_DR,
        tileType.BG_WALL_TOWN_DL,
        tileType.BG_WALL_23,
        tileType.BG_WALL_24,
        tileType.BG_WALL_25,
        tileType.BG_WALL_26,
        tileType.BG_WALL_27,
        tileType.BG_WALL_28,
        tileType.BG_WALL_29,
        tileType.BG_WALL_30,
        tileType.BG_WALL_31,
    ],
    [
        tileType.BG_DOOR_BUSH,
        tileType.BG_DOOR_ROCKS,
        tileType.BG_DOOR_ROCKS_DUNGEON,
        tileType.BG_DOOR_CRACK_H,
        tileType.BG_DOOR_CRACK_V,
        tileType.BG_DOOR_DUNGEON,
        tileType.BG_DOOR_R_KEY_LOCKED,
        tileType.BG_DOOR_G_KEY_LOCKED,
        tileType.BG_DOOR_B_KEY_LOCKED,
        tileType.BG_DOOR_K_KEY_LOCKED,
        tileType.BG_DOOR_SCRIPT_LOCKED,
        tileType.BG_DOOR_TREES,
        tileType.BG_DOOR_12,
        tileType.BG_DOOR_13,
        tileType.BG_DOOR_14,
        tileType.BG_DOOR_15,
        tileType.BG_DOOR_16,
        tileType.BG_DOOR_17,
        tileType.BG_DOOR_18,
        tileType.BG_DOOR_19,
        tileType.BG_DOOR_20,
        tileType.BG_DOOR_21,
        tileType.BG_DOOR_22,
        tileType.BG_DOOR_23,
        tileType.BG_DOOR_24,
        tileType.BG_DOOR_25,
        tileType.BG_DOOR_26,
        tileType.BG_DOOR_27,
        tileType.BG_DOOR_28,
        tileType.BG_DOOR_29,
        tileType.BG_DOOR_30,
        tileType.BG_DOOR_31,
    ],
]

objTiles: list[list[tileType]] = [
    [
        tileType.DELETE,
        tileType.OBJ_ITEM_START_POINT,
        tileType.OBJ_ITEM_EWI,
        tileType.OBJ_ITEM_BOMB,
        tileType.OBJ_ITEM_BOOTS,
        tileType.OBJ_ITEM_SHIELD,
        tileType.OBJ_ITEM_BOW,
        tileType.OBJ_ITEM_BOOMERANG,
        tileType.OBJ_ITEM_TURNTABLES,
        tileType.OBJ_ITEM_LULLABY,
        tileType.OBJ_ITEM_HEART,
        tileType.OBJ_ITEM_MPOINT_1,
        tileType.OBJ_ITEM_MPOINT_5,
        tileType.OBJ_ITEM_MPOINT_10,
        tileType.OBJ_ITEM_MPOINT_20,
        tileType.OBJ_ITEM_R_KEY,
        tileType.OBJ_ITEM_G_KEY,
        tileType.OBJ_ITEM_B_KEY,
        tileType.OBJ_ITEM_K_KEY,
        tileType.OBJ_ITEM_HEART_CONTAINER,
        tileType.OBJ_ITEM_HEART_EMPTY,
        tileType.OBJ_ITEM_19,
        tileType.OBJ_ITEM_20,
        tileType.OBJ_ITEM_21,
        tileType.OBJ_ITEM_22,
        tileType.OBJ_ITEM_23,
        tileType.OBJ_ITEM_24,
        tileType.OBJ_ITEM_25,
        tileType.OBJ_ITEM_26,
        tileType.OBJ_ITEM_27,
        tileType.OBJ_ITEM_28,
        tileType.OBJ_ITEM_29,
        tileType.OBJ_ITEM_30,
    ],
    [
        tileType.DELETE,
        tileType.OBJ_ENEMY_BOX,
        tileType.OBJ_ENEMY_ELEPHANT,
        tileType.OBJ_ENEMY_BANANAROK,
        tileType.OBJ_ENEMY_GOOSE,
        tileType.OBJ_ENEMY_NINJA,
        tileType.OBJ_ENEMY_BAT,
        tileType.OBJ_ENEMY_OWL,
        tileType.OBJ_ENEMY_SLIME,
        tileType.OBJ_ENEMY_TURTLE,
        tileType.OBJ_ENEMY_ROCKLION,
        tileType.OBJ_ENEMY_TARGET,
        tileType.OBJ_ENEMY_CAMEL,
        tileType.OBJ_ENEMY_HANK,
        tileType.OBJ_ENEMY_NPC_FAIRY_TOMI,
        tileType.OBJ_ENEMY_NPC_FAIRY_KAITIE,
        tileType.OBJ_ENEMY_NPC_FAIRY_SABLE,
        tileType.OBJ_ENEMY_NPC_FAIRY_BEAN,
        tileType.OBJ_ENEMY_NPC_FAIRY_DACC,
        tileType.OBJ_ENEMY_NPC_FAIRY_KIKI,
        tileType.OBJ_ENEMY_NPC_FAIRY_BOUBA,
        tileType.OBJ_ENEMY_NPC_FAIRY_BARRY,
        tileType.OBJ_ENEMY_NPC_HYUT,
        tileType.OBJ_ENEMY_NPC_GREAT_DEJAY_TREE,
        tileType.OBJ_ENEMY_NPC_LOOT,
        tileType.OBJ_ENEMY_NPC_DORIA,
        tileType.OBJ_ENEMY_NPC_KING_DONUT,
        tileType.OBJ_ENEMY_NPC_MEGA_PULSE,
        tileType.OBJ_ENEMY_NPC_CHO,
        tileType.OBJ_ENEMY_NPC_TRASH_MAN,
        tileType.OBJ_ENEMY_NPC_EMBER_DEMON,
        tileType.OBJ_ENEMY_NPC_THE_MAYOR,
        tileType.OBJ_ENEMY_NPC_FREDWARD,
    ],
    [
        tileType.DELETE,
        tileType.OBJ_SCENERY_SHOP_BOMB,
        tileType.OBJ_SCENERY_SHOP_HEART_CONTAINER,
        tileType.OBJ_SCENERY_SHOP_HEART,
        tileType.OBJ_SCENERY_CAVE,
        tileType.OBJ_SCENERY_CAVE_2,
        tileType.OBJ_SCENERY_CAVE_3,
        tileType.OBJ_SCENERY_STAIRS,
        tileType.OBJ_SCENERY_ITEM_SHOP,
        tileType.OBJ_SCENERY_MAYORS_HOUSE,
        tileType.OBJ_SCENERY_HOUSE,
        tileType.OBJ_SCENERY_TURNTABLE,
        tileType.OBJ_SCENERY_SIGNPOST,
        tileType.OBJ_SCENERY_WARP_PAD,
        tileType.OBJ_SCENERY_FOUNTAIN,
        tileType.OBJ_SCENERY_STATUE,
        tileType.OBJ_SCENERY_CRYSTAL,
        tileType.OBJ_SCENERY_TOMBSTONE,
        tileType.OBJ_SCENERY_FLOWER_1,
        tileType.OBJ_SCENERY_FLOWER_2,
        tileType.OBJ_SCENERY_FLOWER_3,
        tileType.OBJ_SCENERY_FLOWER_4,
        tileType.OBJ_SCENERY_FLOWER_5,
        tileType.OBJ_SCENERY_FLOWER_6,
        tileType.OBJ_SCENERY_GREAT_FAIRY,
        tileType.OBJ_SCENERY_GREAT_FAIRIES,
        tileType.OBJ_SCENERY_SM_FOUNTAIN_L,
        tileType.OBJ_SCENERY_SM_FOUNTAIN_R,
        tileType.OBJ_SCENERY_27,
        tileType.OBJ_SCENERY_28,
        tileType.OBJ_SCENERY_29,
        tileType.OBJ_SCENERY_30,
        tileType.OBJ_SCENERY_31,
    ],
]


class tile:
    def __init__(self):
        self.background: tileType = tileType.BG_FLOOR_GRASS
        self.object: tileType = tileType.EMPTY
        self.objectId: int = -1

    def setBg(self, bg: tileType):
        self.background = bg

    def setObj(self, obj: tileType, id: int):
        self.object = obj
        self.objectId = id
