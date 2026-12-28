//==============================================================================
// Includes
//==============================================================================
#include "bombadeetle.h"
#include "cnfs_image.h"
#include "esp_heap_caps.h"
#include "font.h"
#include "fs_font.h"
#include "fs_wsg.h"
#include "hdw-btn.h"
#include "hdw-nvs.h"
#include "hdw-tft.h"
#include "mainMenu.h"
#include "menu.h"
#include "midiFileParser.h"
#include "mode_ray.h"
#include "palette.h"
#include "shapes.h"
#include "swadge.h"
#include "trophy.h"
#include "wsg.h"
#include <ctype.h>
#include <stdbool.h>

//==============================================================================
// Defines
//==============================================================================
#define TAG                             "BOMBADEETLE"
#define OFFSETMAP_X                     44
#define OFFSETMAP_Y                     10
#define OFFSETSELECTBUTTON_X            42
#define OFFSETSELECTBUTTON_Y            72
#define ANIMATIONSPEED                  125
#define CURSORSPEED                     125
#define GAME_MOVE_TIME                  1
#define SHLOOG_MOVE_TIME                40
#define BOMBADEETLE_MOVE_TIME           25
#define MOVETIME                        75
#define TILESIZE                        16

#define DEFAULT_MOVE_AMOUNT             4

#define GRIDHEIGHT                      9
#define GRIDWIDTH                       12

#define SHLOOG_HEIGHT_OFFSET            -8

#define WALL_W                          1
#define WALL_S                          2
#define WALL_E                          4
#define WALL_N                          8
#define TELEPORT                        16
#define GOAL                            32
#define HOLE                            64

#define DIRECTION_NONE                  0
#define DIRECTION_W                     1
#define DIRECTION_S                     2
#define DIRECTION_E                     4
#define DIRECTION_N                     8

#define BG_LEVELNAME_X                  44
#define BG_LEVELNAME_Y                  166

#define BG_POPUP_X                      8
#define BG_POPUP_Y                      10

#define BOMBADEETLE_FRAMECOUNT          4
#define BOMBADEETLE_COUNT               100
#define SHLOOG_MAX_COUNT                16

#define COLLISION_RANGE                 12

#define COLOR_BOMBLUE                   c225
#define COLOR_SHADOW                    c013
#define COLOR_TEXT                      c445

#define TIMING_SUCCESS                  500
#define TIMING_DELAY                    1500

#define NOMORE_X_OFFSET                 13
#define NOMORE_Y_OFFSET                 55
#define NOMORE_Y_SPACING                35
#define NOMORE_DURATION                 750

#define MINHELD_DURATION                500
#define HELD_SPEED                      65

#define MUSIC_PLACE_IT                  0
#define MUSIC_GO                        1
#define STINGER_WIN                     2
#define STINGER_LOSE                    3
#define MUSIC_MENU                      4
#define MUSIC_WON                       5

#define GOAL_TEXT_HALFWIDTH             24
#define GOAL_IDLE                       0
#define GOAL_WINFR                      6

#define SUCCESS_TIME_OFFSET             200
#define UNSUCCESS_TIME_OFFSET           190
#define SUCCESS_POPUP_X                 33
#define SUCCESS_POPUP_Y                 61
#define SUCCESS_POPUP_TITLE_Y           76
#define SUCCESS_POPUP_TITLE1_X          54
#define SUCCESS_POPUP_TITLE2_X          50

#define BORDER_SIZE                     2
#define TILESET_SIZE                    2
#define TILESET_COUNT                   2
#define SWADGEMENU_TILE_X               100
#define SWADGEMENU_TILE_Y               94
#define SWADGEMENU_TILE_WIDTH           16
#define SWADGEMENU_TILE_HEIGHT          16    
#define SWADGEMENU_TILE_H_OFFSET        SWADGEMENU_TILE_WIDTH + 2   

#define TEXT_FINAL_OFFSETY              40
#define INSTRUCTIONS_COUNT              4

#define SFX_HOLE_VOLUME                 0x3F
#define SFX_SELECT_VOLUME               0x3f

#define LED_DURATION_GOAL               250
#define LED_DURATION_BAD                500
#define LED_DURATION_WIN                2000
#define FADE_SPEED                      2

#define LED_OFF                         0
#define LED_GREEN                       1
#define LED_RED                         2
#define LED_BLUE                        3

#ifndef M_PIf
    #define M_PIf ((float)M_PI)
#endif

static const char bombadeetleModeName[]             = "Bombadeetle";
static const char bombadeetleNVSNamespaceKey[]      = "bombadeetle";
static const char bombadeetleNVSLevelMaxKey[]       = "levelMax";
static const char bombadeetleNVSTileKey[]           = "bTileSet";
static const char bombadeetleNVSBackgroundKey[]     = "bMovingBackground";
static const char bombadeetleNVSWallKey[]           = "bUsingWalls";


static const char bombadeetleMenuStr[]              = "Bombadeetle Bitesize Bowling";
static const char bombadeetlePlayStr[]              = "Play";
static const char bombadeetleResetStr[]             = "Reset";
static const char bombadeetleSettingStr[]           = "Settings";
static const char bombadeetleConfirmStr[]           = "Really Reset Data";
static const char bombadeetleTileStr[]              = "Tile Set";
static const char bombadeetleMovingBGStr[]          = "Background:";
static const char bombadeetleBordersStr[]           = "Borders:";
static const char bombadeetleExitStr[]              = "Exit";
static const char* const bombadeetleBackgroundOptions[]       = {"Still","Moving" };
static const char* const bombadeetleWallOptions[]   = {"Walls", "Gates", "Borders"};
static const int32_t bombadeetleBGSettings[]        = {0, 1};
static const int32_t bombadeetleWallSettings[]      = {0, 1, 2};

// static const int8_t bombadeetleGoalGreen[]            = {102, 153, 0};
static const int8_t bombadeetleGoalBlue[]             = {153, 204, 255};
static const int8_t bombadeetleGoalRed[]              = {255, 0, 0};


static const led_t bombadeetleGoalGreenLed            = 
{
    .r = 102,
    .g = 153,
    .b = 0
};

const trophyData_t bombadeetleTrophies[] ={
    {
        .title          = "Read Instructions",
        .description    = "No one usually does that",
        .image          = NO_IMAGE_SET,
        .type           = TROPHY_TYPE_TRIGGER,
        .difficulty     = TROPHY_DIFF_EASY,
        .maxVal         = 1,
    },{
        .title          = "More with less",
        .description    = "Complete a stage without all arrows",
        .image          = NO_IMAGE_SET,
        .type           = TROPHY_TYPE_TRIGGER,
        .difficulty     = TROPHY_DIFF_MEDIUM,
        .maxVal         = 1,
    },
    {
        .title          = "Bombadeetle Complete",
        .description    = "Completed all stages",
        .image          = NO_IMAGE_SET,
        .type           = TROPHY_TYPE_TRIGGER,
        .difficulty     = TROPHY_DIFF_HARD,
        .maxVal         = 1,
    },
    {
        .title          = "Thank you for listening",
        .description    = "Listen to the entire \"Go!\" track",
        .image          = NO_IMAGE_SET,
        .type           = TROPHY_TYPE_TRIGGER,
        .difficulty     = TROPHY_DIFF_MEDIUM,
        .maxVal         = 1,
    },
    {
        .title          = "Fine then!",
        .description    = "Don't use my teleporters",
        .image          = NO_IMAGE_SET,
        .type           = TROPHY_TYPE_TRIGGER,
        .difficulty     = TROPHY_DIFF_MEDIUM,
        .maxVal         = 1,
    },
};


static const cnfsFileIdx_t bombadeetleTiles[] = {
    BOMB_TILE_001_WSG, BOMB_TILE_002_WSG,
     BOMB_TILE_003_WSG, BOMB_TILE_004_WSG
};

static const cnfsFileIdx_t bombadeetleArrows[] = {
    BOMB_ARROW_LEFT_WSG,
    BOMB_ARROW_DOWN_WSG,
    BOMB_ARROW_RIGHT_WSG,
    BOMB_ARROW_UP_WSG,
};

static const cnfsFileIdx_t bombadeetleCursor[] = {
    BOMB_SBOX_001_WSG,
    BOMB_SBOX_002_WSG,
    BOMB_SBOX_003_WSG,
};
static const cnfsFileIdx_t bombadeetleActiveCursor[] = {
    BOMB_ABOX_001_WSG,
    BOMB_ABOX_002_WSG,
    BOMB_ABOX_003_WSG,
};

static const cnfsFileIdx_t bombadeetleWall[] = {
    BOMB_WALL_V_WSG, BOMB_WALL_H_WSG,
    BOMB_WALL_OV_WSG, BOMB_WALL_OH_WSG,
    BOMB_WALL_BV_WSG, BOMB_WALL_BH_WSG
};

static const cnfsFileIdx_t bombadeetleBombadeetleSprite[] = {
    BOMB_BEETLETES_101_WSG, BOMB_BEETLETES_102_WSG, BOMB_BEETLETES_103_WSG,
    BOMB_BEETLETES_201_WSG, BOMB_BEETLETES_202_WSG, BOMB_BEETLETES_203_WSG,
    BOMB_BEETLETES_301_WSG, BOMB_BEETLETES_302_WSG, BOMB_BEETLETES_303_WSG,
};

static const cnfsFileIdx_t bombadeetleShloogSprite[] = {
    BOMB_SHLOOG_101_WSG, BOMB_SHLOOG_102_WSG, BOMB_SHLOOG_103_WSG, BOMB_SHLOOG_201_WSG, BOMB_SHLOOG_202_WSG,
    BOMB_SHLOOG_203_WSG, BOMB_SHLOOG_301_WSG, BOMB_SHLOOG_302_WSG, BOMB_SHLOOG_303_WSG,
};


static const cnfsFileIdx_t bombadeetleGoal[] = {
    BOMB_GOAL_001_WSG, BOMB_GOAL_002_WSG, BOMB_GOAL_003_WSG, BOMB_GOAL_004_WSG, BOMB_GOAL_005_WSG, BOMB_GOAL_006_WSG, BOMB_GOAL_007_WSG,
};

static const cnfsFileIdx_t bombadeetleGoalText[] = {
    BOMB_TEXT_H_WSG, BOMB_TEXT_O_WSG, BOMB_TEXT_M_WSG, BOMB_TEXT_E_WSG,
};

static const int bombadeetleGoalTextOffset[] = {
    0, 14, 29, 46
};

static const cnfsFileIdx_t bombadeetleLevels[] = {
    BOMB_LVL_ONE_BIN,
    BOMB_LVL_HELLO_BIN,
    BOMB_LVL_MOREGOALS_BIN,
    BOMB_LVL_NOHOLES_BIN,
    BOMB_LVL_SHLOOG_BIN,
    BOMB_LVL_SPYRL_BIN,
    BOMB_LVL_NARROW_BIN,
    BOMB_LVL_RIDEIT_BIN,
    BOMB_LVL_GONOHOLE_BIN,
    BOMB_LVL_MAG_1_BIN,
    BOMB_LVL_CREPUSCULAR_BIN,
    BOMB_LVL_MOTRAINING_BIN,
    BOMB_LVL_TRISKAIDEKAPHOBIA_BIN,
    BOMB_LVL_DOOBLY_BIN,
    BOMB_LVL_MOWWOW_BIN,
    BOMB_LVL_DELEPORTER_BIN,
    BOMB_LVL_WOOBLY_BIN,
    BOMB_LVL_RABBIT_BIN,
    BOMB_LVL_ASTLE_BIN,
    BOMB_LVL_MANIMIES_BIN,
    BOMB_LVL_MELLOR_BIN,
    BOMB_LVL_JERO_BIN,
    BOMB_LVL_DIPDIPDIP_BIN,
    BOMB_LVL_UNDERDEFEAT_BIN,
    BOMB_LVL_ROGER_BIN,
    BOMB_LVL_TRISKAIDEKAPHOBIA_2_BIN,
    BOMB_LVL_LERNDELEPORT_BIN, //Rename and move to bottom
    BOMB_LVL_DODGENIT_BIN, // One of the final levels
    BOMB_LVL_MAG_2_BIN,
    BOMB_LVL_TRAP_BIN,
};

static const cnfsFileIdx_t bombadeetleTeleporter[] = {
    BOMB_TELEPORT_1_WSG, BOMB_TELEPORT_2_WSG, BOMB_TELEPORT_3_WSG,
    BOMB_TELEPORT_4_WSG, BOMB_TELEPORT_5_WSG, BOMB_TELEPORT_6_WSG,
};

static const int bombadeetleCursorFrames[] = {
    0,
    1,
    2,
    1,
};
static const int bombadeetleBeetleFrames[] = {
    0,
    1,
    2,
    1,
};

static const int bombadeetleGoalAnimation[] = {
    0, 1, 2, 3, 4, 5, 4, 3, 0
};

static bool bombadeetleReadInstructions[] = {
    true, false, false, false,
};

static const int bombadeetleTitleXLocations[] = {110, 75, 110};

static const int colorSetA[] = {c454, c243}; 
static const int colorSetB[] = {c530, c310}; 


static void bombadeetleEnterMode(void);
static void bombadeetleSwadgeMenuInit(void);
static void bombadeetleSwadgeMenuLoop(int16_t elapsedUs);
static void bombadeetleSwadgeMenuUnload(void);

static void bombadeetleExitMode(void);
static void bombadeetleMainLoop(int64_t elapsedUs);
static void bombadeetleLoadMap();
static void bombadeetleImportMap(int64_t index);
static bool bombadeetleMove(int tile, int direction);
static int bombadeetleRight(int direction);
static int bombadeetleLeft(int direction);
static int bombadeetleTurnAround(int direction);
static void bombadeetleCheckShloogs(bool update);
static void bombadeetleCheckBombadeetles(bool update);
static void bombadeetleDrawBackground(void);
static void bombadeetleDrawGame(void);
static void bombadeetleDrawSelect(void);
static void bombadeetleDrawMenu(void);
static void bombadeetleDrawPause(void);
static void bombadeetleDrawFinalWin(void);

static void bombadeetleGameLoop(int64_t elapsedUs);
static void bombadeetleMenuLoop(int64_t elapsedUs);
static void bombadeetleStageSelectLoop(int64_t elapsedUs);
static void bombadeetleFinalWinLoop(int64_t elapsedUs);
static void bombadeetleInstructionsLoop(int64_t elapsedUs);
static void bombadeetleBackgroundUpdate(int64_t elapsedUs);
static void bombadeetlePauseMenu(int64_t elapsedUs);

static void drawShadowText(paletteColor_t tColor,paletteColor_t bColor, const char* text, int16_t xOff, int16_t yOff);


static bool bombadeetleMainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu);


static void bombadeetleOnCollision(void);

void bombadeetleGameEnter(void);


bool bombadeetleLoadLevelMax(void);
bool bombadeetleSaveLevelMax(void);
static void bombadeetleAdditionalSettings(void);

static uint16_t bombadeetleGetTitleWidth(const font_t* font, const char* text, int max);
static void bombadeetleLEDGoal(int8_t color);
static void bombadeetleGetLevelData(uint8_t index);

const trophySettings_t bombadeetleTrophySettings = {
    .drawFromBottom = true,
    .staticDurationUs = DRAW_STATIC_US * 6,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = bombadeetleModeName,
};

const trophyDataList_t bombadeetleTrophyData = {
    .settings = &bombadeetleTrophySettings,
    .list     = bombadeetleTrophies,
    .length   = ARRAY_SIZE(bombadeetleTrophies),
};

swadgeMode_t bombadeetleMode = {
    .modeName = bombadeetleModeName,
    .wifiMode = NO_WIFI,

    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = bombadeetleEnterMode,
    .fnExitMode               = bombadeetleExitMode,
    .fnMainLoop               = bombadeetleMainLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = NULL,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
    .fnDacCb                  = NULL,
    .fnAddToSwadgePassPacket  = NULL,
    .trophyData               = &bombadeetleTrophyData,
};

bombadeetleData_t* bombadeetle;

//Post con figure out a better way to do this
settingParam_t bombadeetleTileBounds =
{
    .def = 0,
    .min = 0,
    .max = TILESET_COUNT - 1
};

settingParam_t bombadeetleYesNoBounds = 
{
    .def = 1,
    .min = 0,
    .max = 1
};

static void bombadeetleEnterMode()
{
    bombadeetle = (bombadeetleData_t*)heap_caps_calloc(1, sizeof(bombadeetleData_t), MALLOC_CAP_8BIT);

    
    // Load current level max from NVS
    if (!bombadeetleLoadLevelMax())
    {
        bombadeetle->levelMax = 0;
    }
    bombadeetleAdditionalSettings();

    ESP_LOGI(TAG, "MAX LEVEL %d", bombadeetle->levelIndex);
    loadFont(IBM_VGA_8_FONT, &bombadeetle->menuFont, true);
    loadMidiFile(BOMB_MENU_MID, &bombadeetle->music[MUSIC_MENU], true);

 
    
    bombadeetleSwadgeMenuInit();

}

void bombadeetleGameEnter(void)
{
    bombadeetle->gameStarted = true;
    bombadeetle->cursorTime           = 0;
    bombadeetle->cursorX              = 0;
    bombadeetle->cursorY              = 0;
    bombadeetle->building             = false;
    bombadeetle->goalCount            = 0;
    bombadeetle->successTime          = 0;
    bombadeetle->collisionX           = -1;
    bombadeetle->collisionY           = -1;
    bombadeetle->teleporterFrame      = 0;
    bombadeetle->backgroundOffset     = 0;
    bombadeetle->stageSelectIndex     = 0;
    bombadeetle->backgroundSpeed      = 1;
    bombadeetle->menuTimer            = 0;
    bombadeetle->mainSelectIndex      = 0;
    bombadeetle->stageSelectPageIndex = 0;
    bombadeetle->instructionsPage     = 0;
    bombadeetle->ledTimer             = 0;

    bombadeetle->gameSpeed      = DEFAULT_MOVE_AMOUNT;
    bombadeetle->cursorMoveTime = 0;

    if (bombadeetle->state != STATE_STAGESELECT && bombadeetle->state != STATE_INSTRUCTIONS)
    {

        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_MENU], MIDI_BGM);
        globalMidiPlayerGet(MIDI_BGM)->loop = true;
    }
    bombadeetle->state     = STATE_MENU;
    bombadeetle->lastState = STATE_MENU;

    bombadeetle->bombadeetles
        = (bombadeetleEntity_t*)heap_caps_calloc(BOMBADEETLE_COUNT, sizeof(bombadeetleEntity_t), MALLOC_CAP_8BIT);
    bombadeetle->shloogs
        = (bombadeetleEntity_t*)heap_caps_calloc(SHLOOG_MAX_COUNT, sizeof(bombadeetleEntity_t), MALLOC_CAP_8BIT);

    bombadeetleGetLevelData(0);
    
    // Set up SFX (see sfxPlayer)
    midiGmOn(globalMidiPlayerGet(MIDI_SFX));
    globalMidiPlayerSetVolume(MIDI_SFX, 128);
    midiPause(globalMidiPlayerGet(MIDI_SFX), false);

    bombadeetle->levelIndex = 0;
    loadWsg(BOMB_POPUP_BACKGROUND_WSG, &bombadeetle->popupBackground, true);
    loadWsg(BOMB_TITLE_SUCCESS_WSG, &bombadeetle->successTitle, true);
    loadWsg(BOMB_TITLE_FINAL_WIN_WSG, &bombadeetle->finalTitle, true);
    loadWsg(BOMB_TITLE_COMPLETE_WSG, &bombadeetle->completeTitle, true);
    loadWsg(BOMB_TITLE_STAGE_SELECT_WSG, &bombadeetle->stageSelect, true);
    loadWsg(BOMB_TRYAGAIN_WSG, &bombadeetle->unsuccessful, true);
    loadWsg(BOMB_UI_POPUP_WSG, &bombadeetle->genericBackground, true);
    loadWsg(BOMB_MAIN_TITLE_WSG, &bombadeetle->mainTitle, true);
    loadWsg(BOMB_STAGE_SELECT_INDEX_BUTTON_WSG, &bombadeetle->stageSelectButton, true);
    loadWsg(BOMB_STAGE_SELECT_INDEX_ACTIVE_BUTTON_WSG, &bombadeetle->stageActiveSelectButton, true);
    loadWsg(BOMB_MAIN_SELECT_WSG, &bombadeetle->mainSelect, true);
    loadWsg(BOMB_MAIN_OPTIONS_WSG, &bombadeetle->mainOptions, true);

    loadWsg(BOMB_UI_X_WSG, &bombadeetle->noMoreIcon, true);

    loadWsg(BOMB_PAUSED_WSG, &bombadeetle->pausedBackground, true);
    loadWsg(BOMB_LEVEL_NAME_WSG, &bombadeetle->levelNameBackground, true);
    loadWsg(BOMB_TOOLS_WSG, &bombadeetle->tools, true);
    loadWsg(BOMB_COLLISION_WSG, &bombadeetle->collisionSprite, true);
    loadWsg(BOMB_HOLE_WSG, &bombadeetle->holeSprite, true);
    loadWsg(BOMB_BACKGROUND_WSG, &bombadeetle->backgroundTile, true);
    bombadeetle->background.tiles = heap_caps_calloc(ARRAY_SIZE(bombadeetleTiles), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < TILESET_SIZE; idx++)
    {
        loadWsg(bombadeetleTiles[idx + (bombadeetle->tileSet * TILESET_SIZE)], &bombadeetle->background.tiles[idx], true);
    }

    bombadeetle->arrows = heap_caps_calloc(ARRAY_SIZE(bombadeetleArrows), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleArrows); idx++)
    {
        loadWsg(bombadeetleArrows[idx], &bombadeetle->arrows[idx], true);
    }

    bombadeetle->teleporterSprites
        = heap_caps_calloc(ARRAY_SIZE(bombadeetleTeleporter), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleTeleporter); idx++)
    {
        loadWsg(bombadeetleTeleporter[idx], &bombadeetle->teleporterSprites[idx], true);
    }

    bombadeetle->cursor = heap_caps_calloc(ARRAY_SIZE(bombadeetleCursor), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleCursor); idx++)
    {
        loadWsg(bombadeetleCursor[idx], &bombadeetle->cursor[idx], true);
    }

    bombadeetle->acursor = heap_caps_calloc(ARRAY_SIZE(bombadeetleActiveCursor), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleActiveCursor); idx++)
    {
        loadWsg(bombadeetleActiveCursor[idx], &bombadeetle->acursor[idx], true);
    }

    bombadeetle->walls = heap_caps_calloc(ARRAY_SIZE(bombadeetleWall), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < BORDER_SIZE; idx++)
    {
        ESP_LOGI(TAG, "%d %d",bombadeetle->wallType, idx + (bombadeetle->wallType * BORDER_SIZE));
        loadWsg(bombadeetleWall[idx + (bombadeetle->wallType * BORDER_SIZE)], &bombadeetle->walls[idx], true);
    }
/*for (int idx = 0; idx < TILESET_SIZE; idx++)
    {
        loadWsg(bombadeetleTiles[idx + (bombadeetle->tileSet * TILESET_SIZE)], &bombadeetle->background.tiles[idx], true);
    }*/
    bombadeetle->bombadeetleSprites
        = heap_caps_calloc(ARRAY_SIZE(bombadeetleBombadeetleSprite), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleBombadeetleSprite); idx++)
    {
        loadWsg(bombadeetleBombadeetleSprite[idx], &bombadeetle->bombadeetleSprites[idx], true);
    }

    bombadeetle->shloogSprites = heap_caps_calloc(ARRAY_SIZE(bombadeetleShloogSprite), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleShloogSprite); idx++)
    {
        loadWsg(bombadeetleShloogSprite[idx], &bombadeetle->shloogSprites[idx], true);
    }

    bombadeetle->goal = heap_caps_calloc(ARRAY_SIZE(bombadeetleGoal), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(bombadeetleGoal); idx++)
    {
        loadWsg(bombadeetleGoal[idx], &bombadeetle->goal[idx], true);
    }

    bombadeetle->goalSmallText = heap_caps_calloc((ARRAY_SIZE(bombadeetleGoalText)), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for(int idx = 0; idx < ARRAY_SIZE(bombadeetleGoalText); idx++)
    {
        loadWsg(bombadeetleGoalText[idx], &bombadeetle->goalSmallText[idx], true);
    }

    loadFont(BOMB_BOMBADEETLE_FONT, &bombadeetle->mainFont, true);

    loadMidiFile(BOMB_PLACE_IT_MID, &bombadeetle->music[MUSIC_PLACE_IT], true);
    loadMidiFile(BOMB_GO_MID, &bombadeetle->music[MUSIC_GO], true);
    loadMidiFile(BOMB_WIN_MID, &bombadeetle->music[STINGER_WIN], true);
    loadMidiFile(BOMB_LOSE_MID, &bombadeetle->music[STINGER_LOSE], true);
    loadMidiFile(BOMB_YOU_FINALLY_WON_MID, &bombadeetle->music[MUSIC_WON], true);

    for (int idx = 0; idx < GRIDHEIGHT * GRIDWIDTH; idx++)
    {
        bombadeetle->grid[idx] = 0;
        bombadeetle->map[idx]  = 0; // Clear it before loading level.

        if (idx % GRIDWIDTH == 0)
        {
            bombadeetle->map[idx] |= WALL_W;
        }

        if (idx % GRIDWIDTH == GRIDWIDTH - 1)
        {
            bombadeetle->map[idx] |= WALL_E;
        }

        if (idx < GRIDWIDTH)
        {
            bombadeetle->map[idx] |= WALL_N;
        }

        if (idx / GRIDWIDTH == GRIDHEIGHT - 1)
        {
            bombadeetle->map[idx] |= WALL_S;
        }
    }
}

bool bombadeetleLoadLevelMax(void)
{
    int32_t levelMaxI32 = 0;
    bool success        = readNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSLevelMaxKey, &levelMaxI32);
    if (success)
    {
        bombadeetle->levelMax = CLAMP(levelMaxI32, INT8_MIN, INT8_MAX);

        if (levelMaxI32 != bombadeetle->levelMax)
        {
            ESP_LOGI(TAG, "Level max value from NVS (%" PRIu32 ") out of bounds. Clamped to %d", levelMaxI32,
                     bombadeetle->levelMax);
        }
    }

    return success;
}

static void bombadeetleAdditionalSettings(void)
{
    int32_t tileSet = 0;
    int32_t movingBackground = 1; 
    int32_t wallType = 1;

    bool success = readNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSBackgroundKey, &movingBackground);

    if (!success) 
    {
        bombadeetle->backgroundMoving = false;
    }
    else
    {
        bombadeetle->backgroundMoving = (movingBackground == 1);
    }

    success = readNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSTileKey, &tileSet);
    if (!success)
    {
        bombadeetle->tileSet = 0;
    }
    else 
    {
        bombadeetle->tileSet = tileSet;    
    }


    success = readNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSWallKey, &wallType);
    if (!success)
    {
        bombadeetle->wallType = 0;
    }
    else {
        bombadeetle->wallType = wallType;
    }
}


void bombadeetleGetLevelData(uint8_t index)
{
    size_t levelSize;
    const uint8_t* levelFile = cnfsGetFile(bombadeetleLevels[index], &levelSize);
    uint8_t nameLength       = 3;

    for (int idx = 0; idx < 16; idx++)
    {
        bombadeetle->mapFile.name[idx] = toupper(levelFile[idx]);
        nameLength                     = levelFile[idx] == 32 ? nameLength : idx;
    }
    nameLength++;

    bombadeetle->mapFile.nameWidthOffset
        = bombadeetleGetTitleWidth(&bombadeetle->mainFont, bombadeetle->mapFile.name, nameLength);
}

bool bombadeetleSaveLevelMax(void)
{
    return writeNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSLevelMaxKey, bombadeetle->levelMax);
}


void bombadeetleUpdateLevelTrophy(void)
{
    bool drawTrophyUpdate = bombadeetle->levelMax % 5 == 0 || bombadeetle->levelMax == ARRAY_SIZE(bombadeetleLevels) - 1;
    if (drawTrophyUpdate)
    {
        ESP_LOGI(TAG,"Show completion achievement");
    }
    trophyUpdate(&bombadeetleTrophies[BT_COMPLETE], bombadeetle->levelMax, drawTrophyUpdate);
}

void bombadeetleUpdateInstructionsTrophy(void)
{
    //Check bit flag
    if(checkBitFlag(bombadeetle->instructionsFlag, bombadeetle->instructionsPage))
    {
        setBitFlag(&bombadeetle->instructionsFlag, bombadeetle->instructionsPage, false);
    }
    else
    {
        setBitFlag(&bombadeetle->instructionsFlag, bombadeetle->instructionsPage, true);
    }
    
    trophySetChecklistTask(&bombadeetleTrophies[BT_INSTRUCTIONS], bombadeetle->instructionsPage, true, bombadeetle->instructionsPage == INSTRUCTIONS_COUNT - 1);
}

static void bombadeetleSwadgeMenuInit(void)
{
    bombadeetle->menu = initMenu(bombadeetleMenuStr, bombadeetleMainMenuCb);
    
    addSingleItemToMenu(bombadeetle->menu,bombadeetlePlayStr);
    
    bombadeetle->menu = startSubMenu(bombadeetle->menu, bombadeetleSettingStr);
    addSettingsOptionsItemToMenu(bombadeetle->menu, bombadeetleMovingBGStr, bombadeetleBackgroundOptions, bombadeetleBGSettings, ARRAY_SIZE(bombadeetleBackgroundOptions), &bombadeetleYesNoBounds, (bombadeetle->backgroundMoving ? 1 : 0));
    
    addSettingsItemToMenu(bombadeetle->menu, bombadeetleTileStr, &bombadeetleTileBounds,bombadeetle->tileSet);
    addSettingsOptionsItemToMenu(bombadeetle->menu, bombadeetleBordersStr, bombadeetleWallOptions, bombadeetleWallSettings , ARRAY_SIZE(bombadeetleWallOptions), &bombadeetleYesNoBounds, bombadeetle->wallType);
   

    bombadeetle->menu = startSubMenu(bombadeetle->menu, bombadeetleResetStr);
    addSingleItemToMenu(bombadeetle->menu, bombadeetleConfirmStr);
    bombadeetle->menu = endSubMenu(bombadeetle->menu);
    bombadeetle->menu = endSubMenu(bombadeetle->menu);
    addSingleItemToMenu(bombadeetle->menu,bombadeetleExitStr);
    bombadeetle->renderer = initMenuZorldoRenderer(NULL, NULL);


}


static bool bombadeetleMainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu)
{
    if (selected)
    {
        
        if(label == bombadeetlePlayStr)
        {
            bombadeetleSwadgeMenuUnload();    
            bombadeetleGameEnter();
        }
        else if (label == bombadeetleConfirmStr)
        {
            eraseNvsKey(bombadeetleNVSLevelMaxKey);
            ESP_LOGI(TAG, "Levels erased");
            bombadeetle->menu = bombadeetle->menu->parentMenu;
            bombadeetle->levelMax = 0;
            
        }
        else if (label == bombadeetleExitStr)
        {
            switchToSwadgeMode(&mainMenuMode);
        }
    }
    else {
        if (label == bombadeetleTileStr)
        {
            bombadeetle->tileSet = settingVal;
            writeNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSTileKey, bombadeetle->tileSet);
        }
        if (label == bombadeetleMovingBGStr)
        {
            bombadeetle->backgroundMoving = (settingVal == 1);
            writeNamespaceNvs32(bombadeetleNVSNamespaceKey,bombadeetleNVSBackgroundKey,settingVal);
        }
        if (label == bombadeetleBordersStr)
        {
            bombadeetle->wallType = settingVal;
            writeNamespaceNvs32(bombadeetleNVSNamespaceKey, bombadeetleNVSWallKey, bombadeetle->wallType);
        }
    }
    return false;
}

static void bombadeetleCheckBombadeetles(bool update)
{
    int8_t checkTile;

    for (int idx = 0; idx < BOMBADEETLE_COUNT; idx++)
    {
        if (bombadeetle->bombadeetles[idx].direction == DIRECTION_NONE)
            continue;
        if (bombadeetle->bombadeetles[idx].direction == GOAL)
            continue;

        if (update)
        {
            // Update direction
            switch (bombadeetle->bombadeetles[idx].direction)
            {
                case DIRECTION_E:
                    bombadeetle->bombadeetles[idx].tileX++;
                    break;
                case DIRECTION_N:
                    bombadeetle->bombadeetles[idx].tileY--;
                    break;
                case DIRECTION_S:
                    bombadeetle->bombadeetles[idx].tileY++;
                    break;
                case DIRECTION_W:
                    bombadeetle->bombadeetles[idx].tileX--;
                    break;
                default:
                    continue;
            }
        }

        switch (bombadeetle->bombadeetles[idx].direction)
        {
            case DIRECTION_E:
                bombadeetle->bombadeetles[idx].locX
                    = (bombadeetle->bombadeetles[idx].tileX * TILESIZE) + bombadeetle->bombadeetleMoveAmount;
                bombadeetle->bombadeetles[idx].locY = (bombadeetle->bombadeetles[idx].tileY * TILESIZE);
                break;
            case DIRECTION_N:
                bombadeetle->bombadeetles[idx].locX = (bombadeetle->bombadeetles[idx].tileX * TILESIZE);
                bombadeetle->bombadeetles[idx].locY
                    = (bombadeetle->bombadeetles[idx].tileY * TILESIZE) - bombadeetle->bombadeetleMoveAmount;
                break;
            case DIRECTION_S:
                bombadeetle->bombadeetles[idx].locX = (bombadeetle->bombadeetles[idx].tileX * TILESIZE);
                bombadeetle->bombadeetles[idx].locY
                    = (bombadeetle->bombadeetles[idx].tileY * TILESIZE) + bombadeetle->bombadeetleMoveAmount;
                break;
            case DIRECTION_W:
                bombadeetle->bombadeetles[idx].locX
                    = (bombadeetle->bombadeetles[idx].tileX * TILESIZE) - bombadeetle->bombadeetleMoveAmount;
                bombadeetle->bombadeetles[idx].locY = (bombadeetle->bombadeetles[idx].tileY * TILESIZE);
                break;
            default:
                break;
        }

        checkTile = (bombadeetle->bombadeetles[idx].tileX) + (bombadeetle->bombadeetles[idx].tileY * GRIDWIDTH);
        // Check if on arrow tile
        if (bombadeetle->grid[checkTile] != DIRECTION_NONE)
        {
            bombadeetle->bombadeetles[idx].direction = bombadeetle->grid[checkTile];
        }

        // Check if on hole tile
        if (bombadeetle->map[checkTile] & HOLE)
        {
            ESP_LOGI(TAG, "OMG! HOLE!");
            midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, VIBRASLAP, 0x7F);

            bombadeetleOnCollision();

            bombadeetle->collisionX                  = bombadeetle->bombadeetles[idx].locX;
            bombadeetle->collisionY                  = bombadeetle->bombadeetles[idx].locY;
            bombadeetle->bombadeetles[idx].direction = DIRECTION_NONE;
        }

        // Check if on teleport tile
        if (bombadeetle->map[checkTile] & TELEPORT && update)
        {
            ESP_LOGI(TAG, "OMG! TELEPORT!");
            midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, OPEN_CUICA, 0x1F);

            bombadeetle->teleporterUse = true;
            for (int ndx = 1; ndx < 108; ndx++)
            {
                if (bombadeetle->map[(checkTile + ndx) % 108] & TELEPORT)
                {
                    bombadeetle->bombadeetles[idx].tileX = ((checkTile + ndx) % 108) % GRIDWIDTH;
                    bombadeetle->bombadeetles[idx].tileY = ((checkTile + ndx) % 108) / GRIDWIDTH;
                    ESP_LOGI(TAG, "TELEPORT FOUND! %d %d", checkTile, (checkTile + ndx) % 108);

                    break;
                }
            }
        }

        // Check direction
        int8_t tile;
        tile = bombadeetle
                   ->map[(bombadeetle->bombadeetles[idx].tileX) + (bombadeetle->bombadeetles[idx].tileY * GRIDWIDTH)];
        if (tile & GOAL)
        {

            bombadeetle->goalX = OFFSETMAP_X + (TILESIZE * bombadeetle->bombadeetles[idx].tileX) - GOAL_TEXT_HALFWIDTH;
            bombadeetle->goalY = OFFSETMAP_Y + (TILESIZE * (bombadeetle->bombadeetles[idx].tileY));

            bombadeetle->bombadeetles[idx].direction = GOAL;
            bombadeetle->bombadeetles[idx].goal      = true;
            bombadeetle->goalAnimating               = true;
            bombadeetle->goalFrame                   = 0;
            bombadeetle->goalTime                    = 0;

            midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, HIGH_TOM, 0x7F);
            bombadeetleLEDGoal(LED_BLUE);

            ESP_LOGI(TAG, "GOAL");
        }

        if (bombadeetleMove(tile, bombadeetle->bombadeetles[idx].direction))
        {
        }
        else if (bombadeetleMove(tile, bombadeetleRight(bombadeetle->bombadeetles[idx].direction)))
        {
            bombadeetle->bombadeetles[idx].direction = bombadeetleRight(bombadeetle->bombadeetles[idx].direction);
        }
        else if (bombadeetleMove(tile, bombadeetleLeft(bombadeetle->bombadeetles[idx].direction)))
        {
            bombadeetle->bombadeetles[idx].direction = bombadeetleLeft(bombadeetle->bombadeetles[idx].direction);
        }
        else
        {
            bombadeetle->bombadeetles[idx].direction = bombadeetleTurnAround(bombadeetle->bombadeetles[idx].direction);
        }
    }
}

static void bombadeetleCheckShloogs(bool update)
{
    for (int idx = 0; idx < SHLOOG_MAX_COUNT; idx++)
    {
        if (bombadeetle->shloogs[idx].direction == DIRECTION_NONE)
            continue;
        if (bombadeetle->shloogs[idx].direction == GOAL)
            continue;

        if (update)
        {
            // Update direction
            switch (bombadeetle->shloogs[idx].direction)
            {
                case DIRECTION_E:
                    bombadeetle->shloogs[idx].tileX++;
                    break;
                case DIRECTION_N:
                    bombadeetle->shloogs[idx].tileY--;
                    break;
                case DIRECTION_S:
                    bombadeetle->shloogs[idx].tileY++;
                    break;
                case DIRECTION_W:
                    bombadeetle->shloogs[idx].tileX--;
                    break;
                default:
                    continue;
            }
        }

        switch (bombadeetle->shloogs[idx].direction)
        {
            case DIRECTION_E:
                bombadeetle->shloogs[idx].locX
                    = (bombadeetle->shloogs[idx].tileX * TILESIZE) + bombadeetle->shloogMoveAmount;
                bombadeetle->shloogs[idx].locY = (bombadeetle->shloogs[idx].tileY * TILESIZE) + SHLOOG_HEIGHT_OFFSET;
                break;
            case DIRECTION_N:
                bombadeetle->shloogs[idx].locX = (bombadeetle->shloogs[idx].tileX * TILESIZE);
                bombadeetle->shloogs[idx].locY = (bombadeetle->shloogs[idx].tileY * TILESIZE)
                                                 - bombadeetle->shloogMoveAmount + SHLOOG_HEIGHT_OFFSET;
                break;
            case DIRECTION_S:
                bombadeetle->shloogs[idx].locX = (bombadeetle->shloogs[idx].tileX * TILESIZE);
                bombadeetle->shloogs[idx].locY = (bombadeetle->shloogs[idx].tileY * TILESIZE)
                                                 + bombadeetle->shloogMoveAmount + SHLOOG_HEIGHT_OFFSET;
                break;
            case DIRECTION_W:
                bombadeetle->shloogs[idx].locX
                    = (bombadeetle->shloogs[idx].tileX * TILESIZE) - bombadeetle->shloogMoveAmount;
                bombadeetle->shloogs[idx].locY = (bombadeetle->shloogs[idx].tileY * TILESIZE) + SHLOOG_HEIGHT_OFFSET;
                break;
            default:
                break;
        }

        // Check if on arrow tile
        if (bombadeetle->grid[(bombadeetle->shloogs[idx].tileX) + (bombadeetle->shloogs[idx].tileY * GRIDWIDTH)]
            != DIRECTION_NONE)
        {
            bombadeetle->shloogs[idx].direction
                = bombadeetle->grid[(bombadeetle->shloogs[idx].tileX) + (bombadeetle->shloogs[idx].tileY * GRIDWIDTH)];
        }

        // Check direction
        int8_t tile, checkTile;
        tile      = bombadeetle->map[(bombadeetle->shloogs[idx].tileX) + (bombadeetle->shloogs[idx].tileY * GRIDWIDTH)];
        checkTile = (bombadeetle->shloogs[idx].tileX) + (bombadeetle->shloogs[idx].tileY * GRIDWIDTH);

        if (bombadeetle->map[checkTile] & TELEPORT && update)
        {
            ESP_LOGI(TAG, "SHLOOG TELEPORT!");
            midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, OPEN_CUICA, 0x1F);

            for (int ndx = 1; ndx < 108; ndx++)
            {
                if (bombadeetle->map[(checkTile + ndx) % 108] & TELEPORT)
                {
                    bombadeetle->shloogs[idx].tileX = ((checkTile + ndx) % 108) % GRIDWIDTH;
                    bombadeetle->shloogs[idx].tileY = ((checkTile + ndx) % 108) / GRIDWIDTH;
                    ESP_LOGI(TAG, "TELEPORT FOUND! %d %d", checkTile, (checkTile + ndx) % 108);

                    break;
                }
            }
        }

        // Check if on hole tile
        if (bombadeetle->map[checkTile] & HOLE)
        {
            ESP_LOGI(TAG, "SHLOOG IN HOLE!");
            midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, VIBRASLAP, SFX_HOLE_VOLUME);

            bombadeetle->collisionX             = bombadeetle->shloogs[idx].locX;
            bombadeetle->collisionY             = bombadeetle->shloogs[idx].locY;
            bombadeetle->shloogs[idx].direction = DIRECTION_NONE;
            bombadeetle->shloogs[idx].doomed    = true;
        }

        if (tile & GOAL)
        {


            ESP_LOGI(TAG, "BAD GOAL :(!");
            bombadeetleOnCollision();
            bombadeetleLEDGoal(LED_RED);

            bombadeetle->collisionX = (bombadeetle->shloogs[idx].locX - 8);
            bombadeetle->collisionY = (bombadeetle->shloogs[idx].locY - SHLOOG_HEIGHT_OFFSET - 8);
            continue;
        }
        /*
        //Check if on teleport tile
        */

        if (bombadeetleMove(tile, bombadeetle->shloogs[idx].direction))
        {
        }
        else if (bombadeetleMove(tile, bombadeetleRight(bombadeetle->shloogs[idx].direction)))
        {
            bombadeetle->shloogs[idx].direction = bombadeetleRight(bombadeetle->shloogs[idx].direction);
        }
        else if (bombadeetleMove(tile, bombadeetleLeft(bombadeetle->shloogs[idx].direction)))
        {

            bombadeetle->shloogs[idx].direction = bombadeetleLeft(bombadeetle->shloogs[idx].direction);
        }
        else
        {

            bombadeetle->shloogs[idx].direction = bombadeetleTurnAround(bombadeetle->shloogs[idx].direction);
        }

        for (int ndx = 0; ndx < BOMBADEETLE_COUNT; ndx++)
        {
            if (bombadeetle->bombadeetles[ndx].goal || bombadeetle->bombadeetles[ndx].direction == DIRECTION_NONE)
                continue;

            if (bombadeetle->bombadeetles[ndx].tileX == bombadeetle->shloogs[idx].tileX
                && ABS(bombadeetle->bombadeetles[ndx].locY - (bombadeetle->shloogs[idx].locY - SHLOOG_HEIGHT_OFFSET))
                       < COLLISION_RANGE)
            {
                bombadeetleOnCollision();

                bombadeetle->collisionX
                    = (bombadeetle->bombadeetles[ndx].locX + bombadeetle->shloogs[idx].locX - 16) / 2;
                bombadeetle->collisionY
                    = (bombadeetle->bombadeetles[ndx].locY + bombadeetle->shloogs[idx].locY - SHLOOG_HEIGHT_OFFSET - 8)
                      / 2;
            }

            if (bombadeetle->bombadeetles[ndx].tileY == bombadeetle->shloogs[idx].tileY
                && ABS(bombadeetle->bombadeetles[ndx].locX - bombadeetle->shloogs[idx].locX) < COLLISION_RANGE)
            {
                bombadeetleOnCollision();

                bombadeetle->collisionX
                    = (bombadeetle->bombadeetles[ndx].locX + bombadeetle->shloogs[idx].locX - 16) / 2;
                bombadeetle->collisionY
                    = (bombadeetle->bombadeetles[ndx].locY + bombadeetle->shloogs[idx].locY - SHLOOG_HEIGHT_OFFSET - 8)
                      / 2;
                continue;
            }
        }
    }
}

static void bombadeetleLEDGoal(int8_t color)
{
    //TODO: Ask how to fix this
    // I can't get this to work
    // if (false == bombadeetle->renderer->ledsOn) 
    // {
    //     ESP_LOGI(TAG, "NO LEDS!");
    //     return;
    // }

    led_t newColor;
    switch (color)
    {
        case LED_BLUE:
            bombadeetle->ledTimer = LED_DURATION_GOAL;
            newColor.r = bombadeetleGoalBlue[0];
            newColor.g = bombadeetleGoalBlue[1];
            newColor.b = bombadeetleGoalBlue[2];
            break;
        case LED_RED:        
            bombadeetle->ledTimer = LED_DURATION_BAD;
            newColor.r = bombadeetleGoalRed[0];
            newColor.g = bombadeetleGoalRed[1];
            newColor.b = bombadeetleGoalRed[2];
            break;
        case LED_GREEN:
            bombadeetle->ledTimer = LED_DURATION_WIN;
            newColor = bombadeetleGoalGreenLed;
            // newColor.r = bombadeetleGoalGreen[0];
            // newColor.g = bombadeetleGoalGreen[1];
            // newColor.b = bombadeetleGoalGreen[2];
            ESP_LOGI(TAG, "Here?");
            break;
            
        default:
        case LED_OFF:
            newColor.r = 0;
            newColor.g = 0;
            newColor.b = 0;
            break;
    }
    bombadeetle->ledColor    = newColor;
    bombadeetle->ledDuration = bombadeetle->ledTimer;

    for(int i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        bombadeetle->renderer->leds[i].r = newColor.r;
        bombadeetle->renderer->leds[i].g = newColor.g;
        bombadeetle->renderer->leds[i].b = newColor.b;
    }
    // // Set LEDs
    // setLedsFromBg(bombadeetle->renderer, elapsedUs);
    setLeds(bombadeetle->renderer->leds, CONFIG_NUM_LEDS);
}

static void bombadeetleOnCollision()
{
    if (bombadeetle->state != STATE_COLLISION)
    {
        
        globalMidiPlayerPlaySong(&bombadeetle->music[STINGER_LOSE], MIDI_BGM);
        globalMidiPlayerGet(MIDI_BGM)->loop = false;
    }

    bombadeetle->state       = STATE_COLLISION;
    bombadeetle->menuTimer   = 3000;
    bombadeetle->successTime = 0;


}

static void bombadeetleImportMap(int64_t index)
{
    // Clear previous map?

    for (int idx = 0; idx < BOMBADEETLE_COUNT; idx++)
    {
        bombadeetle->bombadeetles[idx].direction = 0;
        bombadeetle->bombadeetles[idx].goal      = false;
        bombadeetle->bombadeetles[idx].doomed    = false;
        bombadeetle->bombadeetles[idx].frame     = 0;
        bombadeetle->bombadeetles[idx].tileX     = -1;
        bombadeetle->bombadeetles[idx].tileY     = -1;
    }

    for (int idx = 0; idx < SHLOOG_MAX_COUNT; idx++)
    {
        bombadeetle->shloogs[idx].direction = 0;
        bombadeetle->shloogs[idx].goal      = false;
        bombadeetle->shloogs[idx].doomed    = false;
        bombadeetle->shloogs[idx].frame     = 0;
        bombadeetle->shloogs[idx].tileX     = -1;
        bombadeetle->shloogs[idx].tileY     = -1;
    }

    // Bring in new map
    size_t levelSize         = 0;
    int offset               = 0;
    bombadeetle->goalCount   = 0;
    const uint8_t* levelFile = cnfsGetFile(bombadeetleLevels[index], &levelSize);

    for (int idx = 0; idx < GRIDHEIGHT * GRIDWIDTH; idx++)
    {
        bombadeetle->grid[idx] = 0;
    }

    offset = 16;
    for (int idx = offset; idx < offset + 108; idx++)
    {
        bombadeetle->mapFile.map[idx - offset] = levelFile[idx];
        bombadeetle->map[idx - offset]         = levelFile[idx];

        if ((idx - offset) % GRIDWIDTH == 0)
        {
            bombadeetle->map[(idx - offset)] |= WALL_W;
        }

        if ((idx - offset) % GRIDWIDTH == GRIDWIDTH - 1)
        {
            bombadeetle->map[(idx - offset)] |= WALL_E;
        }

        if ((idx - offset) < GRIDWIDTH)
        {
            bombadeetle->map[(idx - offset)] |= WALL_N;
        }

        if ((idx - offset) / GRIDWIDTH == GRIDHEIGHT - 1)
        {
            bombadeetle->map[(idx - offset)] |= WALL_S;
        }
    }

    offset += 108;
    for (int idx = offset; idx < offset + 108; idx++)
    {
        bombadeetle->mapFile.bombadeetleSpawn[idx - offset] = levelFile[idx];
    }

    offset += 108;
    for (int idx = offset; idx < offset + 108; idx++)
    {
        bombadeetle->mapFile.shloogSpawn[idx - offset] = levelFile[idx];
    }

    offset += 108;

    bombadeetle->mapFile.left  = levelFile[offset + 0];
    bombadeetle->mapFile.up    = levelFile[offset + 1];
    bombadeetle->mapFile.down  = levelFile[offset + 2];
    bombadeetle->mapFile.right = levelFile[offset + 3];
}

static void bombadeetleLoadMap()
{
    int bombadeetleIndex = 0;
    int shloogIndex      = 0;
    int tileIndex        = 0;

    bombadeetle->state                 = STATE_PLACING;
    bombadeetle->gameMoveTime          = 0;
    bombadeetle->gameMoveTick          = 0;
    bombadeetle->bombadeetleMoveAmount = 0;
    bombadeetle->shloogMoveAmount      = 0;
    bombadeetle->goalCount             = 0;
    bombadeetle->goalAnimating         = false;
    // bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT; // See if it covers cross levels
    bombadeetle->losePrompt = false;

    for (int i = 0; i < 4; i++)
    {
        bombadeetle->dontHaveArrowTimer[i] = 0;
    }

    bombadeetle->collisionX = -1;
    bombadeetle->collisionY = -1;

    for (int idx = 0; idx < BOMBADEETLE_COUNT; idx++)
    {
        bombadeetle->bombadeetles[idx].direction = DIRECTION_NONE;
    }

    for (int idx = 0; idx < GRIDHEIGHT * GRIDWIDTH; idx++)
    {
        tileIndex = bombadeetle->mapFile.bombadeetleSpawn[idx];
        if (tileIndex & DIRECTION_N || tileIndex & DIRECTION_E || tileIndex & DIRECTION_S || tileIndex & DIRECTION_W)
        {
            ESP_LOGI(TAG, "Bombadeetle! %d", bombadeetle->goalCount);
            if (bombadeetleIndex >= BOMBADEETLE_COUNT)
                continue;

            bombadeetle->goalCount++;
            bombadeetle->bombadeetles[bombadeetleIndex].direction = tileIndex;
            bombadeetle->bombadeetles[bombadeetleIndex].tileX     = idx % GRIDWIDTH;
            bombadeetle->bombadeetles[bombadeetleIndex].tileY     = idx / GRIDWIDTH;
            bombadeetle->bombadeetles[bombadeetleIndex].locX
                = bombadeetle->bombadeetles[bombadeetleIndex].tileX * TILESIZE;
            bombadeetle->bombadeetles[bombadeetleIndex].locY
                = (bombadeetle->bombadeetles[bombadeetleIndex].tileY * TILESIZE);
            bombadeetle->bombadeetles[bombadeetleIndex].frame = 0;
            bombadeetleIndex++;
        }

        tileIndex = bombadeetle->mapFile.shloogSpawn[idx];
        if (tileIndex & DIRECTION_N || tileIndex & DIRECTION_E || tileIndex & DIRECTION_S || tileIndex & DIRECTION_W)
        {
            if (shloogIndex >= SHLOOG_MAX_COUNT)
                continue;

            bombadeetle->shloogs[shloogIndex].direction = tileIndex;
            bombadeetle->shloogs[shloogIndex].tileX     = idx % GRIDWIDTH;
            bombadeetle->shloogs[shloogIndex].tileY     = idx / GRIDWIDTH;
            bombadeetle->shloogs[shloogIndex].locX      = bombadeetle->shloogs[shloogIndex].tileX * TILESIZE;
            bombadeetle->shloogs[shloogIndex].locY
                = (bombadeetle->shloogs[shloogIndex].tileY * TILESIZE) + SHLOOG_HEIGHT_OFFSET;
            bombadeetle->shloogs[shloogIndex].frame = 0;

            shloogIndex++;
        }
    }
}

static bool bombadeetleMove(int tile, int direction)
{
    return (tile & direction) == 0;
}

static int bombadeetleRight(int direction)
{
    switch (direction)
    {
        case DIRECTION_W:
            return DIRECTION_N;
        case DIRECTION_N:
            return DIRECTION_E;
        case DIRECTION_E:
            return DIRECTION_S;
        case DIRECTION_S:
            return DIRECTION_W;
    }

    return direction;
}

static int bombadeetleLeft(int direction)
{
    switch (direction)
    {
        case DIRECTION_W:
            return DIRECTION_S;
        case DIRECTION_S:
            return DIRECTION_E;
        case DIRECTION_E:
            return DIRECTION_N;
        case DIRECTION_N:
            return DIRECTION_W;
    }

    return direction;
}

static int bombadeetleTurnAround(int direction)
{
    switch (direction)
    {
        case DIRECTION_W:
            return DIRECTION_E;
        case DIRECTION_E:
            return DIRECTION_W;
        case DIRECTION_N:
            return DIRECTION_S;
        case DIRECTION_S:
            return DIRECTION_N;
    }

    return direction;
}

static void bombadeetleMainLoop(int64_t elapsedUs)
{
    bombadeetleBackgroundUpdate(elapsedUs);
    switch (bombadeetle->state)
    {
        case STATE_SWADGEMENU:
            bombadeetleSwadgeMenuLoop(elapsedUs);
            break;
        case STATE_MENU:
            bombadeetleMenuLoop(elapsedUs);
            break;
        case STATE_INSTRUCTIONS:
            bombadeetleInstructionsLoop(elapsedUs);
            break;
        case STATE_STAGESELECT:
            bombadeetleStageSelectLoop(elapsedUs);
            break;
        case STATE_FINAL:
            bombadeetleFinalWinLoop(elapsedUs);            
            break;
        default:
            bombadeetleGameLoop(elapsedUs);
            break;
    }
}

static void bombadeetleSwadgeMenuLoop(int16_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            bombadeetle->menu = menuButton(bombadeetle->menu, evt);
        }
    }


    // When exiting the menu, this still gets called one last time.
    if (!bombadeetle->gameStarted)
    {
        drawMenuZorldo(bombadeetle->menu, bombadeetle->renderer, elapsedUs);
        if (bombadeetle->menu->title == bombadeetleSettingStr)
        {
            drawRectFilled(SWADGEMENU_TILE_X, SWADGEMENU_TILE_Y, SWADGEMENU_TILE_X+ SWADGEMENU_TILE_WIDTH,SWADGEMENU_TILE_Y + SWADGEMENU_TILE_HEIGHT, colorSetA[bombadeetle->tileSet]);
            drawRectFilled(SWADGEMENU_TILE_X + SWADGEMENU_TILE_H_OFFSET, SWADGEMENU_TILE_Y, SWADGEMENU_TILE_X+ SWADGEMENU_TILE_WIDTH + SWADGEMENU_TILE_H_OFFSET,SWADGEMENU_TILE_Y + SWADGEMENU_TILE_HEIGHT, colorSetB[bombadeetle->tileSet]);
        }
    }
}

static void bombadeetleMenuLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;

    if (bombadeetle->renderer->ledsOn)
    {

        for(int i = 0; i < CONFIG_NUM_LEDS; i++)
        {
            bombadeetle->renderer->leds[i].r = 0;
            bombadeetle->renderer->leds[i].g = 0;
            bombadeetle->renderer->leds[i].b = 0;
        }

        // // Set LEDs
        setLeds(bombadeetle->renderer->leds, CONFIG_NUM_LEDS);
    }

    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (evt.button & PB_DOWN)
            {
                
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);
                bombadeetle->mainSelectIndex++;

                if (bombadeetle->mainSelectIndex > 2)
                {
                    bombadeetle->mainSelectIndex = 2;
                }
            }

            //HIGH_TOM
            if (evt.button & PB_UP)
            {
                bombadeetle->mainSelectIndex--;
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                if (bombadeetle->mainSelectIndex < 0)
                {
                    bombadeetle->mainSelectIndex = 0;
                }
            }

            if (evt.button & PB_A)
            {
                switch (bombadeetle->mainSelectIndex)
                {
                    case 0:
                        bombadeetle->state     = STATE_STAGESELECT;
                        bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT;
                        break;
                    case 1:
                        bombadeetle->state = STATE_INSTRUCTIONS;
                        bombadeetleUpdateInstructionsTrophy();
                       
                        break;
                    default:
                        switchToSwadgeMode(&mainMenuMode);
                        break;
                }
            }
        }
    }

    bombadeetleDrawMenu();
}

static void bombadeetleBackgroundUpdate(int64_t elapsedUs)
{
    int16_t tick = elapsedUs / 1000;

    bombadeetle->animationTime += tick;
    if (bombadeetle->animationTime > ANIMATIONSPEED)
    {
        bombadeetle->animationTime -= ANIMATIONSPEED;

        if (bombadeetle->backgroundMoving)
        {
            bombadeetle->backgroundOffset += bombadeetle->backgroundSpeed;
            bombadeetle->backgroundOffset %= 16;
        }
    }

    // TODO: Fix this so you're not doing it in three different places.
    linearTouch_t touches[2] = {0};
    getTouchLinear(touches, ARRAY_SIZE(touches));
    for (uint8_t tIdx = 0; tIdx < ARRAY_SIZE(touches); tIdx++)
    {
        if (touches[tIdx].touched && tIdx == 1)
        {
            int8_t speed = touches[tIdx].position / 125;
            if (speed < 0)
                speed = 0;
            if (speed > 8)
                speed = 8;

            if (bombadeetle->backgroundSpeed != speed)
            {
                bombadeetle->backgroundSpeed = speed;
            }
        }

        int speed = touches[tIdx].position / 125;
        if (touches[tIdx].touched && tIdx == 0)
        {
            if (speed % 2 == 1)
                speed--;

            if (speed < 2)
                speed = 2;
            if (speed > 8)
                speed = 8;
            bombadeetle->gameSpeed = speed;
        }
    }
}

static void bombadeetleInstructionsLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            bool success = false;
            if (evt.button & PB_B)
            {
                bombadeetle->state = bombadeetle->lastState;
            }

            if (evt.button & PB_LEFT)
            {
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);
                bombadeetle->instructionsPage--;
                if (bombadeetle->instructionsPage < 0)
                {
                    bombadeetle->instructionsPage = INSTRUCTIONS_COUNT - 1;
                }

                if (bombadeetle->instructionsPage  < ARRAY_SIZE(bombadeetleReadInstructions) - 1)
                {
                    success = true;
                    bombadeetleReadInstructions[bombadeetle->instructionsPage] = true;

                    for (int i = 0; i < ARRAY_SIZE(bombadeetleReadInstructions); i++)
                    {
                        if (bombadeetleReadInstructions[i] != true)
                        {
                            success = true;
                        }
                        else {
                            break;
                        }
                    }
                }
            }

            if (evt.button & PB_RIGHT || evt.button & PB_A)
            {
                bombadeetle->instructionsPage++;
                bombadeetle->instructionsPage %= INSTRUCTIONS_COUNT;
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                
                if (bombadeetle->instructionsPage  < INSTRUCTIONS_COUNT - 1)
                {
                    success = true;
                    bombadeetleReadInstructions[bombadeetle->instructionsPage] = true;

                    for (int i = 0; i < INSTRUCTIONS_COUNT; i++)
                    {
                        if (bombadeetleReadInstructions[i] != true)
                        {
                            success = true;
                        }
                        else {
                            break;
                        }
                    }
                }
            }

            if (success)
            {
                trophyUpdate(&bombadeetleTrophies[BT_INSTRUCTIONS],  true, true);
            }
        }
    }

    bombadeetleDrawBackground();

    drawWsgSimple(&bombadeetle->genericBackground, BG_POPUP_X, BG_POPUP_Y);
    switch (bombadeetle->instructionsPage)
    {
        case 0:            
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Bombadeetles move straight", 35, 0 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Bombadeetles turn on walls", 37, 50 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Bombadeetles turn on arrows", 35, 100 + TEXT_FINAL_OFFSETY);
            
            drawWsgSimple(&bombadeetle->bombadeetleSprites[0], 120, 25 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->bombadeetleSprites[1], 145, 25 + TEXT_FINAL_OFFSETY);

            drawWsgSimple(&bombadeetle->walls[0], 125, 75 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->walls[1], 145, 85 + TEXT_FINAL_OFFSETY);

            drawWsgSimple(&bombadeetle->bombadeetleSprites[1], 120, 125 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->arrows[1], 155, 125 + TEXT_FINAL_OFFSETY);

            break;
        case 1:         
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Press 'A' and Dpad for arrows", 30, 0 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Press 'A' to remove arrow", 40, 50 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Press 'B' to start and", 65, 100 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "reset bombadeetles run", 60, 120 + TEXT_FINAL_OFFSETY);

            drawWsgSimple(&bombadeetle->arrows[0], 85, TEXT_FINAL_OFFSETY + 25);
            drawWsgSimple(&bombadeetle->arrows[1], 115, TEXT_FINAL_OFFSETY + 25);
            drawWsgSimple(&bombadeetle->arrows[2], 145, TEXT_FINAL_OFFSETY + 25);
            drawWsgSimple(&bombadeetle->arrows[3], 175, TEXT_FINAL_OFFSETY + 25);
            drawWsgSimple(&bombadeetle->cursor[0],135,TEXT_FINAL_OFFSETY + 75);
            break;
        case 2:
            
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Bombadeetles fall in holes", 40, 0 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Shloogs eat bombadeetles", 40, 50 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Teleporters teleport things", 40, 100 + TEXT_FINAL_OFFSETY);
            
            drawWsgSimple(&bombadeetle->bombadeetleSprites[0], 120, 25 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->holeSprite, 145, 25 + TEXT_FINAL_OFFSETY);
            
            drawWsgSimple(&bombadeetle->bombadeetleSprites[0], 145, 75 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->shloogSprites[0], 125, 70 + TEXT_FINAL_OFFSETY);
            
            drawWsgSimple(&bombadeetle->teleporterSprites[0], 135, 125 + TEXT_FINAL_OFFSETY);
            

            break;
        default:
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Send Bombadeetles home", 45, 0 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Avoid the shloogs and holes", 40, 50 + TEXT_FINAL_OFFSETY);
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "Get all Bombadeetles home", 40, 100 + TEXT_FINAL_OFFSETY);

            drawWsgSimple(&bombadeetle->bombadeetleSprites[1], 120, 25 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->goal[0], 145, 25 + TEXT_FINAL_OFFSETY);            
            drawWsgSimple(&bombadeetle->holeSprite, 145, 75 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->shloogSprites[7], 125, 70 + TEXT_FINAL_OFFSETY);
            drawWsgSimple(&bombadeetle->goal[GOAL_WINFR], 135, 125 + TEXT_FINAL_OFFSETY);
            break;

    }
    
    char buffer[16];
    sprintf(buffer, "  / %d", 4);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, buffer, 128, 155 + TEXT_FINAL_OFFSETY);
    sprintf(buffer, "%d", ((int)bombadeetle->instructionsPage + 1));
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, buffer, 128, 155 + TEXT_FINAL_OFFSETY);

}

static void bombadeetleStageSelectLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;

    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (evt.button & PB_DOWN)
            {
                bombadeetle->stageSelectIndex += 5;
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                if (bombadeetle->stageSelectIndex >= 20)
                {
                    bombadeetle->stageSelectIndex %= 20;
                }
            }

            if (evt.button & PB_UP)
            {
                bombadeetle->stageSelectIndex -= 5;
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                if (bombadeetle->stageSelectIndex < 0)
                {
                    bombadeetle->stageSelectIndex += 20;
                }
            }

            if (evt.button & PB_LEFT)
            {
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);
                if (bombadeetle->stageSelectIndex == 0 && bombadeetle->stageSelectPageIndex > 0)
                {
                    bombadeetle->stageSelectPageIndex--;
                    bombadeetle->stageSelectIndex = 19;
                }
                else if (bombadeetle->stageSelectIndex % 5 != 0)
                {
                    bombadeetle->stageSelectIndex--;
                }
                else
                {
                    bombadeetle->stageSelectIndex += 4;
                }
            }

            if (evt.button & PB_RIGHT)
            {
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                if (bombadeetle->stageSelectIndex == 19
                    && (bombadeetle->stageSelectPageIndex * 20) < bombadeetle->levelMax)
                {
                    bombadeetle->stageSelectPageIndex++;
                    bombadeetle->stageSelectIndex = 0;
                }
                else if (bombadeetle->stageSelectIndex % 5 != 4)
                {
                    bombadeetle->stageSelectIndex++;
                }
                else
                {
                    bombadeetle->stageSelectIndex -= 4;
                }
            }

            if (evt.button & PB_A)
            {
                bombadeetle->levelIndex = bombadeetle->stageSelectIndex + (bombadeetle->stageSelectPageIndex * 20);
                bombadeetle->state      = STATE_PLACING;

                
                globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_PLACE_IT], MIDI_BGM);
                globalMidiPlayerGet(MIDI_BGM)->loop = true;

                bombadeetleImportMap(bombadeetle->levelIndex);
                bombadeetleLoadMap();
            }

            if (evt.button & PB_B)
            {
                bombadeetle->state     = STATE_MENU;
                bombadeetle->lastState = STATE_MENU;
            }

            if (bombadeetle->stageSelectIndex + (bombadeetle->stageSelectPageIndex * 20) >= bombadeetle->levelMax)
            {
                bombadeetle->stageSelectIndex = (bombadeetle->levelMax) % 20;

                if (bombadeetle->stageSelectIndex < 0)
                    bombadeetle->stageSelectIndex = 0;
            }

            if (bombadeetle->stageSelectIndex + (bombadeetle->stageSelectPageIndex * 20)
                >= ARRAY_SIZE(bombadeetleLevels))
            {
                bombadeetle->stageSelectIndex = (ARRAY_SIZE(bombadeetleLevels) - 1) % 20;
            }

            bombadeetleGetLevelData(bombadeetle->stageSelectIndex + (bombadeetle->stageSelectPageIndex * 20));
        }
    }

    bombadeetleDrawSelect();
}

static void bombadeetleFinalWinLoop(int64_t elapsedUs)
{
        buttonEvt_t evt;
    bombadeetleBackgroundUpdate(elapsedUs);

    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (evt.button & PB_START || evt.button & PB_B || evt.button & PB_A)
            {
                bombadeetle->state = STATE_MENU;
                globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_MENU], MIDI_BGM);
                globalMidiPlayerGet(MIDI_BGM)->loop = true;
            }
        }
    }

    bombadeetleDrawFinalWin();
}

static void bombadeetlePauseMenu(int64_t elapsedUs)
{
    buttonEvt_t evt;
    bombadeetleBackgroundUpdate(elapsedUs);

    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (evt.button & PB_START || evt.button & PB_B)
            {
                bombadeetle->paused = false;
            }

            if (evt.button & PB_UP)
            {
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                bombadeetle->mainSelectIndex--;
                if (bombadeetle->mainSelectIndex < 0)
                    bombadeetle->mainSelectIndex = 0;
            }

            if (evt.button & PB_DOWN)
            {
                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, CLAVES, SFX_SELECT_VOLUME);

                bombadeetle->mainSelectIndex++;
                if (bombadeetle->mainSelectIndex > 1)
                    bombadeetle->mainSelectIndex = 1;
            }

            if (evt.button & PB_A)
            {
                switch (bombadeetle->mainSelectIndex)
                {
                    case 0:                    
                        bombadeetle->state = STATE_INSTRUCTIONS;

                        bombadeetleUpdateInstructionsTrophy();
                        
                        break;
                    case 1:
                    
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_MENU], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;
                        bombadeetle->state     = STATE_STAGESELECT;
                        bombadeetle->paused    = false;
                        bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT;
                        break;
                }
            }
        }
    }

    bombadeetleDrawPause();
}

static void bombadeetleGameLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;
    int16_t tick           = elapsedUs / 1000;
    int8_t gridIndex       = bombadeetle->cursorX + (bombadeetle->cursorY * GRIDWIDTH);
    bool bombadeetleUpdate = false;
    bool shloogUpdate      = false;
    int8_t winCount        = 0;

    for (int i = 0; i < 4; i++)
    {
        if (bombadeetle->dontHaveArrowTimer[i] > 0)
        {
            bombadeetle->dontHaveArrowTimer[i] -= tick;
        }
    }

    if (bombadeetle->paused)
    {
        bombadeetlePauseMenu(elapsedUs);
        return;
    }

    if (bombadeetle->renderer->ledsOn && bombadeetle->ledTimer > 0)
    {
        // ESP_LOGI(TAG, "%d", bombadeetle->ledTimer);
        bombadeetle->ledTimer      -= tick;

        for(int i = 0; i < CONFIG_NUM_LEDS; i++)
        {
            if (bombadeetle->renderer->leds[i].r >= FADE_SPEED && (bombadeetle->ledTimer > 0) )
            {
                bombadeetle->renderer->leds[i].r -= FADE_SPEED;
            }
            else
            {
                bombadeetle->renderer->leds[i].r = 0;
            }

            if (bombadeetle->renderer->leds[i].g >= FADE_SPEED && (bombadeetle->ledTimer > 0) )
            {
                bombadeetle->renderer->leds[i].g -= FADE_SPEED;
            }
            else
            {
                bombadeetle->renderer->leds[i].g = 0;
            }

            if (bombadeetle->renderer->leds[i].b >= FADE_SPEED && (bombadeetle->ledTimer > 0) )
            {
                bombadeetle->renderer->leds[i].b -= FADE_SPEED;
            }
            else
            {
                bombadeetle->renderer->leds[i].b = 0;
            }
        }


        if (bombadeetle->ledTimer < 0) 
        {
            ESP_LOGI(TAG, "Done!");
            bombadeetle->ledTimer = 0;    
        }
    }

    bombadeetle->animationTime += tick;
    if (bombadeetle->animationTime > ANIMATIONSPEED)
    {
        bombadeetle->animationTime -= ANIMATIONSPEED;

        if (bombadeetle->backgroundMoving)
        {
            bombadeetle->backgroundOffset += bombadeetle->backgroundSpeed;
            bombadeetle->backgroundOffset %= 16;
        }
        

        bombadeetle->teleporterFrame++;
        bombadeetle->teleporterFrame %= ARRAY_SIZE(bombadeetleTeleporter);

        for (int i = 0; i < BOMBADEETLE_COUNT; i++)
        {
            if (bombadeetle->bombadeetles[i].direction != 0)
            {
                bombadeetle->bombadeetles[i].frame++;
                bombadeetle->bombadeetles[i].frame %= BOMBADEETLE_FRAMECOUNT;
            }
        }

        for (int i = 0; i < SHLOOG_MAX_COUNT; i++)
        {
            if (bombadeetle->shloogs[i].direction != 0)
            {
                bombadeetle->shloogs[i].frame++;
                bombadeetle->shloogs[i].frame %= BOMBADEETLE_FRAMECOUNT;
            }
        }
    }

    bombadeetle->cursorTime += tick;
    if (bombadeetle->cursorTime > CURSORSPEED)
    {
        bombadeetle->cursorTime -= CURSORSPEED;
        bombadeetle->cursorFrame++;
        bombadeetle->cursorFrame %= 4;
    }

    if (bombadeetle->cursorMoveTime > 0)
    {
        bombadeetle->cursorMoveTime -= tick;
    }

    switch (bombadeetle->state)
    {
        case STATE_WIN:
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (evt.button & PB_A)
                    {
                        bombadeetle->levelIndex++;
                        if (bombadeetle->levelIndex >= ARRAY_SIZE(bombadeetleLevels))
                        {
                            bombadeetle->levelIndex = ARRAY_SIZE(bombadeetleLevels) - 1;
                            
                            bombadeetle->state     = STATE_FINAL;
                            bombadeetle->paused    = false;
                            bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT;

                            //TODO: Play final win music
                            globalMidiPlayerStop(MIDI_BGM);
                            globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_WON], MIDI_BGM);
                            globalMidiPlayerGet(MIDI_BGM)->loop = true;

                            return;
                        }

                        bombadeetle->stageSelectPageIndex = bombadeetle->levelIndex / 20;
                        bombadeetle->stageSelectIndex     = bombadeetle->levelIndex % 20;

                        if (bombadeetle->levelIndex > bombadeetle->levelMax)
                        {
                            bombadeetle->levelMax = bombadeetle->levelIndex;
                            // Save max level
                            bombadeetleSaveLevelMax();
                        }

                        if (bombadeetle->successTime < TIMING_SUCCESS)
                        {
                            bombadeetle->successTime = TIMING_SUCCESS;
                        }
                        else
                        {
                            // Next map
                            
                            globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_PLACE_IT], MIDI_BGM);
                            globalMidiPlayerGet(MIDI_BGM)->loop = true;
                            bombadeetleImportMap(bombadeetle->levelIndex);
                            bombadeetleLoadMap();
                        }
                    }

                    if (evt.button & PB_B)
                    {
                        bombadeetle->levelIndex++;
                        if (bombadeetle->levelIndex >= ARRAY_SIZE(bombadeetleLevels))
                        {
                            bombadeetle->levelIndex = ARRAY_SIZE(bombadeetleLevels) - 1;
                        }

                        bombadeetle->stageSelectPageIndex = bombadeetle->levelIndex / 20;
                        bombadeetle->stageSelectIndex     = bombadeetle->levelIndex % 20;

                        if (bombadeetle->levelIndex > bombadeetle->levelMax)
                        {
                            bombadeetle->levelMax = bombadeetle->levelIndex;
                            // Save max level
                            bombadeetleSaveLevelMax();
                        }
                        // Reset map
                        
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_MENU], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;
                        bombadeetle->state     = STATE_STAGESELECT;
                        bombadeetle->paused    = false;
                        bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT;
                    }

                    if (bombadeetle->levelIndex >= ARRAY_SIZE(bombadeetleLevels))
                    {
                        bombadeetle->levelIndex = ARRAY_SIZE(bombadeetleLevels) - 1;
                    }
                    bombadeetleGetLevelData(bombadeetle->levelIndex);
                }
            }
        case STATE_RUNNING:
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (evt.button & PB_B)
                    {
                        // Reset map
                        
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_PLACE_IT], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;

                        bombadeetleLoadMap();
                    }

                    if (evt.button & PB_START)
                    {
                        bombadeetle->paused    = !bombadeetle->paused;
                        bombadeetle->lastState = bombadeetle->state;
                    }
                }
            }

        case STATE_PLACING:
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (bombadeetle->building)
                    {
                        if (evt.button & PB_DOWN)
                        {
                            if (bombadeetle->mapFile.down)
                            {
                                bombadeetle->mapFile.down--;
                                bombadeetle->grid[gridIndex] = DIRECTION_S;

                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, SFX_SELECT_VOLUME);
                                bombadeetle->building = false;
                            }
                            else
                            {
                                bombadeetle->dontHaveArrowTimer[2] = NOMORE_DURATION;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, COWBELL, 0x7F);
                                // Play sfx ZIRO!
                            }
                        }
                        else if (evt.button & PB_UP)
                        {
                            if (bombadeetle->mapFile.up)
                            {
                                bombadeetle->mapFile.up--;
                                bombadeetle->grid[gridIndex] = DIRECTION_N;

                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, SFX_SELECT_VOLUME);
                                bombadeetle->building = false;
                            }
                            else
                            {
                                bombadeetle->dontHaveArrowTimer[3] = NOMORE_DURATION;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, COWBELL, 0x7F);

                                // Play sfx ZIRO!
                            }
                        }
                        else if (evt.button & PB_LEFT)
                        {
                            if (bombadeetle->mapFile.left)
                            {
                                bombadeetle->grid[gridIndex] = DIRECTION_W;
                                bombadeetle->mapFile.left--;

                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, SFX_SELECT_VOLUME);
                                bombadeetle->building = false;
                            }
                            else
                            {
                                bombadeetle->dontHaveArrowTimer[1] = NOMORE_DURATION;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, COWBELL, 0x7F);
                                // Play sfx ZIRO!
                            }
                        }
                        else if (evt.button & PB_RIGHT)
                        {
                            if (bombadeetle->mapFile.right)
                            {
                                bombadeetle->grid[gridIndex] = DIRECTION_E;
                                bombadeetle->mapFile.right--;

                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, SFX_SELECT_VOLUME);
                                bombadeetle->building = false;
                            }
                            else
                            {
                                bombadeetle->dontHaveArrowTimer[0] = NOMORE_DURATION;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, COWBELL, 0x7F);
                                // Play sfx ZIRO!
                            }
                        }
                    }
                    else
                    {
                        if (evt.button & PB_DOWN)
                        {
                            bombadeetle->cursorY++;
                            bombadeetle->cursorMoveTime = MOVETIME;

                            bombadeetle->timeHeldDireciton = 0;
                            bombadeetle->holdingDir        = PB_DOWN;
                        }
                        else if (evt.button & PB_UP)
                        {
                            bombadeetle->cursorY--;
                            bombadeetle->cursorMoveTime = MOVETIME;

                            bombadeetle->timeHeldDireciton = 0;
                            bombadeetle->holdingDir        = PB_UP;
                        }
                        else if (evt.button & PB_LEFT)
                        {
                            bombadeetle->cursorX--;
                            bombadeetle->cursorMoveTime = MOVETIME;

                            bombadeetle->timeHeldDireciton = 0;
                            bombadeetle->holdingDir        = PB_LEFT;
                        }
                        else if (evt.button & PB_RIGHT)
                        {
                            bombadeetle->cursorX++;
                            bombadeetle->cursorMoveTime = MOVETIME;

                            bombadeetle->timeHeldDireciton = 0;
                            bombadeetle->holdingDir        = PB_RIGHT;
                        }
                    }

                    if (evt.button & PB_B && !bombadeetle->building)
                    {
                        bombadeetle->state        = STATE_RUNNING;
                        bombadeetle->timeRunning  = 0;
                        bombadeetle->trackLoop    = false;
                        bombadeetle->teleporterUse = false;
                        
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_GO], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;

                        bombadeetle->gameMoveTick = 0;
                        bombadeetleCheckShloogs(false);
                        bombadeetleCheckBombadeetles(false);
                    }

                    if (evt.button & PB_START)
                    {
                        bombadeetle->paused    = !bombadeetle->paused;
                        bombadeetle->lastState = bombadeetle->state;
                    }
                }

                if (evt.button & PB_A)
                {
                    bombadeetle->holdingDir = 0;

                    if (evt.down)
                    {
                        switch (bombadeetle->grid[gridIndex])
                        {
                            case DIRECTION_N:
                                bombadeetle->mapFile.up++;
                                bombadeetle->building        = false;
                                bombadeetle->grid[gridIndex] = 0;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, 0x7F);

                                break;
                            case DIRECTION_S:
                                bombadeetle->mapFile.down++;
                                bombadeetle->building        = false;
                                bombadeetle->grid[gridIndex] = 0;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, 0x7F);
                                break;

                            case DIRECTION_E:
                                bombadeetle->mapFile.right++;
                                bombadeetle->building        = false;
                                bombadeetle->grid[gridIndex] = 0;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, 0x7F);
                                break;

                            case DIRECTION_W:
                                bombadeetle->mapFile.left++;
                                bombadeetle->building        = false;
                                bombadeetle->grid[gridIndex] = 0;
                                midiNoteOn(globalMidiPlayerGet(MIDI_SFX), 9, TAMBOURINE, 0x7F);
                                break;
                            default:
                                bombadeetle->building = true;
                                break;
                        }
                    }
                    else
                    {
                        bombadeetle->building = false;
                    }
                }
                else
                {
                    if (!evt.down)
                    {
                        if (evt.button & bombadeetle->holdingDir)
                        {
                            bombadeetle->holdingDir = 0;
                        }
                    }
                }
            }

            if (bombadeetle->holdingDir != 0)
            {
                bombadeetle->timeHeldDireciton += tick;
                if (bombadeetle->timeHeldDireciton > MINHELD_DURATION)
                {
                    bombadeetle->timeHeldDireciton -= HELD_SPEED;

                    switch (bombadeetle->holdingDir)
                    {
                        case PB_UP:
                            bombadeetle->cursorY--;
                            break;
                        case PB_DOWN:
                            bombadeetle->cursorY++;
                            break;
                        case PB_LEFT:
                            bombadeetle->cursorX--;
                            break;
                        case PB_RIGHT:
                            bombadeetle->cursorX++;
                            break;
                        default:
                            break;
                    }
                }
            }
            break;
        case STATE_COLLISION:
            if (bombadeetle->menuTimer > 0)
            {
                bombadeetle->menuTimer -= tick;
                if (bombadeetle->menuTimer < 0)
                {
                    bombadeetle->menuTimer  = 0;
                    bombadeetle->losePrompt = true;
                }
            }
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (evt.button & PB_B)
                    {
                        // Reset map
                        
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_PLACE_IT], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;
                        bombadeetleLoadMap();
                    }

                    if (bombadeetle->menuTimer <= 0)
                    {
                        if (evt.button & PB_A)
                        {
                            // Reset map
                            
                            globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_MENU], MIDI_BGM);
                            globalMidiPlayerGet(MIDI_BGM)->loop = true;
                            bombadeetle->state     = STATE_STAGESELECT;
                            bombadeetle->gameSpeed = DEFAULT_MOVE_AMOUNT;
                        }
                    }
 
                    if (evt.button & PB_START)
                    {
                        globalMidiPlayerPlaySong(&bombadeetle->music[MUSIC_PLACE_IT], MIDI_BGM);
                        globalMidiPlayerGet(MIDI_BGM)->loop = true;

                        bombadeetleImportMap(bombadeetle->levelIndex);
                        bombadeetleLoadMap();
                    }
                }
            }
            break;
        default:
            break;
    }

    // Level updating
    if (bombadeetle->state == STATE_RUNNING)
    {
        bombadeetle->gameMoveTime += tick;
        bombadeetle->timeRunning += tick;

        while (bombadeetle->gameMoveTime >= GAME_MOVE_TIME)
        {
            bombadeetle->gameMoveTime -= GAME_MOVE_TIME;

            bombadeetle->gameMoveTick++;
            bombadeetle->gameMoveTick %= 200;
            shloogUpdate      = false;
            bombadeetleUpdate = false;

            if (bombadeetle->gameMoveTick % BOMBADEETLE_MOVE_TIME == 0)
            {
                bombadeetle->bombadeetleMoveAmount += bombadeetle->gameSpeed;
                if (bombadeetle->bombadeetleMoveAmount >= TILESIZE)
                {
                    bombadeetle->bombadeetleMoveAmount = 0;
                    bombadeetleUpdate                  = true;
                }
            }

            if (bombadeetle->gameMoveTick % SHLOOG_MOVE_TIME == 0)
            {
                bombadeetle->shloogMoveAmount += bombadeetle->gameSpeed;

                if (bombadeetle->shloogMoveAmount >= TILESIZE)
                {
                    bombadeetle->shloogMoveAmount = 0;
                    shloogUpdate                  = true;
                }
            }

            bombadeetleCheckBombadeetles(bombadeetleUpdate);
            bombadeetleCheckShloogs(shloogUpdate);

            if (bombadeetle->state == STATE_COLLISION)
            {
                break;
            }
        }

        if (bombadeetle->goalAnimating)
        {
            bombadeetle->goalTime += tick;
            if (bombadeetle->goalTime >= 75)
            {
                bombadeetle->goalTime -= 75;
                bombadeetle->goalFrame++;

                if (bombadeetle->goalFrame >= ARRAY_SIZE(bombadeetleGoalAnimation))
                {
                    bombadeetle->goalFrame     = 0;
                    bombadeetle->goalAnimating = false;
                }
            }
        }

        for (int idx = 0; idx < BOMBADEETLE_COUNT; idx++)
        {
            if (bombadeetle->bombadeetles[idx].goal)
            {
                winCount++;
            }
        }

        if (winCount >= bombadeetle->goalCount)
        {
            ESP_LOGI(TAG, "WIN!");
            bombadeetle->state       = STATE_WIN;
            bombadeetle->successTime = 0;
            bombadeetleLEDGoal(LED_GREEN);

            bool hasTeleporter = false;
            for (int i = 0; i < GRIDHEIGHT * GRIDWIDTH; i ++)
            {
                if (bombadeetle->map[i] & TELEPORT)
                {
                    hasTeleporter = true;
                    break;
                }
            }
            if (hasTeleporter && bombadeetle->teleporterUse == false)
            {
                ESP_LOGI(TAG, "FINE! Don't use my teleporters.");
                trophyUpdate(&bombadeetleTrophies[BT_NOTELEPORTS], true, true);
            }

            //Check if all arrows were used
            if (bombadeetle->mapFile.up > 0 || bombadeetle->mapFile.down > 0 || bombadeetle->mapFile.left > 0 || bombadeetle->mapFile.right > 0)
            {
                trophyUpdate(&bombadeetleTrophies[BT_MORE_OR_LESS],  true, true);
            }

            //globalMidiPlayerStop(MIDI_BGM);
            globalMidiPlayerPlaySong(&bombadeetle->music[STINGER_WIN], MIDI_BGM);
            globalMidiPlayerGet(MIDI_BGM)->loop = false;

            // if (&bombadeetle->levelIndex >= ARRAY_SIZE(bombadeetleLevels))
            if (bombadeetle->levelIndex >= ARRAY_SIZE(bombadeetleLevels) - 1)
            {
                ESP_LOGI(TAG,"SHOW ACHIEVEMENT!");
                trophyUpdate(&bombadeetleTrophies[BT_COMPLETE],  true, true);
            }

        }
    }

    if (bombadeetle->state == STATE_WIN || (bombadeetle->state == STATE_COLLISION && bombadeetle->losePrompt))
    {
        bombadeetle->successTime += tick; 
        if (bombadeetle->goalAnimating)
        {
            bombadeetle->goalTime += tick;
            if (bombadeetle->goalTime >= 75)
            {
                bombadeetle->goalTime -= 75;
                bombadeetle->goalFrame++;

                if (bombadeetle->goalFrame >= ARRAY_SIZE(bombadeetleGoalAnimation))
                {
                    bombadeetle->goalFrame     = 0;
                    bombadeetle->goalAnimating = false;
                }
            }
        }
        
        if (bombadeetle->state == STATE_COLLISION && bombadeetle->successTime > TIMING_SUCCESS)
        {
            bombadeetle->successTime = TIMING_SUCCESS;
        } else if (bombadeetle->successTime > TIMING_SUCCESS + TIMING_DELAY)
        {
            bombadeetle->successTime = TIMING_SUCCESS + TIMING_DELAY;
        }
    }

    if (bombadeetle->cursorY >= GRIDHEIGHT)
    {
        bombadeetle->cursorY = GRIDHEIGHT - 1;
    }
    if (bombadeetle->cursorY < 0)
    {
        bombadeetle->cursorY = 0;
    }
    if (bombadeetle->cursorX < 0)
    {
        bombadeetle->cursorX = 0;
    }
    if (bombadeetle->cursorX >= GRIDWIDTH)
    {
        bombadeetle->cursorX = GRIDWIDTH - 1;
    }
    
    if (bombadeetle->trackLoop == false && bombadeetle->timeRunning > 27000)
    {
        bombadeetle->trackLoop = true;
        //ESP_LOGI(TAG, "%d", bombadeetle->timeRunning);
        trophyUpdate(&bombadeetleTrophies[BT_TRACKLOOP],  true, true);

    }

    bombadeetleDrawGame();
}

static void bombadeetleDrawBackground()
{
    for (int x = -1; x < 19; x++)
    {
        for (int y = -1; y < 17; y++)
        {
            drawWsgSimple(&bombadeetle->backgroundTile, (x * 16) + bombadeetle->backgroundOffset,
            (y * 16) + bombadeetle->backgroundOffset);
        }
    }

    if (bombadeetle->renderer->ledsOn)
    {
        setLeds(bombadeetle->renderer->leds, CONFIG_NUM_LEDS);
    }
}

static void bombadeetleDrawSelect()
{
    bombadeetleDrawBackground();

    drawWsgSimple(&bombadeetle->genericBackground, BG_POPUP_X, BG_POPUP_Y);
    drawWsgSimple(&bombadeetle->stageSelect, 40, 37);

    char buffer[32];
    int displayIndex = 0;
    int maxLevels    = ARRAY_SIZE(bombadeetleLevels);

    for (int8_t idx = 0; idx < 20; idx++)
    {
        displayIndex = (idx + (bombadeetle->stageSelectPageIndex * 20)) + 1;

        if (displayIndex > maxLevels)
            continue;
        if (displayIndex - 1 > bombadeetle->levelMax)
        {
            break;
        }

        if (idx == bombadeetle->stageSelectIndex)
        {
            drawWsgSimple(&bombadeetle->stageActiveSelectButton, OFFSETSELECTBUTTON_X + ((idx % 5) * 42),
                          OFFSETSELECTBUTTON_Y + ((idx / 5) * 32));
        }
        else
        {
            drawWsgSimple(&bombadeetle->stageSelectButton, OFFSETSELECTBUTTON_X + ((idx % 5) * 42),
                          OFFSETSELECTBUTTON_Y + ((idx / 5) * 32));
        }

        if (displayIndex < 10)
        {
            sprintf(buffer, "0%d", displayIndex);
        }
        else
        {
            sprintf(buffer, "%d", displayIndex);
        }

        drawText(&bombadeetle->mainFont, c555, buffer, OFFSETSELECTBUTTON_X + ((idx % 5) * 42) + 10,
                 OFFSETSELECTBUTTON_Y + ((idx / 5) * 32) + 5);
    }

    if (strlen(bombadeetle->mapFile.name) > 0)
    {
        // ESP_LOGI(TAG,"%i", (int)sizeof(bombadeetle->mapFile.name));
        sprintf(buffer, "%s", bombadeetle->mapFile.name);
        drawText(&bombadeetle->mainFont, COLOR_SHADOW, buffer, (TFT_WIDTH - bombadeetle->mapFile.nameWidthOffset) / 2, 200);
    }

    // ESP_LOGI(TAG, "%d ", bombadeetle->mapFile.nameWidthOffset);
}

static void bombadeetleDrawFinalWin(void)
{
    bombadeetleDrawBackground();
    
    drawWsgSimple(&bombadeetle->genericBackground, BG_POPUP_X, BG_POPUP_Y);
    drawWsgSimple(&bombadeetle->finalTitle, 65, 35);   
    
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "You saved all of the", 65, 50 + TEXT_FINAL_OFFSETY);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "bombadeetles. Thank you!", 50, 80 + TEXT_FINAL_OFFSETY);
    


}

static void drawShadowText(paletteColor_t tColor,paletteColor_t bColor, const char* text, int16_t xOff, int16_t yOff)
{
    drawText(&bombadeetle->mainFont, bColor, text, xOff, yOff - 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff + 1, yOff - 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff - 1, yOff - 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff + 1, yOff + 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff - 1, yOff + 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff, yOff + 1);
    drawText(&bombadeetle->mainFont, bColor, text, xOff, yOff + 2);
    drawText(&bombadeetle->mainFont, bColor, text, xOff, yOff + 3);
    drawText(&bombadeetle->mainFont, bColor, text, xOff -1, yOff);
    drawText(&bombadeetle->mainFont, bColor, text, xOff + 1, yOff);
    drawText(&bombadeetle->mainFont, tColor, text, xOff, yOff);

}

// This is sloppy Troy, you need to be ashamed of yourself! >:(
static uint16_t bombadeetleGetTitleWidth(const font_t* font, const char* text, int max)
{
    uint16_t width = 0;
    uint8_t index  = 0;
    while (*text != 0)
    {
        if ((*text) >= ' ')
        {
            width += (font->chars[(*text) - ' '].width + 1);
        }
        text++;
        index++;
        if (index >= max)
            break;
    }
    // Delete trailing space
    if (0 < width)
    {
        width--;
    }

    return width;
}

static void bombadeetleDrawPause()
{
    bombadeetleDrawBackground();

    drawWsgSimple(&bombadeetle->pausedBackground, 15, 60);
    
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, ">", 65, (bombadeetle->mainSelectIndex == 0) ? 120 : 145);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "INSTRUCTIONS", 90, 120);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "STAGE SELECT", 90, 144);

}

static void bombadeetleDrawMenu()
{
    bombadeetleDrawBackground();

    drawWsgSimple(&bombadeetle->genericBackground, BG_POPUP_X, BG_POPUP_Y);
    drawWsgSimple(&bombadeetle->mainTitle, 40, 37);

    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "PLAY", bombadeetleTitleXLocations[0] + 20, 110);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "INSTRUCTIONS", bombadeetleTitleXLocations[1] + 20, 134);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, "EXIT", bombadeetleTitleXLocations[2] + 20, 158);
    drawShadowText(COLOR_TEXT, COLOR_SHADOW, ">", bombadeetleTitleXLocations[bombadeetle->mainSelectIndex], 110 + (bombadeetle->mainSelectIndex * 24));
}

static void bombadeetleDrawGame()
{
    int tileIndex = 0;
    bombadeetleDrawBackground();

    for (int y = 0; y < GRIDHEIGHT; y++)
    {
        for (int x = 0; x < GRIDWIDTH; x++)
        {
            tileIndex = (y * GRIDWIDTH) + x;
            drawWsgSimple(&bombadeetle->background.tiles[(x + y) % 2], OFFSETMAP_X + (x * 16), OFFSETMAP_Y + (y * 16));
            if (bombadeetle->grid[tileIndex] != 0)
            {
                drawWsgSimple(&bombadeetle->arrows[__builtin_ctz(bombadeetle->grid[tileIndex])],
                              OFFSETMAP_X + (x * 16 + 1), OFFSETMAP_Y + (y * 16) + 1);
            }
        }
    }

    for (int y = 0; y < GRIDHEIGHT; y++)
    {
        for (int x = 0; x < GRIDWIDTH; x++)
        {
            tileIndex = (y * GRIDWIDTH) + x;

            if (bombadeetle->map[tileIndex] & GOAL)
            {
                if (bombadeetle->goalAnimating)
                {
                    drawWsgSimple(&bombadeetle->goal[bombadeetleGoalAnimation[bombadeetle->goalFrame]],
                            OFFSETMAP_X + (x * TILESIZE), OFFSETMAP_Y + (y * TILESIZE));
                }
                else if (bombadeetle->state != STATE_WIN)
                {
                    drawWsgSimple(&bombadeetle->goal[GOAL_IDLE],
                            OFFSETMAP_X + (x * TILESIZE), OFFSETMAP_Y + (y * TILESIZE));
                }
                else {
                    drawWsgSimple(&bombadeetle->goal[GOAL_WINFR],
                              OFFSETMAP_X + (x * TILESIZE), OFFSETMAP_Y + (y * TILESIZE));
                }
                
            }

            if (bombadeetle->map[tileIndex] & HOLE)
            {
                drawWsgSimple(&bombadeetle->holeSprite, OFFSETMAP_X + (x * TILESIZE), OFFSETMAP_Y + (y * TILESIZE));
            }

            if (bombadeetle->map[tileIndex] & TELEPORT)
            {
                drawWsgSimple(&bombadeetle->teleporterSprites[bombadeetle->teleporterFrame],
                              OFFSETMAP_X + (x * TILESIZE), OFFSETMAP_Y + (y * TILESIZE));
            }
        }
    }
    //
    // Have to draw the walls on top of everything
    for (int y = 0; y < GRIDHEIGHT; y++)
    {
        for (int x = 0; x < GRIDWIDTH; x++)
        {
            tileIndex = (y * GRIDWIDTH) + x;

            if (y == 0)
            {
                drawWsgSimple(&bombadeetle->walls[1], OFFSETMAP_X + (x * TILESIZE) - 2,
                              OFFSETMAP_Y + (y * TILESIZE) - 2);
            }

            if (x == 0)
            {
                drawWsgSimple(&bombadeetle->walls[0], OFFSETMAP_X + ((x)*TILESIZE) - 2,
                              OFFSETMAP_Y + (y * TILESIZE) - 2);
            }

            if (bombadeetle->map[tileIndex] & WALL_E)
            {
                drawWsgSimple(&bombadeetle->walls[0], OFFSETMAP_X + ((x + 1) * TILESIZE) - 2,
                              OFFSETMAP_Y + (y * TILESIZE) - 2);
            }

            if (bombadeetle->map[tileIndex] & WALL_S)
            {
                drawWsgSimple(&bombadeetle->walls[1], OFFSETMAP_X + (x * TILESIZE) - 2,
                              OFFSETMAP_Y + ((y + 1) * TILESIZE) - 2);

            }
        }
    }

    for (int idx = 0; idx < BOMBADEETLE_COUNT; idx++)
    {
        switch (bombadeetle->bombadeetles[idx].direction)
        {
            case DIRECTION_E:
                drawWsgSimple(
                    &bombadeetle->bombadeetleSprites[bombadeetleBeetleFrames[bombadeetle->bombadeetles[idx].frame]],
                    OFFSETMAP_X + bombadeetle->bombadeetles[idx].locX,
                    OFFSETMAP_Y + bombadeetle->bombadeetles[idx].locY);
                // drawWsgSimple(&bombadeetle->bombadeetleSprites[bombadeetleBeetleFrames[bombadeetle->bombadeetles[idx].frame]],OFFSETMAP_X
                // + (bombadeetle->bombadeetles[idx].tileX * TILESIZE) + bombadeetle->bombadeetleMoveAmount, OFFSETMAP_Y
                // + (bombadeetle->bombadeetles[idx].tileY * TILESIZE));
                break;
            case DIRECTION_N:
                drawWsgSimple(
                    &bombadeetle->bombadeetleSprites[bombadeetleBeetleFrames[bombadeetle->bombadeetles[idx].frame] + 3],
                    OFFSETMAP_X + bombadeetle->bombadeetles[idx].locX,
                    OFFSETMAP_Y + bombadeetle->bombadeetles[idx].locY);
                break;
            case DIRECTION_S:
                drawWsgSimple(
                    &bombadeetle->bombadeetleSprites[bombadeetleBeetleFrames[bombadeetle->bombadeetles[idx].frame] + 6],
                    OFFSETMAP_X + bombadeetle->bombadeetles[idx].locX,
                    OFFSETMAP_Y + bombadeetle->bombadeetles[idx].locY);
                break;

            case DIRECTION_W:
                drawWsg(&bombadeetle->bombadeetleSprites[bombadeetleBeetleFrames[bombadeetle->bombadeetles[idx].frame]],
                        OFFSETMAP_X + bombadeetle->bombadeetles[idx].locX,
                        OFFSETMAP_Y + bombadeetle->bombadeetles[idx].locY, true, false, 0);
                break;

            case GOAL:
                break;

            default:
                break;
        }
    }


    for (int idx = 0; idx < SHLOOG_MAX_COUNT; idx++)
    {
        switch (bombadeetle->shloogs[idx].direction)
        {
            case DIRECTION_E:
                drawWsgSimple(&bombadeetle->shloogSprites[bombadeetleBeetleFrames[bombadeetle->shloogs[idx].frame]],
                              OFFSETMAP_X + bombadeetle->shloogs[idx].locX,
                              OFFSETMAP_Y + bombadeetle->shloogs[idx].locY);
                break;
            case DIRECTION_N:
                drawWsgSimple(&bombadeetle->shloogSprites[bombadeetleBeetleFrames[bombadeetle->shloogs[idx].frame] + 3],
                              OFFSETMAP_X + bombadeetle->shloogs[idx].locX,
                              OFFSETMAP_Y + bombadeetle->shloogs[idx].locY);
                break;
            case DIRECTION_S:
                drawWsgSimple(&bombadeetle->shloogSprites[bombadeetleBeetleFrames[bombadeetle->shloogs[idx].frame] + 6],
                              OFFSETMAP_X + bombadeetle->shloogs[idx].locX,
                              OFFSETMAP_Y + bombadeetle->shloogs[idx].locY);
                break;

            case DIRECTION_W:
                drawWsg(&bombadeetle->shloogSprites[bombadeetleBeetleFrames[bombadeetle->shloogs[idx].frame]],
                        OFFSETMAP_X + bombadeetle->shloogs[idx].locX, OFFSETMAP_Y + bombadeetle->shloogs[idx].locY,
                        true, false, 0);
                break;
            default:
                break;
        }
    }

    drawWsgSimple(&bombadeetle->tools, 2, 31);

    char buffer[32];
    if (bombadeetle->mapFile.right > 0)
    {
        sprintf(buffer, "%d", bombadeetle->mapFile.right);
        drawText(&bombadeetle->mainFont, COLOR_BOMBLUE, buffer, 16, 70);
    }

    if (bombadeetle->mapFile.left > 0)
    {
        sprintf(buffer, "%d", bombadeetle->mapFile.left);
        drawText(&bombadeetle->mainFont, COLOR_BOMBLUE, buffer, 16, 105);
    }

    if (bombadeetle->mapFile.down > 0)
    {
        sprintf(buffer, "%d", bombadeetle->mapFile.down);
        drawText(&bombadeetle->mainFont, COLOR_BOMBLUE, buffer, 16, 140);
    }

    if (bombadeetle->mapFile.up > 0)
    {
        sprintf(buffer, "%d", bombadeetle->mapFile.up);
        drawText(&bombadeetle->mainFont, COLOR_BOMBLUE, buffer, 16, 175);
    }

    drawWsgSimple(&bombadeetle->levelNameBackground, BG_LEVELNAME_X, BG_LEVELNAME_Y);

    sprintf(buffer, "%d %s", (bombadeetle->levelIndex + 1), bombadeetle->mapFile.name);
    drawText(&bombadeetle->mainFont, c225, buffer, BG_LEVELNAME_X + 10, BG_LEVELNAME_Y + 8);

    for (int i = 0; i < 4; i++)
    {
        if (bombadeetle->dontHaveArrowTimer[i] > 0)
        {
            drawWsgSimple(&bombadeetle->noMoreIcon, NOMORE_X_OFFSET, NOMORE_Y_OFFSET + (i * NOMORE_Y_SPACING));
        }
    }

    if (bombadeetle->state == STATE_PLACING)
    {
        if (bombadeetle->building)
        {
            drawWsgSimple(&bombadeetle->acursor[bombadeetleCursorFrames[bombadeetle->cursorFrame]],
                          OFFSETMAP_X + (bombadeetle->cursorX * TILESIZE) - 4,
                          OFFSETMAP_Y + (bombadeetle->cursorY * TILESIZE) - 4);
        }
        else
        {
            drawWsgSimple(&bombadeetle->cursor[bombadeetleCursorFrames[bombadeetle->cursorFrame]],
                          OFFSETMAP_X + (bombadeetle->cursorX * TILESIZE) - 2,
                          OFFSETMAP_Y + (bombadeetle->cursorY * TILESIZE) - 2);
        }
    }

    if (bombadeetle->state == STATE_COLLISION)
    {
        drawWsgSimple(&bombadeetle->collisionSprite, OFFSETMAP_X + bombadeetle->collisionX,
                      OFFSETMAP_Y + bombadeetle->collisionY);

        float successTime = 1 - ((float)bombadeetle->successTime / TIMING_SUCCESS);
        drawWsgSimple(&bombadeetle->unsuccessful, 33, 56 + (UNSUCCESS_TIME_OFFSET * successTime));
        drawShadowText(COLOR_TEXT, COLOR_SHADOW, "A - STAGE SELECT", 80, 115 + (UNSUCCESS_TIME_OFFSET * successTime));
        drawShadowText(COLOR_TEXT, COLOR_SHADOW, "B - EDIT", 105, 135 + (UNSUCCESS_TIME_OFFSET * successTime));
        drawShadowText(COLOR_TEXT, COLOR_SHADOW, "START - REPLAY", 85, 155 + (UNSUCCESS_TIME_OFFSET * successTime));
    }

    if (bombadeetle->state == STATE_WIN)
    {
        if (bombadeetle->successTime > TIMING_DELAY)
        {
            float successTime = 1 - ((float)(bombadeetle->successTime- TIMING_DELAY) / TIMING_SUCCESS);
            drawWsgSimple(&bombadeetle->popupBackground, SUCCESS_POPUP_X, SUCCESS_POPUP_Y + (SUCCESS_TIME_OFFSET * successTime));
            // drawText(&bombadeetle->mainFont, c223, "A - NEXT", 100, 115 + (SUCCESS_TIME_OFFSET * successTime));
            drawShadowText(COLOR_TEXT, COLOR_SHADOW, "A - NEXT", 100, 115 + (SUCCESS_TIME_OFFSET * successTime));
            
            if (bombadeetle->levelIndex < ARRAY_SIZE(bombadeetleLevels) - 1)
            {
                
                drawWsgSimple(&bombadeetle->successTitle, SUCCESS_POPUP_TITLE1_X, SUCCESS_POPUP_TITLE_Y + (SUCCESS_TIME_OFFSET * successTime));
                drawShadowText(COLOR_TEXT, COLOR_SHADOW, "B - STAGE SELECT", 70, 132 + (SUCCESS_TIME_OFFSET * successTime));

            }
            else
            {
                drawWsgSimple(&bombadeetle->completeTitle, SUCCESS_POPUP_TITLE2_X, SUCCESS_POPUP_TITLE_Y + (SUCCESS_TIME_OFFSET * successTime));                
            }
            
        }   
        else
        {
            
            for (int i = 0; i < 4; i++)
            {
                int letterTime = (50 + ((i + 1) * 100));
                if (bombadeetle->successTime > letterTime)
                {
                    float floatOffset = bombadeetle->successTime - letterTime < 250 ? (float)(bombadeetle->successTime - letterTime)/250 : 0;
                    drawWsgSimple(&bombadeetle->goalSmallText[i], bombadeetle->goalX + bombadeetleGoalTextOffset[i], bombadeetle->goalY + (sin((floatOffset * M_PIf)) * -(TILESIZE / 2)));
                }
            }
        }    
    }
}



static void bombadeetleSwadgeMenuUnload(void)
{    
    // Deinit menu
    deinitMenu(bombadeetle->menu);
    
    // Deinit renderer
    deinitMenuZorldoRenderer(bombadeetle->renderer);
    freeFont(&bombadeetle->menuFont);
}


static void bombadeetleExitMode()
{
    if (bombadeetle->gameStarted)
    {

        freeFont(&bombadeetle->mainFont);
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleShloogSprite); idx++)
        {
            freeWsg(&bombadeetle->shloogSprites[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleGoal); idx++)
        {
            freeWsg(&bombadeetle->goal[idx]);
        }

        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleGoalText); idx++)
        {
            freeWsg(&bombadeetle->goalSmallText[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleBombadeetleSprite); idx++)
        {
            freeWsg(&bombadeetle->bombadeetleSprites[idx]);
        }
        
        for (int idx = 0; idx < (BORDER_SIZE); idx++)
        {
            freeWsg(&bombadeetle->walls[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleActiveCursor); idx++)
        {
            freeWsg(&bombadeetle->acursor[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleCursor); idx++)
        {
            freeWsg(&bombadeetle->cursor[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleTeleporter); idx++)
        {
            freeWsg(&bombadeetle->teleporterSprites[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleArrows); idx++)
        {
            freeWsg(&bombadeetle->arrows[idx]);
        }
        
        for (int idx = 0; idx < ARRAY_SIZE(bombadeetleTiles); idx++)
        {
            freeWsg(&bombadeetle->background.tiles[idx]);
        }
        
        freeWsg(bombadeetle->shloogSprites);
        freeWsg(bombadeetle->goal);
        freeWsg(bombadeetle->bombadeetleSprites);
        freeWsg(bombadeetle->walls);
        freeWsg(bombadeetle->acursor);
        freeWsg(bombadeetle->cursor);
        freeWsg(bombadeetle->teleporterSprites);
        freeWsg(bombadeetle->arrows);
        freeWsg(bombadeetle->background.tiles);
        freeWsg(bombadeetle->goalSmallText);
        freeWsg(&bombadeetle->pausedBackground);
        
        freeWsg(&bombadeetle->noMoreIcon);
        
        freeWsg(&bombadeetle->mainSelect);
        freeWsg(&bombadeetle->backgroundTile);
        freeWsg(&bombadeetle->mainTitle);
        freeWsg(&bombadeetle->mainOptions);
        
        freeWsg(&bombadeetle->stageSelect);
        freeWsg(&bombadeetle->stageSelectButton);
        freeWsg(&bombadeetle->stageActiveSelectButton);
        freeWsg(&bombadeetle->genericBackground);
        freeWsg(&bombadeetle->unsuccessful);
        freeWsg(&bombadeetle->successTitle);
        freeWsg(&bombadeetle->finalTitle);
        freeWsg(&bombadeetle->completeTitle);
        freeWsg(&bombadeetle->popupBackground);
        freeWsg(&bombadeetle->levelNameBackground);
        freeWsg(&bombadeetle->tools);
        freeWsg(&bombadeetle->collisionSprite);
        freeWsg(&bombadeetle->holeSprite);
        
        heap_caps_free(bombadeetle->bombadeetles);
        heap_caps_free(bombadeetle->shloogs);
    }
    else {
        bombadeetleSwadgeMenuUnload();    
    }
        heap_caps_free(bombadeetle);
}
    