#pragma once
#include "swadge.h"
#include "gs_typedef.h"
#include "gs_entityManager.h"
#include "time.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum __attribute__((packed))
{
    GS_MENU_SUBMODE,
    GS_GOSSIP_SUBMODE,
    GS_AMA_SUBMODE,
    GS_PROPHECY_SUBMODE,
    GS_TIPS_SUBMODE,
    GS_DLC_SUBMODE,
    GS_MOON_SUBMODE,
    GS_CRYSTAL_SUBMODE,
} gs_submode_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct gs_gameData_t
{
    const trophyData_t (*trophyData)[GS_TROPHY_COUNT];
    // Current stuff being shown
    gs_submode_t submode;
    gs_submode_t newSubmode;
    // Main Menu
    menu_t* menu;
    menuZorldoRenderer_t* menuRenderer;
    font_t font_gossip; // IBM VGA 8 font
    font_t font_big;    // Oxanium
    font_t font_big_outline;
    // All buttons states
    uint16_t btnState;
    // Momentary downpresses on each button
    uint16_t btnDownState;
    // The state of two linear touchpads.
    linearTouch_t touchState[2];
    // IMU Variables
    vec3d_t lastOrientation;
    list_t shakeHistory;
    bool isShook;
    int32_t elapsedUs; // Time elapsed since the last frame in microseconds
    uint32_t clock;    // Increments forever by elapsedUs>>10, and overflows.
    gs_entityManager_t entityManager;
    gs_asset_t assets[NUM_ASSETS];
    led_t leds[CONFIG_NUM_LEDS];
    int16_t ledValue; // Ticks down for a sparkly reward.

    // cnfsFileIdx_t songs[1];
    // int8_t currentSongIdx;
    // midiFile_t songMidi;
    // int32_t headroom; // volume fade from 0x4000 to 0x0
    // bool songFading;

    // NVS related
    // Usage: Each bit is a gossip seen or unseen.
    int32_t* gossipProgress;
    // The number of shakes so far. Stops counting when the prophecy is complete. Set the negative bit for completing
    // the prophecy.
    int32_t attendeesMisery;
    // The last time an AMA fortune was told.
    time_t amaTimeStamp;
    // The last time a gossip buff was granted.
    time_t buffTimeStamp;

    // If true, the next shake gives new gossip and this becomes false.
    bool gossipBuff;
    // True if the thermometer has gone below 21
    bool snowing;
    wsgPalette_t snowPal;

    midiFile_t midis[7];
    int curTrack;
} gs_gameData_t;

//==============================================================================
// Functions
//==============================================================================

void gs_populateMenu(void);
void gs_setAssetMetaData(void);
void midiDoneCb(void);

//==============================================================================
// Externs
//==============================================================================

extern swadgeMode_t gossipStoneMode;
extern heatshrink_decoder* gs_hsd;
extern uint8_t* gs_decodeSpace;