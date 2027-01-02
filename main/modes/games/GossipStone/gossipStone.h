#pragma once
#include "swadge.h"
#include "swadgePass.h"
#include "gs_typedef.h"
#include "gs_entityManager.h"
#include "fairyCollectionData.h"
#include "time.h"

//==============================================================================
// Enums
//==============================================================================

#define GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT 9
#define GS_MAX_ENLIGHTENED_ATTENDEES        (MAX_NUM_SWADGE_PASSES + 1)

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
    GS_ATTENDEE_MISERY_SUBMODE,
    GS_ENLIGHTENED_ATTENDEES_SUBMODE,
    GS_RUNESTONES_SUBMODE,
} gs_submode_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    int32_t score;
    int32_t packedName;
    fairy_t fairy;
} gs_attendeeMiseryScore_t;

typedef struct gs_gameData_t
{
    const trophyData_t (*trophyData)[GS_TROPHY_COUNT];
    // Current stuff being shown
    gs_submode_t submode;
    gs_submode_t newSubmode;
    // Main Menu
    menu_t* menu;
    menuZorldoRenderer_t* menuRenderer;
    uint8_t runestoneMenuShakeCount;
    font_t font_gossip; // IBM VGA 8 font
    font_t font_big;    // Oxanium
    font_t font_big_outline;
    // All buttons states
    uint16_t btnState;
    // Momentary downpresses on each button
    uint16_t btnDownState;
    // The state of two linear touchpads.
    linearTouch_t touchState[2];
    linearTouch_t previousTouchState[2];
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
    gs_attendeeMiseryScore_t attendeeMiseryHighScores[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT];
    gs_attendeeMiseryScore_t enlightenedAttendeesHighScores[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT];
    wsg_t attendeeMiseryHighScoreImages[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT];
    wsg_t enlightenedAttendeesHighScoreImages[GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT];
    int32_t enlightenedAttendeeNames[GS_MAX_ENLIGHTENED_ATTENDEES];
    uint8_t enlightenedAttendeeNameCount;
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