#ifndef _MODE_RAY_H_
#define _MODE_RAY_H_

//==============================================================================
// Includes
//==============================================================================

#include "swadge.h"
#include "fp_math.h"
#include "esp_random.h"
#include "credits_utils.h"
#include "cutscene.h"

//==============================================================================
// Defines
//==============================================================================

/** Time, in microseconds, to lock out buttons after showing dialog, death, or credits */
#define RAY_BUTTON_LOCKOUT_US 1000000

/** The player's starting max health */
#define GAME_START_HEALTH 3

/** Microseconds per effect when standing in lava or on heal */
#define US_PER_FLOOR_EFFECT 500000

/** The number of bullets tracked at a given point in time */
#define MAX_RAY_BULLETS 32

/** The blink time for pause and dialog items */
#define BLINK_US 500000

/**
 * @brief Helper macro to check if a cell is of a given type
 * The type is the top three bits of the type
 *
 * @param cell The cell to check
 * @param type The type to check against (top three bits)
 */
#define CELL_IS_TYPE(cell, type) (((cell) & (0xE0)) == (type))

// Bits used for tile type construction, topmost bit
#define BG  0x00
#define OBJ 0x80
// Types of background, next two top bits
#define META  0x00
#define FLOOR 0x20
#define WALL  0x40
#define DOOR  0x60
// Types of objects, next two top bits
#define ITEM    0x00
#define ENEMY   0x20
#define BULLET  0x40
#define SCENERY 0x60

#define ID_MASK 0x1F

// The pixel size of each cell
#define CELL_SIZE 20

// Turntable minigame
#define MAX_NOTES_PER_TURNTABLE 3

//==============================================================================
// Enums
//==============================================================================

/**
 * @brief Tile types. The top three bits are metadata, the bottom five bits are
 * a unique number per that metadata
 */
typedef enum __attribute__((packed))
{
    // Special empty type
    EMPTY = (BG | META | 0),
    // Special delete tile
    DELETE = (BG | META | 1),
    // Floor tiles
    BG_FLOOR_HOLE    = (BG | FLOOR | 0),
    BG_FLOOR_GRASS   = (BG | FLOOR | 1),
    BG_FLOOR_DUNGEON = (BG | FLOOR | 2),
    BG_FLOOR_TOWN    = (BG | FLOOR | 3),
    BG_FLOOR_F1      = (BG | FLOOR | 4),
    BG_FLOOR_F2      = (BG | FLOOR | 5),
    BG_FLOOR_F3      = (BG | FLOOR | 6),
    BG_FLOOR_F4      = (BG | FLOOR | 7),
    BG_FLOOR_F5      = (BG | FLOOR | 8),
    BG_FLOOR_F6      = (BG | FLOOR | 9),
    BG_FLOOR_10      = (BG | FLOOR | 10),
    BG_FLOOR_11      = (BG | FLOOR | 11),
    BG_FLOOR_12      = (BG | FLOOR | 12),
    BG_FLOOR_13      = (BG | FLOOR | 13),
    BG_FLOOR_14      = (BG | FLOOR | 14),
    BG_FLOOR_15      = (BG | FLOOR | 15),
    BG_FLOOR_16      = (BG | FLOOR | 16),
    BG_FLOOR_17      = (BG | FLOOR | 17),
    BG_FLOOR_18      = (BG | FLOOR | 18),
    BG_FLOOR_19      = (BG | FLOOR | 19),
    BG_FLOOR_20      = (BG | FLOOR | 20),
    BG_FLOOR_21      = (BG | FLOOR | 21),
    BG_FLOOR_22      = (BG | FLOOR | 22),
    BG_FLOOR_23      = (BG | FLOOR | 23),
    BG_FLOOR_24      = (BG | FLOOR | 24),
    BG_FLOOR_25      = (BG | FLOOR | 25),
    BG_FLOOR_26      = (BG | FLOOR | 26),
    BG_FLOOR_27      = (BG | FLOOR | 27),
    BG_FLOOR_28      = (BG | FLOOR | 28),
    BG_FLOOR_29      = (BG | FLOOR | 29),
    BG_FLOOR_30      = (BG | FLOOR | 30),
    BG_FLOOR_31      = (BG | FLOOR | 31),
    // Wall tiles
    BG_WALL_TARGET     = (BG | WALL | 0),
    BG_WALL_TREES      = (BG | WALL | 1),
    BG_WALL_DUNGEON_H  = (BG | WALL | 2),
    BG_WALL_DUNGEON_V  = (BG | WALL | 3),
    BG_WALL_DUNGEON_UL = (BG | WALL | 4),
    BG_WALL_DUNGEON_UR = (BG | WALL | 5),
    BG_WALL_DUNGEON_DR = (BG | WALL | 6),
    BG_WALL_DUNGEON_DL = (BG | WALL | 7),
    BG_WALL_BOX        = (BG | WALL | 8),
    BG_WALL_WATER      = (BG | WALL | 9),
    BG_WALL_FENCE      = (BG | WALL | 10),
    BG_WALL_K0         = (BG | WALL | 11),
    BG_WALL_K1         = (BG | WALL | 12),
    BG_WALL_K2         = (BG | WALL | 13),
    BG_WALL_K3         = (BG | WALL | 14),
    BG_WALL_K4         = (BG | WALL | 15),
    BG_WALL_K5         = (BG | WALL | 16),
    BG_WALL_TOWN_H     = (BG | WALL | 17),
    BG_WALL_TOWN_V     = (BG | WALL | 18),
    BG_WALL_TOWN_UL    = (BG | WALL | 19),
    BG_WALL_TOWN_UR    = (BG | WALL | 20),
    BG_WALL_TOWN_DR    = (BG | WALL | 21),
    BG_WALL_TOWN_DL    = (BG | WALL | 22),
    BG_WALL_23         = (BG | WALL | 23),
    BG_WALL_24         = (BG | WALL | 24),
    BG_WALL_25         = (BG | WALL | 25),
    BG_WALL_26         = (BG | WALL | 26),
    BG_WALL_27         = (BG | WALL | 27),
    BG_WALL_28         = (BG | WALL | 28),
    BG_WALL_29         = (BG | WALL | 29),
    BG_WALL_30         = (BG | WALL | 30),
    BG_WALL_31         = (BG | WALL | 31),
    // Door tiles
    BG_DOOR_BUSH          = (BG | DOOR | 0),
    BG_DOOR_CRACK_H       = (BG | DOOR | 1),
    BG_DOOR_CRACK_V       = (BG | DOOR | 2),
    BG_DOOR_R_KEY_LOCKED  = (BG | DOOR | 3),
    BG_DOOR_ROCKS         = (BG | DOOR | 4),
    BG_DOOR_SCRIPT_LOCKED = (BG | DOOR | 5),
    BG_DOOR_G_KEY_LOCKED  = (BG | DOOR | 6),
    BG_DOOR_B_KEY_LOCKED  = (BG | DOOR | 7),
    BG_DOOR_K_KEY_LOCKED  = (BG | DOOR | 8),
    BG_DOOR_DUNGEON       = (BG | DOOR | 9),
    BG_DOOR_TREES         = (BG | DOOR | 10),
    BG_DOOR_ROCKS_DUNGEON = (BG | DOOR | 11),
    BG_DOOR_12            = (BG | DOOR | 12),
    BG_DOOR_13            = (BG | DOOR | 13),
    BG_DOOR_14            = (BG | DOOR | 14),
    BG_DOOR_15            = (BG | DOOR | 15),
    BG_DOOR_16            = (BG | DOOR | 16),
    BG_DOOR_17            = (BG | DOOR | 17),
    BG_DOOR_18            = (BG | DOOR | 18),
    BG_DOOR_19            = (BG | DOOR | 19),
    BG_DOOR_20            = (BG | DOOR | 20),
    BG_DOOR_21            = (BG | DOOR | 21),
    BG_DOOR_22            = (BG | DOOR | 22),
    BG_DOOR_23            = (BG | DOOR | 23),
    BG_DOOR_24            = (BG | DOOR | 24),
    BG_DOOR_25            = (BG | DOOR | 25),
    BG_DOOR_26            = (BG | DOOR | 26),
    BG_DOOR_27            = (BG | DOOR | 27),
    BG_DOOR_28            = (BG | DOOR | 28),
    BG_DOOR_29            = (BG | DOOR | 29),
    BG_DOOR_30            = (BG | DOOR | 30),
    BG_DOOR_31            = (BG | DOOR | 31),
    // Self and Enemies
    OBJ_ENEMY_CAMEL     = (OBJ | ENEMY | 0),
    OBJ_ENEMY_BOX       = (OBJ | ENEMY | 1),
    OBJ_ENEMY_ELEPHANT  = (OBJ | ENEMY | 2),
    OBJ_ENEMY_BANANAROK = (OBJ | ENEMY | 3),
    // Forest NPCs
    OBJ_ENEMY_NPC_FAIRY_KAITIE     = (OBJ | ENEMY | 4),
    OBJ_ENEMY_NPC_FAIRY_SABLE      = (OBJ | ENEMY | 5),
    OBJ_ENEMY_NPC_FAIRY_BEAN       = (OBJ | ENEMY | 6),
    OBJ_ENEMY_NPC_FAIRY_DACC       = (OBJ | ENEMY | 7),
    OBJ_ENEMY_NPC_FAIRY_KIKI       = (OBJ | ENEMY | 8),
    OBJ_ENEMY_NPC_FAIRY_BOUBA      = (OBJ | ENEMY | 9),
    OBJ_ENEMY_NPC_FAIRY_BARRY      = (OBJ | ENEMY | 10),
    OBJ_ENEMY_NPC_HYUT             = (OBJ | ENEMY | 11),
    OBJ_ENEMY_NPC_GREAT_DEJAY_TREE = (OBJ | ENEMY | 12),
    // Field NPCs
    OBJ_ENEMY_NPC_LOOT  = (OBJ | ENEMY | 13),
    OBJ_ENEMY_NPC_DORIA = (OBJ | ENEMY | 14),
    // Town NPCs
    OBJ_ENEMY_NPC_KING_DONUT  = (OBJ | ENEMY | 15),
    OBJ_ENEMY_NPC_MEGA_PULSE  = (OBJ | ENEMY | 16),
    OBJ_ENEMY_NPC_CHO         = (OBJ | ENEMY | 17),
    OBJ_ENEMY_NPC_TRASH_MAN   = (OBJ | ENEMY | 18),
    OBJ_ENEMY_NPC_EMBER_DEMON = (OBJ | ENEMY | 19),
    OBJ_ENEMY_NPC_THE_MAYOR   = (OBJ | ENEMY | 20),
    OBJ_ENEMY_NPC_FREDWARD    = (OBJ | ENEMY | 21),
    // Enemies
    OBJ_ENEMY_GOOSE          = (OBJ | ENEMY | 22),
    OBJ_ENEMY_NINJA          = (OBJ | ENEMY | 23),
    OBJ_ENEMY_BAT            = (OBJ | ENEMY | 24),
    OBJ_ENEMY_OWL            = (OBJ | ENEMY | 25),
    OBJ_ENEMY_SLIME          = (OBJ | ENEMY | 26),
    OBJ_ENEMY_TURTLE         = (OBJ | ENEMY | 27),
    OBJ_ENEMY_ROCKLION       = (OBJ | ENEMY | 28),
    OBJ_ENEMY_TARGET         = (OBJ | ENEMY | 29),
    OBJ_ENEMY_HANK           = (OBJ | ENEMY | 30),
    OBJ_ENEMY_NPC_FAIRY_TOMI = (OBJ | ENEMY | 31),
    // Item pickups
    OBJ_ITEM_EWI             = (OBJ | ITEM | 0),
    OBJ_ITEM_BOMB            = (OBJ | ITEM | 1),
    OBJ_ITEM_BOOTS           = (OBJ | ITEM | 2),
    OBJ_ITEM_SHIELD          = (OBJ | ITEM | 3),
    OBJ_ITEM_BOW             = (OBJ | ITEM | 4),
    OBJ_ITEM_BOOMERANG       = (OBJ | ITEM | 5),
    OBJ_ITEM_TURNTABLES      = (OBJ | ITEM | 6),
    OBJ_ITEM_LULLABY_D1      = (OBJ | ITEM | 7),
    OBJ_ITEM_HEART           = (OBJ | ITEM | 8),
    OBJ_ITEM_MPOINT_1        = (OBJ | ITEM | 9),
    OBJ_ITEM_MPOINT_5        = (OBJ | ITEM | 10),
    OBJ_ITEM_MPOINT_10       = (OBJ | ITEM | 11),
    OBJ_ITEM_MPOINT_20       = (OBJ | ITEM | 12),
    OBJ_ITEM_R_KEY           = (OBJ | ITEM | 13),
    OBJ_ITEM_G_KEY           = (OBJ | ITEM | 14),
    OBJ_ITEM_B_KEY           = (OBJ | ITEM | 15),
    OBJ_ITEM_K_KEY           = (OBJ | ITEM | 16),
    OBJ_ITEM_HEART_CONTAINER = (OBJ | ITEM | 17),
    OBJ_ITEM_HEART_EMPTY     = (OBJ | ITEM | 18),
    OBJ_ITEM_LULLABY_D3      = (OBJ | ITEM | 19),
    OBJ_ITEM_20              = (OBJ | ITEM | 20),
    OBJ_ITEM_21              = (OBJ | ITEM | 21),
    OBJ_ITEM_22              = (OBJ | ITEM | 22),
    OBJ_ITEM_23              = (OBJ | ITEM | 23),
    OBJ_ITEM_24              = (OBJ | ITEM | 24),
    OBJ_ITEM_25              = (OBJ | ITEM | 25),
    OBJ_ITEM_26              = (OBJ | ITEM | 26),
    OBJ_ITEM_27              = (OBJ | ITEM | 27),
    OBJ_ITEM_28              = (OBJ | ITEM | 28),
    OBJ_ITEM_29              = (OBJ | ITEM | 29),
    OBJ_ITEM_30              = (OBJ | ITEM | 30),
    OBJ_ITEM_START_POINT     = (OBJ | ITEM | 31),
    // Bullets
    OBJ_BULLET_ARROW       = (OBJ | BULLET | 0),
    OBJ_BULLET_BOMB        = (OBJ | BULLET | 1),
    OBJ_BULLET_BOOMERANG   = (OBJ | BULLET | 2),
    OBJ_BULLET_SWORD       = (OBJ | BULLET | 3),
    OBJ_BULLET_SHIELD_0    = (OBJ | BULLET | 4),
    OBJ_BULLET_SHIELD_1    = (OBJ | BULLET | 5),
    OBJ_BULLET_SHIELD_2    = (OBJ | BULLET | 6),
    OBJ_BULLET_SHIELD_3    = (OBJ | BULLET | 7),
    OBJ_BULLET_GHOST_SWORD = (OBJ | BULLET | 8), // Similar to OBJ_BULLET_SWORD, but used when the player doesn't have a
                                                 // sword to open doors and interact with enemies
    OBJ_BULLET_9  = (OBJ | BULLET | 9),
    OBJ_BULLET_10 = (OBJ | BULLET | 10),
    OBJ_BULLET_11 = (OBJ | BULLET | 11),
    OBJ_BULLET_12 = (OBJ | BULLET | 12),
    OBJ_BULLET_13 = (OBJ | BULLET | 13),
    OBJ_BULLET_14 = (OBJ | BULLET | 14),
    OBJ_BULLET_15 = (OBJ | BULLET | 15),
    OBJ_BULLET_16 = (OBJ | BULLET | 16),
    OBJ_BULLET_17 = (OBJ | BULLET | 17),
    OBJ_BULLET_18 = (OBJ | BULLET | 18),
    OBJ_BULLET_19 = (OBJ | BULLET | 19),
    OBJ_BULLET_20 = (OBJ | BULLET | 20),
    OBJ_BULLET_21 = (OBJ | BULLET | 21),
    OBJ_BULLET_22 = (OBJ | BULLET | 22),
    OBJ_BULLET_23 = (OBJ | BULLET | 23),
    OBJ_BULLET_24 = (OBJ | BULLET | 24),
    OBJ_BULLET_25 = (OBJ | BULLET | 25),
    OBJ_BULLET_26 = (OBJ | BULLET | 26),
    OBJ_BULLET_27 = (OBJ | BULLET | 27),
    OBJ_BULLET_28 = (OBJ | BULLET | 28),
    OBJ_BULLET_29 = (OBJ | BULLET | 29),
    OBJ_BULLET_30 = (OBJ | BULLET | 30),
    OBJ_BULLET_31 = (OBJ | BULLET | 31),
    // Scenery
    OBJ_SCENERY_SHOP_BOMB            = (OBJ | SCENERY | 0),
    OBJ_SCENERY_CAVE                 = (OBJ | SCENERY | 1),
    OBJ_SCENERY_STAIRS               = (OBJ | SCENERY | 2),
    OBJ_SCENERY_ITEM_SHOP            = (OBJ | SCENERY | 3),
    OBJ_SCENERY_MAYORS_HOUSE         = (OBJ | SCENERY | 4),
    OBJ_SCENERY_TURNTABLE            = (OBJ | SCENERY | 5),
    OBJ_SCENERY_SIGNPOST             = (OBJ | SCENERY | 6),
    OBJ_SCENERY_WARP_PAD             = (OBJ | SCENERY | 7),
    OBJ_SCENERY_FOUNTAIN             = (OBJ | SCENERY | 8),
    OBJ_SCENERY_SHOP_HEART_CONTAINER = (OBJ | SCENERY | 9),
    OBJ_SCENERY_SHOP_HEART           = (OBJ | SCENERY | 10),
    OBJ_SCENERY_STATUE               = (OBJ | SCENERY | 11),
    OBJ_SCENERY_CRYSTAL              = (OBJ | SCENERY | 12),
    OBJ_SCENERY_TOMBSTONE            = (OBJ | SCENERY | 13),
    OBJ_SCENERY_SIGN                 = (OBJ | SCENERY | 14),
    OBJ_SCENERY_HOUSE                = (OBJ | SCENERY | 15),
    OBJ_SCENERY_GREAT_FAIRY          = (OBJ | SCENERY | 16),
    OBJ_SCENERY_GREAT_FAIRIES        = (OBJ | SCENERY | 17),
    OBJ_SCENERY_SM_FOUNTAIN_L        = (OBJ | SCENERY | 18),
    OBJ_SCENERY_SM_FOUNTAIN_R        = (OBJ | SCENERY | 19),
    OBJ_SCENERY_CAVE_2               = (OBJ | SCENERY | 20),
    OBJ_SCENERY_CAVE_3               = (OBJ | SCENERY | 21),
    OBJ_SCENERY_22                   = (OBJ | SCENERY | 22),
    OBJ_SCENERY_23                   = (OBJ | SCENERY | 23),
    OBJ_SCENERY_24                   = (OBJ | SCENERY | 24),
    OBJ_SCENERY_25                   = (OBJ | SCENERY | 25),
    OBJ_SCENERY_26                   = (OBJ | SCENERY | 26),
    OBJ_SCENERY_27                   = (OBJ | SCENERY | 27),
    OBJ_SCENERY_28                   = (OBJ | SCENERY | 28),
    OBJ_SCENERY_29                   = (OBJ | SCENERY | 29),
    OBJ_SCENERY_30                   = (OBJ | SCENERY | 30),
    OBJ_SCENERY_31                   = (OBJ | SCENERY | 31),
} rayMapCellType_t;

/**
 * @brief Types of events that trigger scripts
 */
typedef enum
{
    SHOOT_OBJS   = 0,  ///< Objects were shot
    KILL         = 1,  ///< Enemies were killed
    GET          = 2,  ///< Items were gotten
    TOUCH        = 3,  ///< Objects were touched
    SHOOT_WALLS  = 4,  ///< Walls were shot
    ENTER        = 5,  ///< Map cells were entered
    TIME_ELAPSED = 6,  ///< Time elapsed
    PLAY         = 7,  ///< A song was played
    OBJ_ENTER    = 8,  ///< An object entered a map cell
    HAVE_THING   = 9,  ///< A thing was had when entering a map
    TURNTABLE    = 10, ///< Start a turntable minigame and execute the script on success
    NUM_IF_OP_TYPES,   ///< The number of IF operation types
} ifOp_t;

/**
 * @brief Types of things that scripts can do
 */
typedef enum
{
    OPEN      = 7,  ///< Open doors
    CLOSE     = 8,  ///< Close doors
    SPAWN     = 9,  ///< Spawn enemies or items
    DESPAWN   = 10, ///< Despawn enemies or items
    DIALOG    = 11, ///< Show a dialog box
    WARP      = 12, ///< Warp to a location on a map
    WIN       = 13, ///< Win the game
    CAMERA    = 14, ///< Move the camera
    SHOP      = 15, ///< Try to buy an object
    GET_THING = 16, ///< Get a thing
    LOCK      = 17, ///< Close doors and lock them
    BGM       = 18, ///< Change the BGM
    SFX       = 19, ///< Play a sound effect
} thenOp_t;

/**
 * @brief A script argument, whether to AND or OR items in a list
 */
typedef enum
{
    AND = 0, ///< All items in the list must happen for the script to trigger
    OR  = 1, ///< Any item in the list may happen for the script to trigger
} andOr_t;

/**
 * @brief A script argument, whether the items in a list are ordered or not
 */
typedef enum
{
    IN_ORDER  = 0, ///< Items in the list must happen in the specific order
    ANY_ORDER = 1, ///< Items in the list may happen in any order
} order_t;

/**
 * @brief A script argument, whether the script repeats after triggering or not
 */
typedef enum
{
    ONCE   = 0, ///< The script only triggers once
    ALWAYS = 1, ///< The script resets after triggering
} repeat_t;

typedef enum
{
    LULLABY               = 0,    ///< Doria's Lullaby
    SAINTS                = 1,    ///< When the Saints Go Marching In
    _34518                = 2,    ///< 34518
    FLINTSTONES           = 3,    ///< Meet the Flintstones
    HOT_CROSS_BUNS        = 4,    ///< Hot Cross Buns
    RING_AROUND_THE_ROSIE = 5,    ///< Ring Around the Rosie
    SHAVE_AND_A_HAIRCUT   = 6,    ///< Shave and a Haircut
    ZELDAS_LULLABY        = 7,    ///< Zelda's Lullaby
    NO_SONG               = 0xFF, ///< No song. Zero was taken...
} songType_t;

typedef enum
{
    MAYOR_HOUSE_TRIGGER = 0,
} thing_t;

typedef enum
{
    NO_KEY,   ///< Key was not picked up
    KEY,      ///< Key was picked up and not used yet
    OPEN_KEY, ///< Key was both picked up and used
} rayKeyState_t;

/**
 * @brief The different screens that can be displayed
 */
typedef enum
{
    RAY_MENU,          ///< The main menu is being shown
    RAY_GAME,          ///< The game loop is being shown
    RAY_INSTRUMENT,    ///< An instrument is being played
    RAY_TURNTABLE,     ///< The Turntable minigame
    RAY_SHOP_DIALOG,   ///< A shop dialog is being shown
    RAY_DIALOG,        ///< A dialog box is being shown
    RAY_PAUSE,         ///< The pause menu is being shown
    RAY_WARP_SCREEN,   ///< The warp screen animation is being shown
    RAY_DEATH_SCREEN,  ///< The player has died
    RAY_CREDITS,       ///< Showing the credits for the game
    RAY_CUTSCENE,      ///< A cutscene (similar to RAY_DIALOG)
    RAY_SPLASH_SCREEN, ///< A picture shown after credits
} rayScreen_t;

/**
 * @brief The different pause screens that can be displayed
 */
typedef enum
{
    RP_LOCAL_MAP,         ///< The map the player is currently in
    RP_CONTROLS_REMINDER, ///< A reminder for all controls
    RP_SONG_REMINDER,     ///< A reminder how to play the song
    RP_NUM_SCREENS,       ///< The number of pause screens
} rayPauseScreen_t;

/**
 * @brief Enum for visited tiles
 */
typedef enum __attribute__((packed))
{
    NOT_VISITED,      ///< This map tile has not been visited
    VISITED,          ///< This map tile has been visited
    SCRIPT_DOOR_OPEN, ///< This map tile has been visited and has a permanently-open door
} rayTileState_t;

/**
 * @brief Enum for map styling
 */
typedef enum
{
    MS_FOREST,
    MS_FIELD,
    MS_DUNGEON,
    MS_TOWN,
    MS_BUILDING,
} mapStyle_t;

typedef enum
{
    TQ_LED_NONE,
    TQ_LED_SWORD,
    TQ_LED_JUMP,
    TQ_LED_BOMB,
    TQ_LED_ARROW,
    TQ_LED_BOOMERANG,
} rayLedAnim_t;

//==============================================================================
// Structs
//==============================================================================

/**
 * @brief A script argument, coordinates in the map
 */
typedef struct
{
    uint8_t x; ///< The X coordinate
    uint8_t y; ///< The Y coordinate
} rayMapCoordinates_t;

/**
 * @brief A script argument, some object that should be spawned
 */
typedef struct
{
    rayMapCellType_t type;   ///< The type of object to spawn
    rayMapCoordinates_t pos; ///< Where to spawn the object
    uint8_t id;              ///< The ID of the spawned object
} raySpawn_t;

/**
 * @brief A script. This has some condition that triggers it (if) and some event
 * that occurs when it is triggered (then). The trigger and event both have
 * arguments stored in a union
 */
typedef struct
{
    bool isActive;         ///< true if the script is active, false if it is not
    int32_t resetTimerSec; ///< Timer to not re-trigger the script immediately
    ifOp_t ifOp;           ///< The type of condition that triggers the script
    /// A union of arguments for the condition that triggers the script
    union
    {
        uint32_t time; ///< A time in ms
        /// A struct of arguments which is a list of IDs
        struct
        {
            andOr_t andOr;      ///< Whether or not the IDs in the list should be AND'd or OR'd
            order_t order;      ///< Whether or not the order of IDs in the list matters
            repeat_t oneTime;   ///< Whether or not the script triggers once or repeatedly
            uint8_t numIds;     ///< The number of IDs in the list
            uint8_t* ids;       ///< A list of IDs
            bool* idsTriggered; ///< A list of triggered IDs
        } idList;
        /// A struct of arguments which is a list of map cells
        struct
        {
            andOr_t andOr;              ///< Whether or not the cells in the list should be AND'd or OR'd
            order_t order;              ///< Whether or not the order of cells in the list matters
            repeat_t oneTime;           ///< Whether or not the script triggers once or repeatedly
            uint8_t numCells;           ///< The number of cells in the list
            rayMapCoordinates_t* cells; ///< A list of cells
            bool* cellsTriggered;       ///< A list of triggered cells
        } cellList;
        /// A struct for arguments when playing a song
        struct
        {
            /* data */
            songType_t song;            ///< The song played
            uint8_t numCells;           ///< The number of cells in the list (should be 2)
            rayMapCoordinates_t* cells; ///< A list of cells
        } playSong;
        /// A struct for arguments when objects enter cells
        struct
        {
            uint8_t numIds;             ///< The number of IDs in the list
            uint8_t* ids;               ///< A list of IDs
            uint8_t numCells;           ///< The number of cells in the list
            rayMapCoordinates_t* cells; ///< A list of cells
            uint8_t* idsOnCells;        ///< The list of which ID is on which cell
            repeat_t oneTime;           ///< Whether or not the script triggers once or repeatedly
        } idCellList;
        /// A struct for arguments when having a thing
        struct
        {
            thing_t thing; ///< The thing to check if the player has
        } haveThing;
        /// A struct for arguments when using turntables
        struct
        {
            uint8_t numIds; ///< The number of IDs in the list
            uint8_t* ids;   ///< A list of IDs
        } turntableList;
    } ifArgs;

    thenOp_t thenOp; ///< The type of event that happens
    /// A union of arguments for the event that the script triggers
    union
    {
        /// A struct of arguments which is a list of cells
        struct
        {
            uint8_t numCells;           ///< The number of cells in the list
            rayMapCoordinates_t* cells; ///< A list of cells
        } cellList;

        /// A struct of arguments which is a list of spawns
        struct
        {
            uint8_t numSpawns;  ///< The number of spawns in the list
            raySpawn_t* spawns; ///< A list of spawns
        } spawnList;

        /// A struct of arguments which is a list of IDs
        struct
        {
            uint8_t numIds; ///< The number of IDs in the list
            uint8_t* ids;   ///< A list of IDs
        } idList;

        char* text; ///< Text to be displayed

        /// A struct of arguments which is a map and cell destination to warp to
        struct
        {
            uint8_t mapId;           ///< The map ID to warp to
            rayMapCoordinates_t pos; ///< The position to warp to
        } warpDest;

        /// A single cell
        rayMapCoordinates_t cell;

        struct
        {
            uint8_t cost;         ///< The cost of the object
            rayMapCellType_t obj; ///< The object to buy
        } shop;

        struct
        {
            thing_t thing; ///< The thing to get
        } getThing;

        struct
        {
            cnfsFileIdx_t file;
        } midi;

    } thenArgs;

} rayScript_t;

/**
 * @brief A single map cell
 */
typedef struct
{
    rayMapCellType_t type;     ///< The type of this cell
    rayMapCellType_t doorType; ///< The door type of this cell, while the current type may be floor
    q8_8 doorOpen;             ///< A timer for this cell, if it happens to be a door
    int8_t openingDirection;   ///< If the door is opening or closing
    uint8_t swordSwingId;      ///< The ID of the last sword swing to hit this cell
} rayMapCell_t;

/**
 * @brief An entire map
 */
typedef struct
{
    uint32_t w;                   ///< The width of the map
    uint32_t h;                   ///< The height of the map
    rayMapCell_t** tiles;         ///< A 2D array of tiles in the map
    rayTileState_t* visitedTiles; ///< A 1D array of all the visited tiles in the map, row-order
    list_t crackedWalls;          ///< A list of cracked walls to check bombs against
} rayMap_t;

typedef struct
{
    cnfsFileIdx_t mapFile;  ///< The map to load
    cnfsFileIdx_t bgmFile;  ///< The BGM for this map
    cnfsFileIdx_t bgmFile2; ///< The BGM for this map
    mapStyle_t style;       ///< The style for this map
    const char* name;       ///< The name of this map
    const char* visitedKey; ///< The NVS key to store which tiles have been visited on this map
} rayMapMetadata_t;

/**
 * @brief A texture with a name
 */
typedef struct
{
    cnfsFileIdx_t fIdx; ///< The file index of the texture
    wsg_t texture;      ///< An image used as a texture
} loadedTexture_t;

/**
 * @brief Common data for all objects in a map
 */
typedef struct
{
    wsg_t* sprite; ///< The current sprite for this object
    q24_8 posX;    ///< The X position of this object
    q24_8 posY;    ///< The Y position of this object
    union
    {
        q24_8 radius; ///< The radius of this object
        struct
        {
            q24_8 w; ///< Bounding box width
            q24_8 h; ///< Bounding box height (must be negative when using radius instead of box)
        } box;
    } bound;
    rayMapCellType_t type;     ///< The object's type
    int32_t id;                ///< This object's ID
    bool spriteMirrored;       ///< Whether or not the sprite should be drawn mirrored
    int16_t spriteRotation;    ///< Degrees rotation
    paletteColor_t solidColor; ///< A solid color to draw the sprite as, or cTransparent to ignore
    uint8_t swordSwingId;      ///< The ID of the last sword swing to hit this object
    uint8_t bombId;            ///< The ID of the last bomb to hit this object
    bool shouldDelete;         ///< Flag to remove and free this object from a list
} rayObjCommon_t;

/**
 * @brief Data for a bullet in the map. It has common data and velocity
 */
typedef struct
{
    rayObjCommon_t c; ///< Common object properties
    q24_8 velX;       ///< The X velocity of this bullet
    q24_8 velY;       ///< The Y velocity of this bullet
    q24_8 accX;       ///< The X acceleration of this bullet
    q24_8 accY;       ///< The Y acceleration of this bullet
    int32_t fuseUs;   ///< The fuse timer for a bomb
    bool returnToPlayer;
    int32_t animTimer;
} rayBullet_t;

/* Forward declarations */
struct rayGame;
struct rayEnemy;

typedef bool (*rayEnemyMain_t)(struct rayGame* ray, struct rayEnemy* enemy, uint32_t elapsedUs);
typedef void (*rayEnemyCheckCollision_t)(struct rayGame* ray, struct rayEnemy* enemy, rectangle_t playerInitial,
                                         rectangle_t player, q24_8* deltaX, q24_8* deltaY);
typedef bool (*rayEnemyGetShot_t)(struct rayGame* ray, struct rayEnemy* enemy, rayMapCellType_t bullet,
                                  rayBullet_t* bData);
typedef rayMapCellType_t (*rayEnemyDropAfterDeath_t)(void);

/**
 * @brief Data for an enemy in the map. It has common data, state tracking, and textures
 */
typedef struct rayEnemy
{
    // Common Variables
    rayObjCommon_t c;    ///< Common object properties
    int32_t health;      ///< The enemy's health
    wsg_t* portrait;     ///< Portrait used for scripts
    int32_t iFrameTimer; ///< Timer for invincibility frames
    void* state;         ///< Enemy specific state
    // Function Pointers
    rayEnemyMain_t mainFn;                     ///< The main function for this enemy, handles gameplay logic
    rayEnemyCheckCollision_t collisionFn;      ///< A function called to check if the player collides with an enemy
    rayEnemyGetShot_t getShotFn;               ///< A function called when the enemy is hit with something
    rayEnemyDropAfterDeath_t dropAfterDeathFn; ///< A function called after the enemy dies to drop an item
} rayEnemy_t;

/**
 * @brief Data for persistent items like keys or heart pieces
 */
typedef struct __attribute__((packed))
{
    uint8_t objId   : 8; // 8 bits means IDs up to 256 per map
    uint8_t type    : 5; // Item type, basically rayMapCellType_t with (OBJ | ITEM) stripped off
    uint8_t mapId   : 4; // 4 bits means up to 16 maps
    bool keyUsed    : 1; // 1 bit boolean, was this key used?
    bool occupied   : 1; // 1 bit boolean, is this slot occupied?
    uint8_t padding : 6; // Padding to get to three bytes
} invItem_t;

/**
 * @brief The player's inventory
 */
typedef struct
{
    // Persistent items like keys, heart pieces, etc.
    invItem_t items[64]; // No more than 64 keys, heart pieces, etc. for the game
    // Persistent inventory items
    bool haveEwiOfTime;
    bool haveBombs;
    bool haveJumpBoots;
    bool haveShield;
    bool haveBow;
    bool haveBoomerang;
    bool haveTurntables;
    bool haveDoriasLullabyD1; // Get this after Dungeon 1 (how to play the song)
    bool haveDoriasLullabyD3; // Get this after Dungeon 3 (know that it opens the fountain)
    bool haveMayorHouseTrigger;
    bool haveShopHeartHolder;
} rayInventory_t;

/**
 * @brief A struct with all the player information saved to NVM
 */
typedef struct
{
    q24_8 posX;          ///< The player's X position
    q24_8 posY;          ///< The player's Y position
    q24_8 dirX;          ///< The player's X direction
    q24_8 dirY;          ///< The player's Y direction
    vec_t cameraTarget;  ///< The target position of the 2D camera
    bool cameraScripted; ///< True if the camera is controlled by scripts, false to free-roam
    bool drawGame;       ///< False to draw black, true to draw the game
    int32_t mapId;       ///< The ID of the current map
    // Current status
    int32_t health;          ///< The player's current health
    int32_t maxHealth;       ///< The player's current max health.
    rayInventory_t i;        ///< All the players items
    uint32_t mpoints;        ///< Currency
    uint32_t cutsceneViewed; ///< Cutscenes viewed
} rayPlayer_t;

/**
 * @brief A struct with all the player information NOT saved to NVM
 */
typedef struct
{
    int32_t swordAngle;
    int32_t swordTimerUs;
    bool swordActive;
    uint8_t swordSwingId; ///< An ID to not double-hit stuff when swinging

    int32_t shieldZone;
    int32_t shieldTimerUs;
    bool shieldTouched;

    struct touchState
    {
        int32_t initialTouchPos;
        int32_t lastTouchPos;
        bool drawingBow;
        bool settingBomb;
    } ts;

    q24_8 jumpPos;
    q24_8 jumpVel;

    vec_t lastGoodCell;          ///< The last known good cell, used for moving after falling into a hole
    int32_t fallTimerUs;         ///< Timer for falling down a hole
    int32_t fallRotationTimerUs; ///< Timer for animating falling down a hole
    int32_t fallAngle;           ///< Angle for fall animation

    bool pbaDown;           ///< If PB_A is down, used to differentiate short and long presses
    uint32_t pbaDownTimeUs; ///< The time PB_A has been held down

    vec_q24_8 vel;     ///< An extra player velocity, usually from getting bumped
    int32_t bumpTimer; ///< A timer to apply vel to the player

    int32_t iFrameTimer; ///< A timer for invincibility frames, greater than 0 when invincible

    wsg_t* sprite;
    wsg_t* spritesTomi[4];
    wsg_t* spritesHyut[8][3];
    wsg_t* ewiOfTime;
    int32_t animTimer;
    int32_t spriteIdx;
    int32_t spriteCycleIdx;

    /// @brief A mask of keys held for the current map
    struct
    {
        bool r_key;
        bool g_key;
        bool b_key;
        bool k_key;
    } keyMask;

    bool firstShopVisit; ///< For Fredward's dialog, if this is the first time the player visits the shop
    bool itemPurchased;  ///< For Fredward's dialog, if the player purchased an item in the current map

    bool isTomi;      ///< True if the player is currently Tomi, false if Hyut
    int16_t bob;      ///< A Y offset bob to apply to Tomi sprites
    bool bobUp;       ///< The direction of Tomi's bob
    bool facingRight; ///< The direction Tomi is facing;
} rayPlayerState_t;

typedef struct
{
    uint32_t noteHistory;       ///< Notes are 0-7 (3 bits) and invalid (4th bit) so this stores a history of 8 notes
    uint32_t numNotesPlayed;    ///< A count of notes played, used during the tutorial
    const char* lastPlayedSong; ///< Text indicating the last song played
    int8_t lTouchZone;          ///< The current left touch zone, or -1
    int8_t rTouchZone;          ///< The current right touch zone, or -1
    uint8_t notesActive;        ///< Bitmask of actively played notes
    bool reprisePlaying;        ///< True if the reprise is playing, false otherwise
} rayInstrumentState_t;

typedef struct
{
    rayScript_t* turntableScript; ///< The script to execute after the turntable minigame
    uint32_t scoreTimer;
    int32_t score;

    int64_t nextNoteSpawnUs;
    uint8_t nextNoteSpawnSide;

    uint32_t bgmOriginalTempo;
    float bgmTimeScale;

    struct
    {
        linearTouch_t touch;
        linearTouch_t previousTouch;
        int64_t recordUs; ///< Rotation time of record
        int16_t catcherAngle;

        struct
        {
            uint16_t angle;
            float distance;    ///< Distance from the center of the note to the center of the turntable
            int64_t hitTimeUs; ///< Time remaining for the hit image to display
            int8_t wsgIdx;
        } notes[MAX_NOTES_PER_TURNTABLE];
    } tables[2];

    struct
    {
        wsg_t turntable;
        wsg_t recordGrooves;
        wsg_t knobs;
        wsg_t knobsMirrored;
        wsg_t notes[2];
        wsg_t noteHit;
        wsg_t meterCorner;
    } wsg;
} rayTurntableState_t;

/**
 * @brief The entire game state
 *
 */
typedef struct rayGame
{
    rayScreen_t screen;           ///< The current screen being shown
    rayPauseScreen_t pauseScreen; ///< The current pause screen being shown

    menu_t* menu;                   ///< The main menu
    menuZorldoRenderer_t* renderer; ///< Renderer for the menu
    bool wasReset;                  ///< Flag to return to the main menu after wiping NVM

    rayMap_t map;      ///< The loaded map
    int32_t doorTimer; ///< A timer used to open doors

    vec_t camera;        ///< The position of the 2D camera
    int32_t cameraTimer; ///< A timer to move the camera from current to target positions

    rayPlayer_t p;       ///< All the player's state, loaded from NVM
    rayPlayerState_t ps; ///< All the player's temporary state

    int32_t warpDestMapId; ///< The ID of the current map
    q24_8 warpDestPosX;    ///< The player's X position
    q24_8 warpDestPosY;    ///< The player's Y position
    int32_t warpTimerUs;   ///< Timer to display warp screen
    wsg_t warpBg;          ///< Background for the warp screen

    bool shouldShowCredits; ///< Set to true to show credits from the game

    rayBullet_t bullets[MAX_RAY_BULLETS]; ///< A list of all bullets
    list_t enemies;                       ///< A list of all enemies (moves, can be shot)
    list_t scenery;                       ///< A list of all scenery (doesn't move, can be shot)
    list_t items;                         ///< A list of all items (doesn't move, can be shot)

    uint32_t btnState; ///< The current button state

    list_t loadedTextures;    ///< A list of all currently loaded textures
    wsg_t* typeToTexMap[256]; ///< A map of rayMapCellType_t to texture

    const char* dialogText;     ///< A pointer to the current dialog text
    const char* nextDialogText; ///< A pointer to the next dialog text, if it doesn't fit in one box
    wsg_t* dialogPortrait;      ///< A portrait to draw above the dialog text

    int32_t btnLockoutUs; ///< A timer to block buttons when first showing a dialog
    int32_t blinkTimer;   ///< A timer to blink things on the pause menu
    bool blink;           ///< Boolean for two draw states on the pause menu
    wsg_t* lullaby_notes; ///< Notes displayed on the pause screen

    list_t scripts[NUM_IF_OP_TYPES]; ///< An array of lists of scripts
    uint32_t scriptTimer;            ///< A microsecond timer to check for time based scripts
    uint32_t secondsSinceStart;      ///< The number of seconds since this map was loaded
    bool forceExecute;               ///< A flag to force execution of a script
    rayScript_t* spawnToExecute;     ///< The next spawn script to execute

    midiFile_t* map_bgm;
    bool playingBgm1;
    midiFile_t sfx_door_open;   ///< SFX when a door opens
    midiFile_t sfx_e_damage;    ///< SFX when an enemy takes damage
    midiFile_t sfx_e_dead;      ///< SFX when an enemy dies
    midiFile_t sfx_p_damage;    ///< SFX when the player takes damage
    midiFile_t sfx_p_arrow;     ///< SFX when an arrow is shot
    midiFile_t sfx_p_bomb;      ///< SFX when a bomb explodes
    midiFile_t sfx_p_boomerang; ///< SFX when a boomerang is thrown
    midiFile_t sfx_item_get;    ///< SFX when an item is obtained
    midiFile_t sfx_game_over;   ///< SFX when the game is over
    midiFile_t sfx_stupee;      ///< SFX when you pick up a stupee
    midiFile_t sfx_heart;       ///< SFX when you pick up a heart
    midiFile_t sfx_gem_hit;     ///< SFX when hitting a gem

    midiFile_t song_lullaby_first;         ///<
    midiFile_t song_lullaby_short;         ///<
    midiFile_t song_lullaby_reprise;       ///<
    midiFile_t song_saints;                ///<
    midiFile_t song_34518;                 ///<
    midiFile_t song_flintstones;           ///<
    midiFile_t song_hot_cross_buns;        ///<
    midiFile_t song_ring_around_the_rosie; ///<
    midiFile_t song_shave_and_a_haircut;   ///<
    midiFile_t song_zeldas_lullaby;        ///<

    midiFile_t bgm_adventure_awaits;
    midiFile_t bgm_combat;
    midiFile_t bgm_crypt;
    midiFile_t bgm_dorias_theme;
    midiFile_t bgm_dream_1;
    midiFile_t bgm_dream_2;
    midiFile_t bgm_dream_3;
    midiFile_t bgm_dream_denied;
    midiFile_t bgm_dungeon_clear;
    midiFile_t bgm_dungeon_intro;
    midiFile_t bgm_dungeon_loop_1;
    midiFile_t bgm_dungeon_loop_2;
    midiFile_t bgm_dungeon_loop_3;
    midiFile_t bgm_fairy_glen;
    midiFile_t bgm_fredward;
    midiFile_t bgm_gaylordia;
    midiFile_t bgm_great_dejay_tree;
    midiFile_t bgm_great_fairies;
    midiFile_t bgm_hank_waddledorf;
    midiFile_t bgm_hyut_encounter;
    midiFile_t bgm_loot;
    midiFile_t bgm_mayors_house;
    midiFile_t bgm_overture;
    midiFile_t bgm_secluded_forest;

    int32_t ledTimer;          ///< A timer to change LED hue
    bool ledLowHealth;         ///< True to show low health pulse, false otherwise
    int32_t ledLowHealthTimer; ///< A timer for low health pulse
    uint16_t ledLowHealthVal;  ///< The value for the low health pulse
    rayLedAnim_t ledAnim;      ///< The current LED animation
    uint32_t ledVar;           ///< Random variable used by LED animations

    credits_t credits; ///< Credits shown when the game is won

    const char* deathText; ///< Text shown on the death screen

    bool instrumentTutorial;          ///< True if the instrument is in tutorial mode, false for free-play
    bool instrumentTutorialAutoPlay;  ///< True if the song is auto-playing in tutorial mode
    uint32_t instrumentAutoPlayTimer; ///< A timer to auto-play the song in the tutorial
    uint32_t instrumentAutoPlayIdx;   ///< The index of the note in the song being auto-played
    rayInstrumentState_t is;          ///< The instrument state
    bool instrumentSongPlaying;       ///< True if a song is being played after instrument input
    songType_t songEffect;            ///< A song to take effect

    synthOscillator_t lOsc;            ///< An oscillator for the left touchpad
    synthOscillator_t rOsc;            ///< An oscillator for the right touchpad
    synthOscillator_t* oscillators[2]; ///< Access to both oscillators

    dialogBox_t* shopDialog;  ///< A dialog for buying items
    uint32_t shopCost;        ///< The cost of the current item being purchased
    rayMapCellType_t shopObj; ///< The item currently being purchased
    char* shopDescription;    ///< A description of item and cost

    rayTurntableState_t ts; ///< The turntable state

    cutscene_t* cutscene;      ///< The cutscene state
    uint16_t cutsceneBtnState; ///< The cutscene button state
    bool cutsceneDone;         ///< Flag to finish the cutscene in the main loop

    font_t rodin;

    int32_t splashScreenTimer;
    wsg_t splashScreen;
} ray_t;

//==============================================================================
// Extern variables
//==============================================================================

extern swadgeMode_t rayMode;

extern const char RAY_NVS_KEY[];
extern const char TOMIS_QUEST_FINISHED[];

//==============================================================================
// Functions
//==============================================================================

void rayFreeCurrentState(ray_t* ray);
void rayStartGame(void);
void raySwitchToScreen(rayScreen_t newScreen);
ray_t* getRayState(void);
const rayMapMetadata_t* getRayMapMetadata(uint32_t idx);
rayMapCellType_t rayGetDefaultFloor(void);
rayMapCellType_t rayGetDefaultDoor(void);
void rayEmptyLists(ray_t* cRay, bool force);
midiFile_t* rayGetMidi(ray_t* cRay, cnfsFileIdx_t midiFile);

#endif
