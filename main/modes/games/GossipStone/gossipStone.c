//==============================================================================
// Includes
//==============================================================================

#include "gossipStone.h"
#include "mainMenu.h"
#include "gs_entity.h"
#include "gs_entityManager.h"
#include "hdw-ch32v003.h"
#include "gs_gossip.h"
#include "gs_utility.h"
#include "hdw-tft.h"
#include "settingsManager.h"
#include "nameList.h"
#include "hdw-nvs.h"
#include "hdw-esp-now.h"
#include "imu_utils.h"
#include <esp_log.h>

//==============================================================================
// Defines
//==============================================================================

#define GS_ATTENDEE_MISERY_HS_NAMESPACE "TalkyRockyHS"
#define GS_ATTENDEE_MISERY_HS_KEY       "misery"
#define GS_ENLIGHTENED_ATTENDEES_HS_KEY "enlightened"
#define FRAMERATE_GS                    60
#define FRAMERATE_MOON                  60

const char gs_key_attendeesMisery[] = "attendeesMisery";
const char gs_key_gossipProgress[]  = "gossipProgress";
const char gs_key_AMA_timeStamp[]   = "AMATimeStamp";
const char gs_key_buff_timeStamp[]  = "buffTimeStamp";
//==============================================================================
// Consts
//==============================================================================

// It's good practice to declare immutable strings as const so they get placed in ROM, not RAM
const char gs_ModeName[]                       = "Talky Rocky";
const char gs_trophyNVS[]                      = "OreatorTroph";
static const char gs_GossipStr[]               = "Gossip";
static const char gs_AttendeeMiseryStr[]       = "Attendees' Misery";
static const char gs_EnlightenedAttendeesStr[] = "Enlightened Attendees";
static const char gs_AskMeAnythingStr[]        = "Fortune";
static const char gs_tipsStr[]                 = "You've met with a terrible fate, haven't you?";
static const char gs_dlcStr[]                  = "DLC";
static const char gs_CrystalBallStr[]          = "Crystal Ball";
static const char gs_ProphecyStr[]             = "The Prophecy";
static const char gs_MoonStr[]                 = "The Moon";
static const char gs_RunestonesStr[]           = "Runestones";
static const char gs_ExitStr[]                 = "Exit";

//==============================================================================
// Function Prototypes
//==============================================================================

static void gs_enterMode(void);
static void gs_exitMode(void);
static void gs_mainLoop(int64_t elapsedUs);
static void gs_loadAssets(void);
static void gs_initializeGame(void);
static void gs_freeAssets(void);
static void gs_BackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void gs_updateLEDs(void);
bool gs_menuCb(const char* label, bool selected, uint32_t value, menu_t* menu);
void gs_switchState(gs_submode_t submode);
void gs_submodeStateExit(void);
void gs_submodeStateEnter(gs_submode_t submode);
void gs_initAttendeeMiseryHighScores(const swadgeMode_t* mode);
void gs_enterAttendeeMiserySubmode(void);
static void gs_addAttendeeMiseryToSwadgePass(swadgePassPacket_t* packet);
static bool gs_updatePositiveAttendeeScore(int32_t score, int32_t packedName, const fairy_t* fairy);
static bool gs_updateNegativeAttendeeScore(int32_t score, int32_t packedName, const fairy_t* fairy);
static bool gs_removeAttendeeScore(gs_attendeeMiseryScore_t scores[], int32_t packedName);
static bool gs_hasEnlightenedAttendeeName(int32_t packedName);
static void gs_rememberEnlightenedAttendeeName(int32_t packedName);

static void gs_saveAttendeeMiseryHighScores(bool savePositive, bool saveNegative);
static void gs_loadAttendeeMiseryScores(const char* key, gs_attendeeMiseryScore_t scores[], uint8_t count);
static fairy_t gs_getLocalFairy(void);
static void gs_freeScoreImages(void);

typedef struct
{
    int32_t score;
    int32_t packedName;
} gs_legacyAttendeeMiseryScore_t;

//==============================================================================
// Variables
//==============================================================================

const trophyData_t gs_trophies[] = {
    {
        .title       = "The Prophecy",
        .description = "listen to all the gossip",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = GOSSIP_COUNT - 1, // Because the first message is tutorial text.
    },
    {
        .title       = "The Moon",
        .description = "been there",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "Secret Cold Temperature",
        .description = "Talky got below 66.2 degrees",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "Secret Song",
        .description = "Found the Turkey in the Straw",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "Secret DLC",
        .description = "You can't lecture me.",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "Secret Runestones",
        .description = "Found a prophetic message unique to you.",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "Rub the Crystal Ball",
        .description = "Found a prophetic message unique to you.",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = true,
    },
    {
        .title       = "It's kind of a surprise!",
        .description = "Set the Sun free.",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 1,
        .hidden      = true,
    },
};

// Individual mode settings
trophySettings_t gs_trophySettings = {
    .drawFromBottom   = false,
    .staticDurationUs = DRAW_STATIC_US * 5,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = gs_trophyNVS,
};

// This is passed to the swadgeMode_t
trophyDataList_t trophyData = {.settings = &gs_trophySettings, .list = gs_trophies, .length = ARRAY_SIZE(gs_trophies)};

swadgeMode_t gossipStoneMode = {.modeName = gs_ModeName, // Assign the name we created here
                                .wifiMode = NO_WIFI, // If we want WiFi. WiFi is expensive computationally/battery-wise,
                                                     // so disable it if you're not going to use it.
                                .overrideUsb = false, // Overrides the default USB behavior. This is helpful for the
                                                      // game controller mode but unlikely to be useful for your game.
                                .usesAccelerometer = true,  // If we're using motion controls
                                .usesThermometer   = true,  // Snow records readings from the internal thermometer
                                .overrideSelectBtn = false, // The select/Menu button has a default behavior. If you
                                                            // want to override it, you can set this to true but you'll
                                                            // need to re-implement the 'return to main menu' behavior.
                                .fnEnterMode              = gs_enterMode, // The enter mode function
                                .fnExitMode               = gs_exitMode,  // The exit mode function
                                .fnMainLoop               = gs_mainLoop,  // The loop function
                                .fnAudioCallback          = NULL,         // If the mode uses the microphone
                                .fnBackgroundDrawCallback = gs_BackgroundDrawCallback, // Draws a section of the display
                                .fnEspNowRecvCb           = NULL, // If using Wifi, add the receive function here
                                .fnEspNowSendCb           = NULL, // If using Wifi, add the send function here
                                .fnAddToSwadgePassPacket  = gs_addAttendeeMiseryToSwadgePass,
                                .fnAdvancedUSB            = NULL, // If using advanced USB things_.
                                .trophyData               = &trophyData};

/// @brief A heatshrink decoder to use for all WSG loads rather than allocate a new one for each WSG
/// This helps to prevent memory fragmentation in SPIRAM.
/// Note, this is outside the dn_t struct for easy access to loading fuctions without dn_t references
heatshrink_decoder* gs_hsd;
/// @brief A temporary decode space to use for all WSG loads
uint8_t* gs_decodeSpace;

gs_gameData_t* gameData;

static void gs_enterMode(void)
{
    setFrameRateUs(1000000 / FRAMERATE_GS); // 60fps 16666 30fps 3333 24 fps 41666

    gameData = (gs_gameData_t*)heap_caps_calloc(1, sizeof(gs_gameData_t), MALLOC_CAP_8BIT);

    gs_initAttendeeMiseryHighScores(&gossipStoneMode);

    loadMidiFile(TR_MYSTICAL_GOSSIP_MID, &gameData->midis[0], true);
    loadMidiFile(TR_ROCK_TALK_MID, &gameData->midis[1], true);
    loadMidiFile(TR_OVERTURE_OBSIDIAN_MID, &gameData->midis[2], true);
    loadMidiFile(TR_TURKEY_MID, &gameData->midis[3], true);
    loadMidiFile(TR_ROMANCE_OF_MINE_MID, &gameData->midis[4], true);
    loadMidiFile(TR_MOON_BOUNCE_MID, &gameData->midis[5], true);
    loadMidiFile(TR_MOON_ROCK_MID, &gameData->midis[6], true);

    gameData->curTrack = gs_randomInt(0, 2);
    globalMidiPlayerPlaySongCb(&gameData->midis[gameData->curTrack], MIDI_BGM, midiDoneCb);

    wsgPaletteReset(&gameData->snowPal);
    wsgPaletteSet(&gameData->snowPal, c231, c555);
    wsgPaletteSet(&gameData->snowPal, c010, c345);
    wsgPaletteSet(&gameData->snowPal, c351, c321);
    gameData->trophyData = &gs_trophies;
#if !defined(__XTENSA__) // because you would need to shake to get this trophy.
    trophyUpdate(&(*gameData->trophyData)[THE_RUNESTONES_TROPH], 1, true);
#endif

    gs_initializeEntityManager(&gameData->entityManager, gameData);
    gs_setAssetMetaData();

    // Allocate WSG loading helpers
    gs_hsd = heatshrink_decoder_alloc(256, 8, 4);
    // The largest image is bb_menu2.png, decodes to 99124 bytes
    // 99328 is 1024 * 97
    gs_decodeSpace
        = heap_caps_malloc_tag(99328, MALLOC_CAP_SPIRAM, "decodeSpace"); // TODO change the size to the largest sprite
    loadFont(MINISHCAP_FONT, &gameData->font_gossip, true);
    loadFont(OXANIUM_FONT, &gameData->font_big, true);
    makeOutlineFont(&gameData->font_big, &gameData->font_big_outline, true);

    // read NVS
    gameData->gossipProgress = heap_caps_calloc((GOSSIP_COUNT / 32) + 1, sizeof(int32_t), MALLOC_CAP_SPIRAM);
    for (int i = 0; i < (GOSSIP_COUNT / 32) + 1; i++)
    {
        char nvsKey[20];
        sprintf(nvsKey, "%s%d", gs_key_gossipProgress, i);
        readNvs32(nvsKey, &gameData->gossipProgress[i]);
    }
    size_t amaTimeStampSize = sizeof(gameData->amaTimeStamp);
    readNvsBlob(gs_key_AMA_timeStamp, &gameData->amaTimeStamp, &amaTimeStampSize);
    size_t buffTimeStampSize = sizeof(gameData->buffTimeStamp);
    readNvsBlob(gs_key_buff_timeStamp, &gameData->buffTimeStamp, &buffTimeStampSize);

    // Initialize a menu renderer
    gameData->menuRenderer = initMenuZorldoRenderer(NULL, NULL);

    // Initialize the main menu
    gameData->submode    = GS_MENU_SUBMODE;
    gameData->newSubmode = GS_MENU_SUBMODE;
    gameData->menu       = initMenu(gs_ModeName, gs_menuCb);

    gameData->ledValue = -130;

    gs_populateMenu();

    gs_loadAssets();

    gs_initializeGame();
}

void midiDoneCb(void)
{
    if (gameData->curTrack < 3)
    {
        gameData->curTrack++;
        if (gameData->curTrack == 3)
        {
            gameData->curTrack = 0;
        }
    }
    // Set rain on or off.
    node_t* cur = gameData->entityManager.entities->first;
    while (cur)
    {
        if (((gs_entity_t*)cur->val)->assetIndex == GS_RAIN_ASSET)
        {
            ((gs_entity_t*)cur->val)->drawFunction
                = (gameData->curTrack == 2 && !gameData->snowing) ? gs_drawRain : NULL;
            break;
        }
        cur = cur->next;
    }
    globalMidiPlayerPlaySongCb(&gameData->midis[gameData->curTrack], MIDI_BGM, midiDoneCb);
}

void gs_populateMenu(void)
{
    removeAllItemsFromMenu(gameData->menu);
    // The Moon
    if (trophyGetSavedValue(&gs_trophies[THE_MOON_TROPH]) == 1)
    {
        addSingleItemToMenu(gameData->menu, gs_MoonStr);
    }
    // The Prophecy
    if (gameData->attendeesMisery < 0)
    {
        addSingleItemToMenu(gameData->menu, gs_ProphecyStr);
    }
    // Gossip
    addSingleItemToMenu(gameData->menu, gs_GossipStr);
    // Fortune
    addSingleItemToMenu(gameData->menu, gs_AskMeAnythingStr);
    // Crystal Ball
    addSingleItemToMenu(gameData->menu, gs_CrystalBallStr);
    // Tips
    int denominator = GOSSIP_COUNT - 1;
    float numerator = (float)(denominator - trophyGetSavedValue(&(*gameData->trophyData)[THE_PROPHECY_TROPH]));
    int chance      = (int)(100 * numerator / denominator);
    if (chance < 33)
    {
        addSingleItemToMenu(gameData->menu, gs_tipsStr);
    }
    // DLC
    if (getTalkyDlcSetting())
    {
        addSingleItemToMenu(gameData->menu, gs_dlcStr);
    }
    addSingleItemToMenu(gameData->menu, gs_AttendeeMiseryStr);
    addSingleItemToMenu(gameData->menu, gs_EnlightenedAttendeesStr);
    // Runestones
    if (gameData->runestoneMenuShakeCount >= 4 || trophyGetSavedValue(&gs_trophies[THE_RUNESTONES_TROPH]) == 1)
    {
        addSingleItemToMenu(gameData->menu, gs_RunestonesStr);
    }
    // Exit
    addSingleItemToMenu(gameData->menu, gs_ExitStr);
}

void gs_setAssetMetaData(void)
{
}

static void gs_exitMode(void)
{
    gs_freeScoreImages();
    heap_caps_free(gameData->gossipProgress);
    gs_freeAssets();
    for (int i = 0; i < sizeof(gameData->midis) / sizeof(gameData->midis[0]); i++)
    {
        unloadMidiFile(&gameData->midis[i]);
    }
    gs_freeEntityManager(&gameData->entityManager);
    // Free the fonts
    freeFont(&gameData->font_gossip);
    freeFont(&gameData->font_big_outline);
    freeFont(&gameData->font_big);
    // unloadMidiFile(&gameData->songMidi);
    heap_caps_free(gs_decodeSpace);
    if (gs_hsd != NULL)
    {
        heatshrink_decoder_free(gs_hsd);
        gs_hsd = NULL;
    }
    heap_caps_free(gameData);
}

static void gs_mainLoop(int64_t elapsedUs)
{
    gameData->elapsedUs = elapsedUs;
    // Handle inputs
    gameData->btnDownState = 0;
    buttonEvt_t evt        = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        gameData->btnState = evt.state;
        gameData->btnDownState |= evt.down * evt.button;
        if (gameData->submode == GS_MENU_SUBMODE)
        {
            gameData->menu = menuButton(gameData->menu, evt);
        }
    }

    gameData->previousTouchState[0] = gameData->touchState[0];
    gameData->previousTouchState[1] = gameData->touchState[1];
    getTouchLinear(gameData->touchState, sizeof(gameData->touchState) / sizeof(gameData->touchState[0]));
    if (gameData->submode == GS_MOON_SUBMODE)
    {
        if ((gameData->btnDownState & PB_UP) && gameData->entityManager.zoom < 1)
        {
            gameData->entityManager.zoom++;
        }
        if ((gameData->btnDownState & PB_DOWN) && gameData->entityManager.zoom > -5)
        {
            gameData->entityManager.zoom--;
        }
    }
#if defined(__XTENSA__)
    if (gameData->submode == GS_MENU_SUBMODE
        && checkForShake(&gameData->lastOrientation, &gameData->shakeHistory, &gameData->isShook) && !gameData->isShook
        && gameData->runestoneMenuShakeCount < 4)
    {
        gameData->runestoneMenuShakeCount++;
        if (gameData->runestoneMenuShakeCount == 4)
        {
            gs_populateMenu();
        }
    }
#endif

    // Update depending on the submode
    switch (gameData->submode)
    {
        case GS_GOSSIP_SUBMODE:
        case GS_AMA_SUBMODE:
        case GS_TIPS_SUBMODE:
        case GS_DLC_SUBMODE:
        case GS_PROPHECY_SUBMODE:
        case GS_MOON_SUBMODE:
        case GS_CRYSTAL_SUBMODE:
        case GS_ATTENDEE_MISERY_SUBMODE:
        case GS_ENLIGHTENED_ATTENDEES_SUBMODE:
        case GS_RUNESTONES_SUBMODE:
        {
            gameData->clock += elapsedUs >> 14;
            if (gameData->btnDownState & PB_B)
            {
                gameData->newSubmode = GS_MENU_SUBMODE;
            }
            // update the whole engine via entity management
            gs_updateEntities(&gameData->entityManager);
            break;
        }
        default:
        {
            break;
        }
    }

    // draw depending on the submode
    switch (gameData->submode)
    {
        case GS_MENU_SUBMODE:
        {
            drawMenuZorldo(gameData->menu, gameData->menuRenderer, elapsedUs);
            break;
        }
        case GS_GOSSIP_SUBMODE:
        case GS_AMA_SUBMODE:
        case GS_TIPS_SUBMODE:
        case GS_DLC_SUBMODE:
        case GS_PROPHECY_SUBMODE:
        case GS_MOON_SUBMODE:
        case GS_CRYSTAL_SUBMODE:
        case GS_ATTENDEE_MISERY_SUBMODE:
        case GS_ENLIGHTENED_ATTENDEES_SUBMODE:
        case GS_RUNESTONES_SUBMODE:
        {
            gs_drawEntities(&gameData->entityManager);
            gs_updateLEDs();
            if (gameData->submode != gameData->newSubmode)
            {
                gs_submodeStateExit();
                gs_submodeStateEnter(gameData->newSubmode);
            }
            break;
        }
        default:
        {
            break;
        }
    }
    // DRAW_FPS_COUNTER(gameData->font_gossip);
}

static void gs_loadAssets(void)
{
    gs_loadAsset(GOSSIP_STONE_TINY_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_TINY_ASSET]);
    gs_loadAsset(GOSSIP_STONE_SIXTEENTH_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_SIXTEENTH_ASSET]);
    gs_loadAsset(GOSSIP_STONE_EIGHTH_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_EIGHTH_ASSET]);
    gs_loadAsset(GOSSIP_STONE_QUARTER_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_QUARTER_ASSET]);
    gs_loadAsset(GOSSIP_STONE_HALF_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_HALF_ASSET]);
    gs_loadAsset(GOSSIP_STONE_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_ASSET]);
    gs_loadAsset(SHIELD_0_WSG, 9, &gameData->assets[GS_SHIELD_ASSET]);
    gs_loadAsset(CRUMBLE_0_WSG, 20, &gameData->assets[GS_CRUMBLE_ASSET]);
    gs_loadAsset(GOSSIP_STONE_DOUBLE_0_WSG, 3, &gameData->assets[GS_GOSSIP_STONE_DOUBLE_ASSET]);
    gs_loadAsset(FLAME_TINY_0_WSG, 6, &gameData->assets[GS_FLAME_TINY_ASSET]);
    gs_loadAsset(FLAME_EIGHTH_0_WSG, 6, &gameData->assets[GS_FLAME_EIGHTH_ASSET]);
    gs_loadAsset(FLAME_QUARTER_0_WSG, 6, &gameData->assets[GS_FLAME_QUARTER_ASSET]);
    gs_loadAsset(FLAME_HALF_0_WSG, 6, &gameData->assets[GS_FLAME_HALF_ASSET]);
    gs_loadAsset(FLAME_0_WSG, 6, &gameData->assets[GS_FLAME_ASSET]);
    gs_loadAsset(FLAME_DOUBLE_0_WSG, 6, &gameData->assets[GS_FLAME_DOUBLE_ASSET]);
    gs_loadAsset(MOON_TILE_0_WSG, 15, &gameData->assets[GS_MOON_TILE_ASSET]);
    gs_loadAsset(STAR_0_WSG, 14, &gameData->assets[GS_STAR_ASSET]); // anim sequences 0-5, 6, 7-12, 13, 10
    gs_loadAsset(SNOW_0_WSG, 10, &gameData->assets[GS_SNOW_ASSET]);
    gs_loadAsset(RAIN_0_WSG, 10, &gameData->assets[GS_RAIN_ASSET]);
}

static void gs_initializeGame(void)
{
    // stars
    for (int i = 0; i < 20; i++)
    {
        gs_entity_t* star = gs_createEntity(&gameData->entityManager, 0, GS_NO_ANIMATION, false, GS_STAR_ASSET, 0,
                                            addVec2d(gameData->entityManager.camera.pos, (vec_t){0, 0}), gameData);
        star->data        = heap_caps_calloc(1, sizeof(gs_star_t), MALLOC_CAP_SPIRAM);
        gs_randomizeStarData(star);
        star->updateFunction    = gs_updateStar;
        star->updateFarFunction = gs_updateFarStar;
        star->drawFunction      = gs_drawStar;
    }

    // tilemap
    gameData->entityManager.tilemap               = gs_createEntity(&gameData->entityManager, 15, GS_NO_ANIMATION, true,
                                                                    GS_MOON_TILE_ASSET, 0, (vec_t){0, 0}, gameData);
    gameData->entityManager.tilemap->data         = heap_caps_calloc(1, sizeof(gs_tilemap_t), MALLOC_CAP_SPIRAM);
    gameData->entityManager.tilemap->dataType     = GS_TILEMAP_DATA;
    gameData->entityManager.tilemap->drawFunction = gs_drawTileMap;
    // calloc the columns in layers separately to avoid a big alloc
    for (int32_t w = 0; w < TILE_FIELD_WIDTH; w++)
    {
        ((gs_tilemap_t*)gameData->entityManager.tilemap->data)->tiles[w]
            = heap_caps_calloc_tag(TILE_FIELD_HEIGHT, sizeof(gs_tileInfo_t), MALLOC_CAP_SPIRAM, "Tile");
    }

    // Position is in 2 places. :(
    gs_entity_t* gossipStone
        = gs_createEntity(&gameData->entityManager, 3, GS_LOOPING_ANIMATION, false, GS_GOSSIP_STONE_ASSET, 5,
                          (vec_t){0xFFFF, 0xFFFF + (90 << DECIMAL_BITS)}, gameData);
    gs_entity_t* shield  = gs_createEntity(&gameData->entityManager, 9, GS_LOOPING_ANIMATION, false, GS_SHIELD_ASSET, 5,
                                           (vec_t){0xFFFF, 0xFFFF + (90 << DECIMAL_BITS)}, gameData);
    shield->drawFunction = gs_drawShield;
    gameData->entityManager.gossipStone = gossipStone;
    gossipStone->data                   = heap_caps_calloc(1, sizeof(gs_gossipStone_t), MALLOC_CAP_SPIRAM);
    gossipStone->dataType               = GS_GOSSIP_STONE_DATA;
    gs_gossipStone_t* gsData            = (gs_gossipStone_t*)gossipStone->data;
    gsData->grounded                    = true;
    gsData->gravity                     = 100;
    gsData->bounceNumerator             = 2;
    gsData->bounceDenominator           = 4;
    gsData->fuel                        = 30000;
    gsData->shield                      = shield;
    gossipStone->colliderType           = GS_CIRCLE;
    gossipStone->collider.circle.radius = 20 << DECIMAL_BITS;

    gs_entity_t* flame = gs_createEntity(&gameData->entityManager, 6, GS_NO_ANIMATION, false, GS_FLAME_ASSET, 0,
                                         (vec_t){0xffff, 0xffff}, gameData);
    flame->data        = heap_caps_calloc(1, sizeof(gs_flame_t), MALLOC_CAP_SPIRAM);
    gossipStone->updateFunction = gs_updateGossipStone;
    gossipStone->drawFunction   = gs_drawGossipStone;
    gsData->flame               = flame;
    gsData->rotateDeg           = (360 - 45) << DECIMAL_BITS;
    flame->dataType             = GS_FLAME_DATA;
    flame->drawFunction         = gs_drawFlame;

    gs_entity_t* gossip = gs_createEntity(&gameData->entityManager, 0, GS_NO_ANIMATION, false, GS_NO_ASSET, 0,
                                          (vec_t){0xffff, 0xffff}, gameData);
    gameData->entityManager.gossip            = gossip;
    gossip->data                              = heap_caps_calloc(1, sizeof(gs_gossip_t), MALLOC_CAP_SPIRAM);
    gossip->dataType                          = GS_GOSSIP_DATA;
    gossip->updateFunction                    = gs_updateGossip;
    gossip->drawFunction                      = gs_drawGossip;
    ((gs_gossip_t*)gossip->data)->gossipStone = gossipStone;
    gameData->entityManager.gossipStone       = gossipStone;
    node_t* curNode                           = gameData->entityManager.entities->first;
    while (curNode != NULL)
    {
        if (((gs_entity_t*)curNode->val)->dataType == GS_GOSSIP_STONE_DATA)
        {
            gameData->entityManager.gossipStoneNode = curNode;
            break;
        }
        curNode = curNode->next;
    }
}

static void gs_freeAssets(void)
{
    for (int i = 0; i < NUM_ASSETS; i++)
    {
        if (gameData->assets[i].allocated)
        {
            for (int frameIdx = 0; frameIdx < gameData->assets[i].numFrames; frameIdx++)
            {
                freeWsg(&gameData->assets[i].frames[frameIdx]);
            }
            heap_caps_free(gameData->assets[i].frames);
            gameData->assets[i].allocated = false;
        }
    }
}

static void gs_BackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    // Fill the flat background color
    paletteColor_t* frameBuf = getPxTftFramebuffer();
    paletteColor_t col       = c011;
    if (gameData->submode == GS_MOON_SUBMODE || gameData->entityManager.camera.pos.y < 0xFFFF - (490 << DECIMAL_BITS))
    {
        col = c000;
    }
    memset(&frameBuf[(y * TFT_WIDTH) + x], col, sizeof(paletteColor_t) * w * h);
}

static void gs_updateLEDs(void)
{
    if (gameData->ledValue > -130)
    {
        gameData->ledValue -= 3;
        for (uint8_t i = 0; i < CONFIG_NUM_LEDS; i++)
        {
            uint32_t rgb        = paletteToRGB((paletteColor_t)CLAMP((gameData->ledValue / 10) + i, 0, 216));
            gameData->leds[i].r = rgb & 0xFF;
            gameData->leds[i].g = (rgb >> 8) & 0xFF;
            gameData->leds[i].b = (rgb >> 16) & 0xFF;
        }
        // Set the LED output
        setLeds(gameData->leds, CONFIG_NUM_LEDS);
    }
}

/**
 * @brief Callback for when a Gossip Stone menu item is selected
 *
 * @param label The string label of the menu item selected
 * @param selected true if this was selected, false if it was moved to
 * @param value The value for settings, unused.
 */
bool gs_menuCb(const char* label, bool selected, uint32_t value, menu_t* menu)
{
    if (selected)
    {
        if (label == gs_GossipStr)
        {
            gs_submodeStateEnter(GS_GOSSIP_SUBMODE);
        }
        else if (label == gs_AskMeAnythingStr)
        {
            gs_submodeStateEnter(GS_AMA_SUBMODE);
        }
        else if (label == gs_tipsStr)
        {
            gs_submodeStateEnter(GS_TIPS_SUBMODE);
        }
        else if (label == gs_dlcStr)
        {
            gs_submodeStateEnter(GS_DLC_SUBMODE);
        }
        else if (label == gs_CrystalBallStr)
        {
            gs_submodeStateEnter(GS_CRYSTAL_SUBMODE);
        }
        else if (label == gs_ProphecyStr)
        {
            gs_submodeStateEnter(GS_PROPHECY_SUBMODE);
        }
        else if (label == gs_MoonStr)
        {
            gs_submodeStateEnter(GS_MOON_SUBMODE);
        }
        else if (label == gs_AttendeeMiseryStr)
        {
            gs_submodeStateEnter(GS_ATTENDEE_MISERY_SUBMODE);
        }
        else if (label == gs_EnlightenedAttendeesStr)
        {
            gs_submodeStateEnter(GS_ENLIGHTENED_ATTENDEES_SUBMODE);
        }
        else if (label == gs_RunestonesStr)
        {
            gs_submodeStateEnter(GS_RUNESTONES_SUBMODE);
        }
        else if (label == gs_ExitStr)
        {
            switchToSwadgeMode(&mainMenuMode);
        }
    }
    return false;
}

void gs_switchState(gs_submode_t submode)
{
    gs_submodeStateExit();
    gs_submodeStateEnter(submode);
}

// Frees up any entities that are specific to the current submode
void gs_submodeStateExit(void)
{
    setFrameRateUs(1000000 / FRAMERATE_GS); // 60fps 16666 30fps 3333 24 fps 41666
    gs_populateMenu();
    gs_freeScoreImages();
    // the default scene state INCLUDES stars, gossip, gossip stone, flame, tilemap
    node_t* curNode = (node_t*)gameData->entityManager.entities->last;
    while (curNode)
    {
        node_t* prev           = curNode->prev;
        bool remove            = false;
        gs_entity_t* curEntity = ((gs_entity_t*)curNode->val);
        switch (curEntity->assetIndex)
        {
            case GS_SKY_GRADIENT_ASSET:
            case GS_SPACE_GRADIENT_ASSET:
            case GS_HILL_ASSET:
            case GS_MOON_ASSET:
            case GS_HI_RES_MOON_ASSET:
            case GS_BLUE_MOON_ASSET:
            case GS_LANDING_ASSET:
            case GS_CRYSTAL_ASSET:
            case GS_WAVE_ASSET:
            case GS_GRASS_A_ASSET:
            case GS_GRASS_B_ASSET:
            case GS_GRASS_C_ASSET:
            case GS_SNOW_ASSET:
            case GS_RAIN_ASSET:
            case GS_SUN_ASSET:
            case GS_PULPIT_ASSET:
            case GS_BEAN_ASSET:
            case GS_RUNES_ASSET:
            {
                gs_freeAsset(&gameData->assets[curEntity->assetIndex]);
                remove = true;
                break;
            }
            default:
            {
                switch (curEntity->dataType)
                {
                    case GS_OCEAN_DATA:
                    case GS_PARTICLE_DATA:
                    {
                        remove = true;
                        break;
                    }
                    default:
                        break;
                }

                if (!remove && curEntity->drawFunction == gs_drawScorePage)
                {
                    remove = true;
                }
                break;
            }
        }
        if (remove)
        {
            gs_freeData(curNode->val);
            removeEntry(gameData->entityManager.entities, curNode);
        }
        curNode = prev;
    }

    // reset some variables to defaults
    gs_clearMoonTilemap(gameData->entityManager.tilemap);
    gs_gossip_t* gData = (gs_gossip_t*)gameData->entityManager.gossip->data;
    gData->messageList = moonList;
    gData->arr_size    = MOON_COUNT;
    // reset a few things because the player may have exited and entered.
    gData->index                                        = 0;
    gData->progress                                     = 0;
    gData->onDialogueFinished                           = NULL;
    gData->advanceScene                                 = false;
    gameData->entityManager.gossipStone->updateFunction = gs_updateGossipStone;
    gameData->entityManager.gossipStone->drawFunction   = gs_drawGossipStone;
    gs_gossipStone_t* gsData                            = (gs_gossipStone_t*)gameData->entityManager.gossipStone->data;
    gsData->rcsEnabled                                  = false;
    gsData->throttleEnabled                             = false;
    gsData->gravity                                     = 100;
    gsData->fuel                                        = 30000;
    gsData->fuelUseRemainder                            = 0;
    gsData->shieldHealth                                = 0;
    // Position is in 3 places. :(
    gameData->entityManager.gossipStone->pos = (vec_t){0xFFFF, 0xFFFF + (90 << DECIMAL_BITS)};
    gameData->entityManager.camera.pos       = (vec_t){0xFFFF, 0xFFFF};
    gameData->entityManager.zoom             = 0;

    gameData->submode = GS_MENU_SUBMODE;
}

// Sets up entities for a new submode
void gs_submodeStateEnter(gs_submode_t submode)
{
    gameData->snowing    = false;
    gameData->submode    = submode;
    gameData->newSubmode = submode;
    gs_gossip_t* gData   = (gs_gossip_t*)gameData->entityManager.gossip->data;
    // reset a few things because the player may have exited and entered.
    gData->index            = 0;
    gData->progress         = 0;
    gData->dialogueFinished = false;
    if (submode == GS_AMA_SUBMODE)
    {
        time_t now     = time(NULL);
        gData->amaDiff = (int)difftime(now, gameData->amaTimeStamp);
        if (gData->amaDiff < 1800)
        {
            gData->talkySnooze = true;
        }
    }

    gameData->entityManager.camera.pos = (vec_t){0xFFFF, 0xFFFF};
    node_t* curNode                    = gameData->entityManager.entities->first;
    while (curNode != NULL)
    {
        gs_entity_t* curEntity = (gs_entity_t*)curNode->val;
        if (curEntity->assetIndex == GS_STAR_ASSET)
        {
            curEntity->pos = addVec2d(
                gameData->entityManager.camera.pos,
                (vec_t){(gs_randomInt(-(TFT_WIDTH >> 1), TFT_WIDTH >> 1) * 16), (gs_randomInt(0, 85) << DECIMAL_BITS)});
        }
        curNode = curNode->next;
    }

    for (uint8_t i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        gameData->leds[i].r = 0;
        gameData->leds[i].g = 0;
        gameData->leds[i].b = 0;
    }
    setLeds(gameData->leds, CONFIG_NUM_LEDS);

    // shared steps
    switch (submode)
    {
        case GS_GOSSIP_SUBMODE:
        case GS_AMA_SUBMODE:
        case GS_PROPHECY_SUBMODE:
        case GS_TIPS_SUBMODE:
        case GS_DLC_SUBMODE:
        case GS_CRYSTAL_SUBMODE:
        case GS_RUNESTONES_SUBMODE:
        {
            gs_loadAsset(SKY_GRADIENT_WSG, 1, &gameData->assets[GS_SKY_GRADIENT_ASSET]);
            gs_loadAsset(SPACE_GRADIENT_WSG, 1, &gameData->assets[GS_SPACE_GRADIENT_ASSET]);
            gs_loadAsset(HILL_WSG, 1, &gameData->assets[GS_HILL_ASSET]);
            gs_loadAsset(MOON_WSG, 1, &gameData->assets[GS_MOON_ASSET]);
            gs_loadAsset(WAVE_0_WSG, 5, &gameData->assets[GS_WAVE_ASSET]);
            gs_loadAsset(GRASS_A0_WSG, 4, &gameData->assets[GS_GRASS_A_ASSET]);
            gs_loadAsset(GRASS_B0_WSG, 4, &gameData->assets[GS_GRASS_B_ASSET]);
            gs_loadAsset(GRASS_C0_WSG, 4, &gameData->assets[GS_GRASS_C_ASSET]);
            gs_loadAsset(SNOW_0_WSG, 10, &gameData->assets[GS_SNOW_ASSET]);
            gs_loadAsset(RAIN_0_WSG, 10, &gameData->assets[GS_RAIN_ASSET]);

            node_t* gossipStoneNode = gs_findLastNodeOfType(gameData->entityManager.gossipStone, GS_GOSSIP_STONE_DATA);
            gs_entity_t* skyGradient
                = gs_createEntityFirst(&gameData->entityManager, 1, GS_NO_ANIMATION, false, GS_SKY_GRADIENT_ASSET, 1,
                                       (vec_t){0xFFFF, 0xFFFF + (32 << DECIMAL_BITS)}, gameData);
            skyGradient->drawFunction = gs_drawSkyGradient;

            gs_entity_t* spaceGradient
                = gs_createEntityFirst(&gameData->entityManager, 1, GS_NO_ANIMATION, false, GS_SPACE_GRADIENT_ASSET, 1,
                                       (vec_t){0xFFFF, 0xFFFF - (490 << DECIMAL_BITS)}, gameData);
            spaceGradient->drawFunction = gs_drawSkyGradient;
            gs_entity_t* moon           = gs_createEntityBefore(
                gossipStoneNode, &gameData->entityManager, 1, GS_NO_ANIMATION, false, GS_MOON_ASSET, 1,
                (vec_t){0xFFFF - (87 << DECIMAL_BITS), 0xFFFF + (25 << DECIMAL_BITS)}, gameData);
            moon->updateFunction = gs_updateMoon;
            gs_entity_t* ocean
                = gs_createEntityBefore(gossipStoneNode, &gameData->entityManager, 1, GS_NO_ANIMATION, false,
                                        GS_NO_ASSET, 1, (vec_t){0xFFFF, 0xFFFF + (104 << DECIMAL_BITS)}, gameData);
            ocean->drawFunction   = gs_drawOcean;
            ocean->updateFunction = gs_updateOcean;
            ocean->data           = heap_caps_calloc(1, sizeof(gs_ocean_t), MALLOC_CAP_SPIRAM);
            ocean->dataType       = GS_OCEAN_DATA;
            gs_entity_t* hill
                = gs_createEntityBefore(gossipStoneNode, &gameData->entityManager, 1, GS_NO_ANIMATION, false,
                                        GS_HILL_ASSET, 1, (vec_t){0xFFFF, 0xFFFF + (102 << DECIMAL_BITS)}, gameData);
            hill->drawFunction = gs_drawHill;
            hill->dataType     = GS_HILL_DATA;

            if (submode != GS_CRYSTAL_SUBMODE && submode != GS_RUNESTONES_SUBMODE)
            {
                gs_entity_t* rain
                    = gs_createEntityBefore(gossipStoneNode->next, &gameData->entityManager, 0, GS_LOOPING_ANIMATION,
                                            false, GS_RAIN_ASSET, 3, (vec_t){0xFFFF, 0xFFFF}, gameData);
                rain->drawFunction = (gameData->curTrack == 2 && !gameData->snowing) ? gs_drawRain : NULL;

                gs_entity_t* snow
                    = gs_createEntityBefore(gossipStoneNode->next, &gameData->entityManager, 0, GS_LOOPING_ANIMATION,
                                            false, GS_SNOW_ASSET, 8, (vec_t){0xFFFF, 0xFFFF}, gameData);
                snow->updateFunction = gs_updateSnow;
                snow->drawFunction   = gs_drawSnow;
            }

            gs_gossipStone_t* gsData = (gs_gossipStone_t*)gameData->entityManager.gossipStone->data;
            gsData->vel              = (vec_t){0, 0};
            gsData->angVel           = 0;
            gsData->rotateDeg        = (360 - 45) << DECIMAL_BITS;
            gsData->grounded         = true;

            for (int i = 0; i < MIN(abs(gameData->attendeesMisery), 300); i++)
            {
                gs_spawnOneGrass((gs_entity_t*)gameData->entityManager.entities->first->val);
            }
            gs_entity_t* wind = gs_createEntity(
                &gameData->entityManager, 0, GS_NO_ANIMATION, false, GS_NO_ASSET, 0,
                addVec2d(gameData->entityManager.camera.pos, (vec_t){-4480, gs_randomInt(0, 120) << DECIMAL_BITS}),
                gameData);
            wind->dataType                 = GS_WIND_DATA;
            wind->data                     = heap_caps_calloc(1, sizeof(gs_wind_t), MALLOC_CAP_SPIRAM);
            ((gs_wind_t*)wind->data)->yvel = gs_randomInt(-50, 50);
            wind->updateFunction           = gs_updateWind;
            wind->drawFunction             = NULL; // gs_drawWindDebug;

            break;
        }
        default:
        {
            break;
        }
    }
    // unique steps
    switch (submode)
    {
        case GS_GOSSIP_SUBMODE:
        {
            gData->messageList = gossipList;
            gData->arr_size    = GOSSIP_COUNT;
            break;
        }
        case GS_AMA_SUBMODE:
        {
            gData->messageList = AMAList;
            gData->arr_size    = AMA_COUNT;
            break;
        }
        case GS_TIPS_SUBMODE:
        {
            gData->messageList = tipsList;
            gData->arr_size    = TIPS_COUNT;
            break;
        }
        case GS_DLC_SUBMODE:
        {
            trophyUpdate(&(*gameData->trophyData)[THE_DLC_TROPH], 1, true);
            gData->messageList = dlcList;
            gData->arr_size    = DLC_COUNT;
            break;
        }
        case GS_CRYSTAL_SUBMODE:
        {
            gameData->entityManager.gossipStone->updateFunction = NULL;
            gameData->entityManager.camera.pos                  = (vec_t){0, 0};
            curNode                                             = gameData->entityManager.entities->first;
            // move stars on screen
            while (curNode != NULL)
            {
                gs_entity_t* curEntity = (gs_entity_t*)curNode->val;
                if (curEntity->assetIndex == GS_STAR_ASSET)
                {
                    curEntity->pos = (vec_t){gs_randomInt(-(TFT_WIDTH >> 1), TFT_WIDTH >> 1) * 16,
                                             gs_randomInt(-(TFT_HEIGHT >> 1), 2) * 16};
                }
                curNode = curNode->next;
            }
            gData->messageList = AMAList;
            gData->arr_size    = AMA_COUNT;
            gs_loadAsset(CRYSTAL_BALL_0_WSG, 2, &gameData->assets[GS_CRYSTAL_ASSET]);
            gs_entity_t* crystalBall = gs_createEntity(&gameData->entityManager, 1, GS_NO_ANIMATION, false,
                                                       GS_CRYSTAL_ASSET, 1, (vec_t){0, 0}, gameData);
            crystalBall->data        = heap_caps_calloc(1, sizeof(gs_crystalBall_t), MALLOC_CAP_SPIRAM);
            gs_crystalBall_t* cbData = (gs_crystalBall_t*)crystalBall->data;

            crystalBall->drawFunction = gs_drawCrystalBall;
            if (gameData->attendeesMisery >= 0)
            {
                float numerator
                    = (float)((GOSSIP_COUNT - 1) - trophyGetSavedValue(&(*gameData->trophyData)[THE_PROPHECY_TROPH]));
                int denominator      = GOSSIP_COUNT - 1;
                cbData->colorScaling = (int)(cTransparent * numerator / denominator);
                cbData->radiusShift  = 6;
                sprintf(cbData->dynamicText, "%.1f%%\n", 100 * numerator / denominator);
                crystalBall->updateFunction = NULL;
            }
            else
            {
                cbData->colorScaling = 27;
                cbData->radiusShift  = 6;
                sprintf(cbData->dynamicText, "After %d shakes, a new item appeared in the menu.\n",
                        (int)(gameData->attendeesMisery * -1));
                crystalBall->updateFunction = gs_updateCrystalBall;
            }
            break;
        }
        case GS_RUNESTONES_SUBMODE:
        {
            trophyUpdate(&(*gameData->trophyData)[THE_RUNESTONES_TROPH], 1, true);
            gameData->entityManager.gossipStone->updateFunction = NULL;
            gameData->entityManager.camera.pos                  = (vec_t){0, 0};
            gs_loadAsset(RUNE_0_WSG, RUNESTONE_RUNE_COUNT, &gameData->assets[GS_RUNES_ASSET]);
            gs_entity_t* runes = gs_createEntity(&gameData->entityManager, RUNESTONE_RUNE_COUNT, GS_NO_ANIMATION, false,
                                                 GS_RUNES_ASSET, 1, (vec_t){0, 0}, gameData);
            gs_runes_t* rData  = heap_caps_calloc(1, sizeof(gs_runes_t), MALLOC_CAP_SPIRAM);
            uint8_t macAddress[6] = {0};
            if (!getMacAddrNvs(macAddress))
            {
                ESP_LOGE("GS", "Failed to read MAC address for runestones");
            }
            runes->data         = rData;
            runes->drawFunction = gs_drawRunes;
            rData->runeA        = (macAddress[3] ^ macAddress[4] ^ macAddress[5]) % RUNESTONE_RUNE_COUNT;
            rData->runeB        = (macAddress[3] ^ macAddress[5]) % RUNESTONE_RUNE_COUNT;
            rData->month        = (macAddress[4] ^ macAddress[5]) % RUNESTONE_MONTH_COUNT;

            gData->runestoneMessages[0] = "These two runes emerged specifically for you.";
            gData->runestoneMessages[1] = runestoneRuneList[rData->runeA];
            gData->runestoneMessages[2] = runestoneRuneList[rData->runeB];
            gData->runestoneMessages[3] = runestoneMonthList[rData->month];
            gData->messageList          = gData->runestoneMessages;
            gData->arr_size             = ARRAY_SIZE(gData->runestoneMessages);
            gData->index                = 0;
            gData->progress             = 0;
            gData->dialogueFinished     = false;
            gData->onDialogueFinished   = NULL;
            break;
        }
        case GS_PROPHECY_SUBMODE:
        {
            setFrameRateUs(1000000 / FRAMERATE_MOON); // 60fps 16666 30fps 3333 24 fps 41666
            gData->messageList        = prophecyList;
            gData->arr_size           = PROPHECY_COUNT;
            gData->onDialogueFinished = gs_enableFlightControls;

            gameData->curTrack = 4; // romance of mine
            globalMidiPlayerPlaySongCb(&gameData->midis[gameData->curTrack], MIDI_BGM, midiDoneCb);

            node_t* before = gs_findLastNodeOfType(gameData->entityManager.gossipStone, GS_OCEAN_DATA);

            // waves
            for (int i = 0; i < 6; i++)
            {
                gs_entity_t* wave    = gs_createEntityBefore(before, &gameData->entityManager, 5, GS_NO_ANIMATION, true,
                                                             GS_WAVE_ASSET, 3, (vec_t){0, 0}, gameData);
                wave->data           = heap_caps_calloc(1, sizeof(gs_wave_t), MALLOC_CAP_SPIRAM);
                wave->updateFunction = gs_updateWave;
                wave->updateFarFunction = gs_updateFarWave;
                wave->drawFunction      = gs_drawWave;

                gs_randomizeWaveData(wave);
                gs_positionWave(wave);
            }

            before = gs_findLastNodeOfType(gameData->entityManager.gossipStone, GS_HILL_DATA);

            for (int i = 0; i < 6; i++)
            {
                gs_entity_t* wave = gs_createEntityBefore(before, &gameData->entityManager, 5, GS_NO_ANIMATION, true,
                                                          GS_WAVE_ASSET, 3, (vec_t){0, 0}, gameData);
                wave->data        = heap_caps_calloc(1, sizeof(gs_wave_t), MALLOC_CAP_SPIRAM);
                ((gs_wave_t*)wave->data)->fore = true;
                wave->updateFunction           = gs_updateWave;
                wave->updateFarFunction        = gs_updateFarWave;
                wave->drawFunction             = gs_drawWave;

                gs_randomizeWaveData(wave);
                gs_positionWave(wave);
            }

            gs_loadAsset(HI_RES_MOON_WSG, 1, &gameData->assets[GS_HI_RES_MOON_ASSET]);
            gameData->assets[GS_HI_RES_MOON_ASSET].originX = 180;
            gameData->assets[GS_HI_RES_MOON_ASSET].originY = 127;
            gs_loadAsset(BLUE_MOON_WSG, 1, &gameData->assets[GS_BLUE_MOON_ASSET]);
            gameData->assets[GS_BLUE_MOON_ASSET].originX = 145;
            //  gameData->assets[GS_BLUE_MOON_ASSET].originY = 127;
            gs_loadAsset(LANDING_WSG, 1, &gameData->assets[GS_LANDING_ASSET]);

            for (int i = 0; i < 200; i++)
            {
                gs_entity_t* particle  = gs_createEntity(&gameData->entityManager, 1, GS_NO_ANIMATION, false,
                                                         GS_NO_ASSET, 1, (vec_t){0, 0}, gameData);
                particle->data         = heap_caps_calloc(1, sizeof(gs_particle_t), MALLOC_CAP_SPIRAM);
                particle->dataType     = GS_PARTICLE_DATA;
                particle->drawFunction = NULL;
            }
            break;
        }
        case GS_MOON_SUBMODE:
        {
            drawRectFilled(0, 0, TFT_WIDTH, TFT_HEIGHT, c032);
            int16_t x = 0;
            int16_t y = 100;
            drawTextWordWrapCentered(&gameData->font_gossip, c135, "generating...", &x, &y, TFT_WIDTH, 140);
            setFrameRateUs(1000000 / FRAMERATE_MOON); // 60fps 16666 30fps 3333 24 fps 41666
            gData->messageList = moonList;
            gData->arr_size    = MOON_COUNT;

            gameData->curTrack = 6; // moonRock, (switch to moonBounce 5 if shielded)
            globalMidiPlayerPlaySongCb(&gameData->midis[gameData->curTrack], MIDI_BGM, midiDoneCb);
            // gameData->entityManager.gossipStone->pos = (vec_t){0, 0};
            // spawn above the top center of the tilemap
            gameData->entityManager.gossipStone->pos = (vec_t){0, -((118 * 64) << DECIMAL_BITS)};
            gameData->entityManager.camera.pos       = gameData->entityManager.gossipStone->pos;
            ((gs_gossipStone_t*)gameData->entityManager.gossipStone->data)->vel = (vec_t){0, 10000};
            gameData->entityManager.gossipStone->updateFunction                 = gs_updateGossipStone;
            gs_enableFlightControls(gameData->entityManager.gossip);

            gs_loadAsset(PULPIT_WSG, 1, &gameData->assets[GS_PULPIT_ASSET]);
            gs_generateMoonTilemap(gameData->entityManager.tilemap);
            curNode = gameData->entityManager.entities->first;
            while (curNode != NULL)
            {
                gs_entity_t* curEntity = (gs_entity_t*)curNode->val;
                if (curEntity->assetIndex == GS_STAR_ASSET)
                {
                    curEntity->pos = addVec2d(gameData->entityManager.camera.pos,
                                              (vec_t){gs_randomInt(-(TFT_WIDTH >> 1), TFT_WIDTH >> 1) * 16,
                                                      gs_randomInt(-(TFT_HEIGHT >> 1), TFT_HEIGHT >> 1) * 16});
                }
                curNode = curNode->next;
            }
            gs_loadAsset(SUN_WSG, 1, &gameData->assets[GS_SUN_ASSET]);
            // create the sun
            gs_entity_t* sun
                = gs_createEntityBefore(gameData->entityManager.gossipStoneNode, &gameData->entityManager, 1,
                                        GS_LOOPING_ANIMATION, true, GS_SUN_ASSET, 1,
                                        (vec_t){(118 * 64 - TILE_FIELD_WIDTH * 32) * (1 << DECIMAL_BITS),
                                                (123 * 64 + 32 - TILE_FIELD_HEIGHT * 32) * (1 << DECIMAL_BITS)},
                                        gameData);
            sun->drawFunction = gs_drawAssetZoomable;
            gs_loadAsset(BEAN_DITHERED_WSG, 1, &gameData->assets[GS_BEAN_ASSET]);
            // temp
            //((gs_gossipStone_t*)gameData->entityManager.gossipStone->data)->gravity = 100;
            break;
        }
        case GS_ATTENDEE_MISERY_SUBMODE:
        case GS_ENLIGHTENED_ATTENDEES_SUBMODE:
        {
            gameData->entityManager.camera.pos = (vec_t){0, 0};
            gs_enterAttendeeMiserySubmode();
            gs_entity_t* scorePage  = gs_createEntity(&gameData->entityManager, 0, GS_NO_ANIMATION, false, GS_NO_ASSET,
                                                      0, (vec_t){0xFFFF, 0xFFFF}, gameData);
            scorePage->drawFunction = gs_drawScorePage;
            break;
        }
        default:
        {
            break;
        }
    }

    printf("entering submode %d with %d entities with the following assetID/datatype:\n", submode,
           gameData->entityManager.entities->length);
    curNode = gameData->entityManager.entities->first;
    while (curNode != NULL)
    {
        printf("%d/%d ,", ((gs_entity_t*)curNode->val)->assetIndex, ((gs_entity_t*)curNode->val)->dataType);
        curNode = curNode->next;
    }
    printf("\n");
}

static void gs_freeScoreImages(void)
{
    for (int i = 0; i < ARRAY_SIZE(gameData->attendeeMiseryHighScoreImages); i++)
    {
        if (gameData->attendeeMiseryHighScoreImages[i].w != 0)
        {
            freeWsg(&gameData->attendeeMiseryHighScoreImages[i]);
        }
        if (gameData->enlightenedAttendeesHighScoreImages[i].w != 0)
        {
            freeWsg(&gameData->enlightenedAttendeesHighScoreImages[i]);
        }
    }
}

static void gs_loadAttendeeMiseryScores(const char* key, gs_attendeeMiseryScore_t scores[], uint8_t count)
{
    size_t storedSize = 0;
    if (!readNamespaceNvsBlob(GS_ATTENDEE_MISERY_HS_NAMESPACE, key, NULL, &storedSize))
    {
        return;
    }

    size_t currentSize = count * sizeof(scores[0]);
    if (storedSize == currentSize)
    {
        return;
    }

    size_t legacySize = count * sizeof(gs_legacyAttendeeMiseryScore_t);
    if (storedSize != legacySize)
    {
        return;
    }

    gs_legacyAttendeeMiseryScore_t legacyScores[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT] = {0};
    size_t readSize                                                                  = sizeof(legacyScores[0]) * count;
    if (!readNamespaceNvsBlob(GS_ATTENDEE_MISERY_HS_NAMESPACE, key, legacyScores, &readSize))
    {
        return;
    }

    for (int i = 0; i < count; i++)
    {
        scores[i].score      = legacyScores[i].score;
        scores[i].packedName = legacyScores[i].packedName;
    }
    writeNamespaceNvsBlob(GS_ATTENDEE_MISERY_HS_NAMESPACE, key, scores, currentSize);
}

static fairy_t gs_getLocalFairy(void)
{
    savedProfile_t localProfile = {0};
    size_t profileSize          = sizeof(localProfile);
    if (!readNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], &localProfile, &profileSize))
    {
        return (fairy_t){0};
    }
    return localProfile.fairy;
}

void gs_initAttendeeMiseryHighScores(const swadgeMode_t* mode)
{
    readNvs32(gs_key_attendeesMisery, &gameData->attendeesMisery);

    gs_loadAttendeeMiseryScores(GS_ATTENDEE_MISERY_HS_KEY, gameData->attendeeMiseryHighScores,
                                ARRAY_SIZE(gameData->attendeeMiseryHighScores));
    gs_loadAttendeeMiseryScores(GS_ENLIGHTENED_ATTENDEES_HS_KEY, gameData->enlightenedAttendeesHighScores,
                                ARRAY_SIZE(gameData->enlightenedAttendeesHighScores));

    list_t swadgePasses = {0};
    getSwadgePasses(&swadgePasses, mode, true);
    bool savePositive  = false;
    bool saveNegative  = false;
    fairy_t localFairy = gs_getLocalFairy();

    for (node_t* node = swadgePasses.first; node; node = node->next)
    {
        swadgePassData_t* pass = node->val;
        int32_t score          = pass->data.packet.gossipStone.attendeeMisery;
        if (score < 0)
        {
            int32_t packedName = pass->data.packet.username;
            gs_rememberEnlightenedAttendeeName(packedName);
            bool removedPositive = gs_removeAttendeeScore(gameData->attendeeMiseryHighScores, packedName);
            savePositive |= removedPositive;
            saveNegative |= gs_updateNegativeAttendeeScore(score, packedName, &pass->data.packet.fairyCol.fairy);
        }
    }

    nameData_t username = *getSystemUsername();
    int32_t localName   = GET_PACKED_USERNAME(username);
    if (gameData->attendeesMisery < 0)
    {
        gs_rememberEnlightenedAttendeeName(localName);
        savePositive |= gs_removeAttendeeScore(gameData->attendeeMiseryHighScores, localName);
        saveNegative |= gs_updateNegativeAttendeeScore(gameData->attendeesMisery, localName, &localFairy);
    }

    for (node_t* node = swadgePasses.first; node; node = node->next)
    {
        swadgePassData_t* pass = node->val;
        int32_t score          = pass->data.packet.gossipStone.attendeeMisery;
        int32_t packedName     = pass->data.packet.username;
        if (score > 0)
        {
            if (!gs_hasEnlightenedAttendeeName(packedName))
            {
                savePositive |= gs_updatePositiveAttendeeScore(score, packedName, &pass->data.packet.fairyCol.fairy);
            }
        }
    }

    if (gameData->attendeesMisery > 0 && !gs_hasEnlightenedAttendeeName(localName))
    {
        savePositive |= gs_updatePositiveAttendeeScore(gameData->attendeesMisery, localName, &localFairy);
    }

    if (savePositive || saveNegative || swadgePasses.length > 0)
    {
        switchToSpeaker();
        dacStop();
        gs_saveAttendeeMiseryHighScores(savePositive, saveNegative);
        for (node_t* node = swadgePasses.first; node; node = node->next)
        {
            setPacketUsedByMode(node->val, mode, true);
        }
        dacStart();
    }
    freeSwadgePasses(&swadgePasses);
}

void gs_enterAttendeeMiserySubmode(void)
{
    nameData_t username = *getSystemUsername();
    int32_t packedName  = GET_PACKED_USERNAME(username);
    fairy_t fairy       = gs_getLocalFairy();
    bool savePositive   = false;
    bool saveNegative   = false;

    if (gameData->attendeesMisery < 0)
    {
        savePositive = gs_removeAttendeeScore(gameData->attendeeMiseryHighScores, packedName);
        saveNegative = gs_updateNegativeAttendeeScore(gameData->attendeesMisery, packedName, &fairy);
    }
    else if (gameData->attendeesMisery > 0 && !gs_hasEnlightenedAttendeeName(packedName))
    {
        savePositive = gs_updatePositiveAttendeeScore(gameData->attendeesMisery, packedName, &fairy);
    }

    if (savePositive || saveNegative)
    {
        gs_saveAttendeeMiseryHighScores(savePositive, saveNegative);
    }
}

static void gs_addAttendeeMiseryToSwadgePass(swadgePassPacket_t* packet)
{
    int32_t attendeesMisery = 0;
    readNvs32(gs_key_attendeesMisery, &attendeesMisery);
    packet->gossipStone.attendeeMisery = attendeesMisery;
}

static bool gs_updatePositiveAttendeeScore(int32_t score, int32_t packedName, const fairy_t* fairy)
{
    if (score <= 0 || gs_hasEnlightenedAttendeeName(packedName))
    {
        return false;
    }

    gs_attendeeMiseryScore_t* scores = gameData->attendeeMiseryHighScores;
    int existingIdx                  = -1;
    bool changed                     = false;
    for (int i = 0; i < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT; i++)
    {
        if (scores[i].score > 0 && scores[i].packedName == packedName)
        {
            existingIdx = i;
            break;
        }
    }
    if (existingIdx >= 0 && memcmp(&scores[existingIdx].fairy, fairy, sizeof(*fairy)) != 0)
    {
        scores[existingIdx].fairy = *fairy;
        changed                   = true;
    }
    if (existingIdx >= 0)
    {
        if (score <= scores[existingIdx].score)
        {
            return changed;
        }
        gs_removeAttendeeScore(scores, packedName);
    }

    int insertIdx = 0;
    while (insertIdx < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT && scores[insertIdx].score > score)
    {
        insertIdx++;
    }
    if (insertIdx == GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT)
    {
        return changed;
    }
    for (int i = GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT - 1; i > insertIdx; i--)
    {
        scores[i] = scores[i - 1];
    }
    scores[insertIdx] = (gs_attendeeMiseryScore_t){.score = score, .packedName = packedName, .fairy = *fairy};
    return true;
}

static bool gs_updateNegativeAttendeeScore(int32_t score, int32_t packedName, const fairy_t* fairy)
{
    if (score >= 0)
    {
        return false;
    }
    gs_rememberEnlightenedAttendeeName(packedName);

    gs_attendeeMiseryScore_t* scores = gameData->enlightenedAttendeesHighScores;
    int existingIdx                  = -1;
    bool changed                     = false;
    for (int i = 0; i < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT; i++)
    {
        if (scores[i].score < 0 && scores[i].packedName == packedName)
        {
            existingIdx = i;
            break;
        }
    }
    if (existingIdx >= 0 && memcmp(&scores[existingIdx].fairy, fairy, sizeof(*fairy)) != 0)
    {
        scores[existingIdx].fairy = *fairy;
        changed                   = true;
    }
    if (existingIdx >= 0)
    {
        if (score >= scores[existingIdx].score)
        {
            return changed;
        }
        gs_removeAttendeeScore(scores, packedName);
    }

    int insertIdx = 0;
    while (insertIdx < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT && scores[insertIdx].score < 0
           && scores[insertIdx].score <= score)
    {
        insertIdx++;
    }
    if (insertIdx == GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT)
    {
        return changed;
    }
    for (int i = GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT - 1; i > insertIdx; i--)
    {
        scores[i] = scores[i - 1];
    }
    scores[insertIdx] = (gs_attendeeMiseryScore_t){.score = score, .packedName = packedName, .fairy = *fairy};
    return true;
}

static bool gs_removeAttendeeScore(gs_attendeeMiseryScore_t scores[], int32_t packedName)
{
    for (int i = 0; i < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT; i++)
    {
        if (scores[i].score != 0 && scores[i].packedName == packedName)
        {
            for (int j = i; j < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT - 1; j++)
            {
                scores[j] = scores[j + 1];
            }
            memset(&scores[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT - 1], 0, sizeof(scores[0]));
            return true;
        }
    }
    return false;
}

static bool gs_hasEnlightenedAttendeeName(int32_t packedName)
{
    for (uint8_t i = 0; i < gameData->enlightenedAttendeeNameCount; i++)
    {
        if (gameData->enlightenedAttendeeNames[i] == packedName)
        {
            return true;
        }
    }
    return false;
}

static void gs_rememberEnlightenedAttendeeName(int32_t packedName)
{
    if (gs_hasEnlightenedAttendeeName(packedName)
        || gameData->enlightenedAttendeeNameCount >= GS_MAX_ENLIGHTENED_ATTENDEES)
    {
        return;
    }
    gameData->enlightenedAttendeeNames[gameData->enlightenedAttendeeNameCount++] = packedName;
}

static void gs_saveAttendeeMiseryHighScores(bool savePositive, bool saveNegative)
{
    if (savePositive)
    {
        writeNamespaceNvsBlob(GS_ATTENDEE_MISERY_HS_NAMESPACE, GS_ATTENDEE_MISERY_HS_KEY,
                              gameData->attendeeMiseryHighScores, sizeof(gameData->attendeeMiseryHighScores));
    }
    if (saveNegative)
    {
        writeNamespaceNvsBlob(GS_ATTENDEE_MISERY_HS_NAMESPACE, GS_ENLIGHTENED_ATTENDEES_HS_KEY,
                              gameData->enlightenedAttendeesHighScores,
                              sizeof(gameData->enlightenedAttendeesHighScores));
    }
}
