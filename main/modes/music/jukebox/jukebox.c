/**
 * @file jukebox.c
 * @author Brycey92 & VanillyNeko
 * @brief Equivalent to a sound-test mode from older games
 * @date 2023-08-26
 */

/*==============================================================================
 * Includes
 *============================================================================*/

#include "modeIncludeList.h"
#include "portableDance.h"
#include "jukebox.h"
#include "linked_list.h"

/*==============================================================================
 * Defines
 *============================================================================*/

#define CORNER_OFFSET           14
#define JUKEBOX_SPRITE_Y_OFFSET 3
#define BUTTON_COUNT            8

#define MAX_DECORATIONS_ON_SCREEN       10
#define MIN_DECORATION_DELAY_US_PAUSED  1000000
#define MAX_DECORATION_DELAY_US_PAUSED  4000000
#define MIN_DECORATION_DELAY_US_PLAYING 200000
#define MAX_DECORATION_DELAY_US_PLAYING 600000
#define MIN_DECORATION_SPEED_PAUSED     24 // pixels to rise per second
#define MAX_DECORATION_SPEED_PAUSED     48
#define MIN_DECORATION_SPEED_PLAYING    96
#define MAX_DECORATION_SPEED_PLAYING    144
#define MAX_DECORATION_ROTATE_DEG       30

/*==============================================================================
 * Const variable, before structs
 *============================================================================*/

// Note, the length of this array is used to define jukebox_t.noteGraphics
// Also update jukeboxIsDecorationUpsideDownable() if something is added here
static const cnfsFileIdx_t noteGraphics[] = {
    QUAVER_WSG,          DOUBLE_QUAVER_WSG, F_CLEF_WSG,          HALF_NOTE_WSG,
    TAILLESS_QUAVER_WSG, TREBLE_CLEF_WSG,   TWO_TAIL_QUAVER_WSG, WHOLE_NOTE_WSG,
};

/*==============================================================================
 * Structs
 *============================================================================*/

typedef struct
{
    const cnfsFileIdx_t fIdx;
    const char* name;
} jukeboxTrack_t;

typedef struct
{
    const swadgeMode_t* mode;
    const jukeboxTrack_t* tracks;
    const uint8_t numTracks;
    bool hasMusic;
    bool hasSfx;
    const uint8_t sfxStartIdx;
} jukeboxMode_t;

typedef struct
{
    wsg_t* graphic;
    int16_t x;
    float y;
    int16_t rotateDeg;
    uint8_t speed; // pixels to move up per second
} jukeboxDecoration_t;

typedef struct
{
    list_t* options;
    node_t* cur;
} jb_uiItem;

enum UI_ITEMS
{
    UI_ITEM,
    UI_PLAYBACK,
    UI_CATEGORY,
    UI_MODE,
    UI_TRACK,
    UI_ITEM_COUNT, // keep at the end
};

typedef enum
{
    PLAYBACK_ONCE,
    PLAYBACK_AUTOPLAY,
    PLAYBACK_SHUFFLE,
    PLAYBACK_LOOP,
    PLAYBACK_COUNT,
} jukeboxPlayback_t;

typedef struct
{
    // Fonts
    font_t radiostars;

    // WSGs
    wsg_t buttonWsgs[BUTTON_COUNT];
    wsg_t jukeboxSprite;

    // Light Dances
    portableDance_t* portableDances;

    // Jukebox Stuff
    jb_uiItem uiItems[UI_ITEM_COUNT];
    bool isPlaying;
    bool playingSilence;
    uint16_t buttonState;

    // Loaded MIDIs
    midiFile_t* midis;
    midiFile_t silence;

    // Screen Decorations
    jukeboxDecoration_t decorations[MAX_DECORATIONS_ON_SCREEN];
    int64_t usSinceLastDecoration;
    uint32_t usBetweenDecorations;
    wsg_t noteGraphics[ARRAY_SIZE(noteGraphics)];
} jukebox_t;

/*==============================================================================
 * Prototypes
 *============================================================================*/

static void jukeboxEnterMode(void);
static void jukeboxExitMode(void);
static void FisherYatesShuffle(void);
static void rebuildUI_Modes(void);
static void rebuildUI_Tracks(void);
static void jukeboxButtonCallback(buttonEvt_t* evt);
static const char* jukeboxGetTrackNameFromGuid(int64_t guid);
static bool jukeboxIsBgm(int64_t guid);
static int64_t jukeboxGetCurrentTrackGuid(void);
static void jukeboxPlayCurrentTrack(void);
static void jukeboxMainLoop(int64_t elapsedUs);
static void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void jukeboxTrackDoneCb(void);
static midiFile_t* jukeboxLoadModes(const jukeboxMode_t* modeArray, uint8_t numModes);
static void jukeboxFreeModes(const jukeboxMode_t* modeArray, uint8_t numModes, midiFile_t* midis);
static bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i);
static void* jukeboxIndexToListValue(intptr_t index);
static int64_t jukeboxListValueToIndex(const void* value);

/*==============================================================================
 * Const Variables
 *============================================================================*/

static const char jukeboxName[] = "Jukebox";

// Text
#ifdef SW_VOL_CONTROL
static const char str_bgm_muted[] = "Swadge music is muted!";
static const char str_sfx_muted[] = "Swadge SFX are muted!";
#endif
static const char str_playback[]                   = "Playback:";
static const char str_once[]                       = "Once";
static const char str_autoplay[]                   = "Autoplay";
static const char str_shuffle[]                    = "Shuffle";
static const char str_loop[]                       = "Loop";
static const char* const playbacks[PLAYBACK_COUNT] = {str_once, str_autoplay, str_shuffle, str_loop};
static const char str_category[]                   = "Category:";
static const char str_all[]                        = "All";
static const char str_music[]                      = "Music";
static const char str_sfx[]                        = "Sound FX";
static const char* const categories[]              = {str_all, str_music, str_sfx};

static const char str_mode[]  = "Mode:";
static const char str_track[] = "Track:";

static const char str_start[] = "Start";
static const char str_stop[]  = "Stop";
static const char str_skip[]  = "Skip";
static const char str_exit[]  = "Exit";

static const jukeboxTrack_t tutorial[] = {
    {
        .fIdx = INTROJINGLE_MID,
        .name = "Intro Jingle",
    },
    {
        .fIdx = MAXIMUM_HYPE_CREDITS_TEASER_MID,
        .name = "Maximum Hype Teaser",
    },
};

static const jukeboxTrack_t beanCatch[] = {
    {
        .fIdx = BC_BEEP_0_MID,
        .name = "Beep 0",
    },
    {
        .fIdx = BC_BEEP_1_MID,
        .name = "Beep 1",
    },
    {
        .fIdx = BC_BEEP_2_MID,
        .name = "Beep 2",
    },
    {
        .fIdx = BC_BEEP_3_MID,
        .name = "Beep 3",
    },
    {
        .fIdx = BC_SCORE_POINT_MID,
        .name = "Score Point",
    },
    {
        .fIdx = BC_STRIKE_MID,
        .name = "Strike",
    },
};

static const jukeboxTrack_t tomisQuest[] = {
    {
        .fIdx = ADVENTURE_AWAITS_MID,
        .name = "Adventure Awaits",
    },
    {
        .fIdx = R_DOOR_OPEN_MID,
        .name = "Door Open",
    },
    {
        .fIdx = R_E_BLOCK_MID,
        .name = "Block",
    },
    {
        .fIdx = R_E_DAMAGE_MID,
        .name = "Damage",
    },
    {
        .fIdx = R_E_DEAD_MID,
        .name = "Dead",
    },
    {
        .fIdx = R_E_FREEZE_MID,
        .name = "Freeze",
    },
    {
        .fIdx = R_GAME_OVER_MID,
        .name = "Game Over",
    },
    {
        .fIdx = R_HEALTH_MID,
        .name = "Health",
    },
    {
        .fIdx = R_ITEM_GET_MID,
        .name = "Item Get",
    },
    {
        .fIdx = R_LAVA_DMG_MID,
        .name = "Lava",
    },
    {
        .fIdx = R_P_CHARGE_START_MID,
        .name = "Charge Start",
    },
    {
        .fIdx = R_P_CHARGE_MID,
        .name = "Charge",
    },
    {
        .fIdx = R_P_DAMAGE_MID,
        .name = "Damage",
    },
    {
        .fIdx = R_P_ICE_MID,
        .name = "Ice",
    },
    {
        .fIdx = R_P_MISSILE_MID,
        .name = "Missile",
    },
    {
        .fIdx = R_P_SHOOT_MID,
        .name = "Shoot",
    },
    {
        .fIdx = R_P_XRAY_MID,
        .name = "X-Ray",
    },
    {
        .fIdx = R_WARP_MID,
        .name = "Warp",
    },
};

static const jukeboxTrack_t talkyRocky[] = {
    {
        .fIdx = TR_MYSTICAL_GOSSIP_MID,
        .name = "Mystical Gossip",
    },
    {
        .fIdx = TR_ROCK_TALK_MID,
        .name = "Rock Talk",
    },
    {
        .fIdx = TR_ROMANCE_OF_MINE_MID,
        .name = "Romance of Mine",
    },
    {
        .fIdx = TR_MOON_BOUNCE_MID,
        .name = "Moon Bounce",
    },
    {
        .fIdx = TR_MOON_ROCK_MID,
        .name = "Moon Rock",
    },
};

static const jukeboxTrack_t gottaGo[] = {
    {
        .fIdx = BOSS_MOVEOVA_MID,
        .name = "Boss Move Ova",
    },
    {
        .fIdx = OUT_OF_THE_WAY_MID,
        .name = "Out of the Way",
    },
};

static const jukeboxTrack_t roboRunner[] = {
    {
        .fIdx = ROBO_RUNNER_BGM_MID,
        .name = "Robo Runner BGM",
    },
};

static const jukeboxTrack_t credits[] = {
    {
        .fIdx = MAXIMUM_HYPE_CREDITS_MID,
        .name = "Maximum Hype",
    },
};

static const jukeboxTrack_t mainMenu[] = {
    {
        .fIdx = SECRET_MID,
        .name = "Secret",
    },
};

static const jukeboxMode_t modes[] = {
    {
        .mode      = &introMode,
        .tracks    = tutorial,
        .numTracks = ARRAY_SIZE(tutorial),
        .hasMusic  = true,
        .hasSfx    = false,
    },
    {
        .mode        = &rayMode,
        .tracks      = tomisQuest,
        .numTracks   = ARRAY_SIZE(tomisQuest),
        .hasMusic    = true,
        .hasSfx      = true,
        .sfxStartIdx = 1,
    },
    {
        .mode        = &beancatchMode,
        .tracks      = beanCatch,
        .numTracks   = ARRAY_SIZE(beanCatch),
        .hasMusic    = false,
        .hasSfx      = true,
        .sfxStartIdx = 0,
    },
    {
        .mode      = &gottaGoMode,
        .tracks    = gottaGo,
        .numTracks = ARRAY_SIZE(gottaGo),
        .hasMusic  = true,
        .hasSfx    = false,
    },
    {
        .mode      = &gossipStoneMode,
        .tracks    = talkyRocky,
        .numTracks = ARRAY_SIZE(talkyRocky),
        .hasMusic  = true,
        .hasSfx    = false,
    },
    {
        .mode      = &roboRunnerMode,
        .tracks    = roboRunner,
        .numTracks = ARRAY_SIZE(roboRunner),
        .hasMusic  = true,
        .hasSfx    = false,
    },
    {
        .mode      = &modeCredits,
        .tracks    = credits,
        .numTracks = ARRAY_SIZE(credits),
        .hasMusic  = true,
        .hasSfx    = false,
    },
    {
        .mode      = &mainMenuMode,
        .tracks    = mainMenu,
        .numTracks = ARRAY_SIZE(mainMenu),
        .hasMusic  = true,
        .hasSfx    = false,
    },
};

/*==============================================================================
 * Variables
 *============================================================================*/

swadgeMode_t jukeboxMode = {
    .modeName                 = jukeboxName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = jukeboxEnterMode,
    .fnExitMode               = jukeboxExitMode,
    .fnMainLoop               = jukeboxMainLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = jukeboxBackgroundDrawCb,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
};

static jukebox_t* jukebox;

static void* jukeboxIndexToListValue(intptr_t index)
{
    return (void*)index;
}

static int64_t jukeboxListValueToIndex(const void* value)
{
    return (int64_t)(intptr_t)value;
}

/*============================================================================
 * Functions
 *==========================================================================*/

/**
 * Initializer for jukebox
 */
static void jukeboxEnterMode(void)
{
    // Allocate zero'd memory for the mode
    jukebox = heap_caps_calloc(1, sizeof(jukebox_t), MALLOC_CAP_8BIT);

    // init UI data
    // UI_ITEM is tracking all the menu items vertically displayed
    for (int64_t i = 0; i < UI_ITEM_COUNT; i++)
    {
        jukebox->uiItems[i].options = heap_caps_calloc(1, sizeof(list_t), MALLOC_CAP_SPIRAM);
        push(jukebox->uiItems[UI_ITEM].options, jukeboxIndexToListValue(i));
    }
    jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->first->next;

    // UI_PLAYBACK always has options:  PLAY ONCE, AUTOPLAY NEXT, SHUFFLE, LOOP
    for (int64_t i = 0; i < ARRAY_SIZE(playbacks); i++)
    {
        push(jukebox->uiItems[UI_PLAYBACK].options, jukeboxIndexToListValue(i));
    }
    jukebox->uiItems[UI_PLAYBACK].cur = jukebox->uiItems[UI_PLAYBACK].options->first;

    // UI_CATEGORY always has options: ALL, MUSIC, SFX
    for (int64_t i = 0; i < ARRAY_SIZE(categories); i++)
    {
        push(jukebox->uiItems[UI_CATEGORY].options, jukeboxIndexToListValue(i));
    }
    jukebox->uiItems[UI_CATEGORY].cur = jukebox->uiItems[UI_CATEGORY].options->first;
    rebuildUI_Modes();
    rebuildUI_Tracks();

    // Load fonts
    loadFont(RADIOSTARS_FONT, &jukebox->radiostars, false);

    // Load images
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        loadWsg(JUKE_BUTTON_0_WSG + i, &jukebox->buttonWsgs[i], false);
    }

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        loadWsg(noteGraphics[i], &jukebox->noteGraphics[i], false);
    }

    loadWsg(JUKEBOX_WSG, &jukebox->jukeboxSprite, false);

    // Load midis
    jukebox->midis = jukeboxLoadModes(modes, ARRAY_SIZE(modes));
    loadMidiFile(SILENCE_MID, &jukebox->silence, true);

    // Initialize portable dances
    jukebox->portableDances = initPortableDance(NULL);

    // Disable flashlight dance
    portableDanceDisableDance(jukebox->portableDances, "Flashlight");

    globalMidiPlayerStop(true);
}

/**
 * Called when jukebox is exited
 */
static void jukeboxExitMode(void)
{
    globalMidiPlayerStop(true);

    // Free UI Items
    for (int i = 0; i < UI_ITEM_COUNT; i++)
    {
        clear(jukebox->uiItems[i].options);
        heap_caps_free(jukebox->uiItems[i].options);
    }

    // Free fonts
    freeFont(&jukebox->radiostars);

    // Free images
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        freeWsg(&jukebox->buttonWsgs[i]);
    }

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        freeWsg(&jukebox->noteGraphics[i]);
    }

    // Free allocated midis
    jukeboxFreeModes(modes, ARRAY_SIZE(modes), jukebox->midis);
    unloadMidiFile(&jukebox->silence);

    // Free dances
    freePortableDance(jukebox->portableDances);

    heap_caps_free(jukebox);
}

/**
 * @brief Shuffle the current tracks
 *
 * See https://en.wikipedia.org/wiki/Fisher%E2%80%93Yates_shuffle
 *
 */
static void FisherYatesShuffle(void)
{
    list_t* tracks = jukebox->uiItems[UI_TRACK].options;
    for (int i = tracks->length - 1; i > 0; i--)
    {
        int32_t k     = esp_random() % (i + 1);
        node_t* nodeI = tracks->first;
        node_t* nodeK = tracks->first;
        for (int j = 0; j < i; j++)
        {
            nodeI = nodeI->next;
        }
        for (int j = 0; j < k; j++)
        {
            nodeK = nodeK->next;
        }

        void* temp = nodeI->val;
        nodeI->val = nodeK->val;
        nodeK->val = temp;
    }

    jukebox->uiItems[UI_TRACK].cur = tracks->first;
}

static void rebuildUI_Modes(void)
{
    node_t* current      = jukebox->uiItems[UI_MODE].cur;
    bool hadSelection    = current != NULL;
    int64_t curSelection = 0;
    int64_t category     = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
    if (hadSelection)
    {
        curSelection = jukeboxListValueToIndex(current->val);
    }
    jukebox->uiItems[UI_MODE].cur = NULL;
    clear(jukebox->uiItems[UI_MODE].options);
    // UI_MODE includes modes depending on the UI_CATEGORY cur and whether the mode has music or sfx
    for (int64_t i = 0; i < ARRAY_SIZE(modes); i++)
    {
        if (str_all == categories[category] || (str_music == categories[category] && modes[i].hasMusic)
            || (str_sfx == categories[category] && modes[i].hasSfx))
        {
            push(jukebox->uiItems[UI_MODE].options, jukeboxIndexToListValue(i));
        }
    }
    push(jukebox->uiItems[UI_MODE].options, jukeboxIndexToListValue(ARRAY_SIZE(modes))); // represents "ALL" modes

    if (hadSelection)
    {
        node_t* curNode = jukebox->uiItems[UI_MODE].options->first;
        while (curNode)
        {
            if (curSelection == jukeboxListValueToIndex(curNode->val))
            {
                jukebox->uiItems[UI_MODE].cur = curNode;
                return;
            }
            curNode = curNode->next;
        }
    }
    jukebox->uiItems[UI_MODE].cur = jukebox->uiItems[UI_MODE].options->last;
}

static void rebuildUI_Tracks(void)
{
    node_t* current      = jukebox->uiItems[UI_TRACK].cur;
    bool hadSelection    = current != NULL;
    int64_t curSelection = 0;
    if (hadSelection)
    {
        curSelection = jukeboxListValueToIndex(current->val);
    }
    jukebox->uiItems[UI_TRACK].cur = NULL;
    clear(jukebox->uiItems[UI_TRACK].options);
    // UI_TRACK includes tracks depending on the UI_MODE cur and UI_CATEGORY cur and whether the track is music or sfx
    int64_t guid         = 0; // globally unique identifier for tracks
    int64_t selectedMode = jukeboxListValueToIndex(jukebox->uiItems[UI_MODE].cur->val);
    int64_t category     = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
    for (int i = 0; i < ARRAY_SIZE(modes); i++)
    {
        for (int j = 0; j < modes[i].numTracks; j++)
        {
            if ((ARRAY_SIZE(modes) == selectedMode || i == selectedMode)
                && (str_all == categories[category]
                    || (str_music == categories[category] && modes[i].hasMusic && jukeboxIsBgm(guid))
                    || (str_sfx == categories[category] && modes[i].hasSfx && !jukeboxIsBgm(guid))))
            {
                push(jukebox->uiItems[UI_TRACK].options, jukeboxIndexToListValue(guid));
            }
            guid++;
        }
    }

    if (hadSelection)
    {
        node_t* curNode = jukebox->uiItems[UI_TRACK].options->first;
        while (curNode)
        {
            if (curSelection == jukeboxListValueToIndex(curNode->val))
            {
                jukebox->uiItems[UI_TRACK].cur = curNode;
                return;
            }
            curNode = curNode->next;
        }
    }

    jukebox->uiItems[UI_TRACK].cur = jukebox->uiItems[UI_TRACK].options->first;
}

/**
 * @brief Button callback function
 *
 * @param evt The button event that occurred
 */
static void jukeboxButtonCallback(buttonEvt_t* evt)
{
    if (!evt->down)
    {
        return;
    }

    if (!jukebox->isPlaying)
    {
        // Top and bottom of menu wrap around
        if (PB_DOWN == evt->button)
        {
            if (jukebox->uiItems[UI_ITEM].cur->next)
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].cur->next;
            }
            else
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->first->next;
            }
        }
        if (PB_UP == evt->button)
        {
            if (!jukebox->uiItems[UI_ITEM].cur->prev
                || jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val) == UI_PLAYBACK)
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->last;
            }
            else
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].cur->prev;
            }
        }
        // Left and right on the current menu item also wraps around
        int64_t curItem = jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val);
        if (PB_LEFT == evt->button)
        {
            if (jukebox->uiItems[curItem].cur->prev)
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].cur->prev;
            }
            else
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].options->last;
            }
        }
        else if (PB_RIGHT == evt->button)
        {
            if (jukebox->uiItems[curItem].cur->next)
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].cur->next;
            }
            else
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].options->first;
            }
        }
        if ((PB_LEFT == evt->button || PB_RIGHT == evt->button))
        {
            if (curItem == UI_CATEGORY)
            {
                rebuildUI_Modes();
                rebuildUI_Tracks();
            }
            else if (curItem == UI_MODE)
            {
                rebuildUI_Tracks();
            }
        }
        if (PB_A == evt->button)
        {
            if (PLAYBACK_SHUFFLE == jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val))
            {
                FisherYatesShuffle();
            }
            jukeboxPlayCurrentTrack();
            jukebox->isPlaying = true;
        }
        if (PB_B == evt->button)
        {
            switchToSwadgeMode(&mainMenuMode);
            jukebox->isPlaying = false;
        }
    }
    else
    {
        if (PB_A == evt->button) // stop
        {
            globalMidiPlayerStop(true);
            jukebox->isPlaying = false;
        }
        if (PB_B == evt->button) // skip
        {
            globalMidiPlayerStop(true);
            jukeboxTrackDoneCb();
        }
    }
}

/**
 * @brief Get the track name for a given track guid
 *
 * @param guid Globally Unique Identifier of the track
 */
static const char* jukeboxGetTrackNameFromGuid(int64_t guid)
{
    int64_t trackIdx = guid;
    int mode         = 0;
    while (trackIdx >= modes[mode].numTracks)
    {
        trackIdx -= modes[mode].numTracks;
        mode++;
    }
    return modes[mode].tracks[trackIdx].name;
}

/**
 * @brief Get whether the track is BGM or SFX
 *
 * @param guid Globally Unique Identifier of the track
 */
static bool jukeboxIsBgm(int64_t guid)
{
    int64_t trackIdx = guid;
    int mode         = 0;
    while (trackIdx >= modes[mode].numTracks)
    {
        trackIdx -= modes[mode].numTracks;
        mode++;
    }
    if (modes[mode].hasMusic && !modes[mode].hasSfx)
    {
        return true;
    }
    if (!modes[mode].hasMusic && modes[mode].hasSfx)
    {
        return false;
    }
    return modes[mode].sfxStartIdx > trackIdx;
}

static int64_t jukeboxGetCurrentTrackGuid(void)
{
    return jukeboxListValueToIndex(jukebox->uiItems[UI_TRACK].cur->val);
}

static void jukeboxPlayCurrentTrack(void)
{
    int64_t guid = jukeboxGetCurrentTrackGuid();
    portableDanceNext(jukebox->portableDances);
    globalMidiPlayerPlaySongCb(&jukebox->midis[guid], jukeboxIsBgm(guid), jukeboxTrackDoneCb);
}

/**
 * @brief Update the display by drawing the current state of affairs
 *
 * @param elapsedUs The time since this was last called
 */
static void jukeboxMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        jukeboxButtonCallback(&evt);
        jukebox->buttonState = evt.state;
    }

    if (jukebox->isPlaying)
    {
        portableDanceMainLoop(jukebox->portableDances, elapsedUs);
    }

    // Plot background decorations (music notes)
    bool spawnDecoration = false;
    jukebox->usSinceLastDecoration += elapsedUs;

    if (jukebox->usSinceLastDecoration >= jukebox->usBetweenDecorations)
    {
        spawnDecoration = true;

        if (jukebox->isPlaying)
        {
            jukebox->usBetweenDecorations
                = MIN_DECORATION_DELAY_US_PLAYING
                  + (esp_random() % (MAX_DECORATION_DELAY_US_PLAYING - MIN_DECORATION_DELAY_US_PLAYING));
        }
        else
        {
            jukebox->usBetweenDecorations
                = MIN_DECORATION_DELAY_US_PAUSED
                  + (esp_random() % (MAX_DECORATION_DELAY_US_PAUSED - MIN_DECORATION_DELAY_US_PAUSED));
        }
    }

    for (uint8_t i = 0; i < MAX_DECORATIONS_ON_SCREEN; i++)
    {
        jukeboxDecoration_t* decoration = &jukebox->decorations[i];
        bool spawnedDecoration          = false;
        if (spawnDecoration && decoration->graphic == 0)
        {
            uint8_t index       = esp_random() % ARRAY_SIZE(noteGraphics);
            decoration->graphic = &jukebox->noteGraphics[index];
            decoration->x       = (int32_t)(esp_random() % TFT_WIDTH) - (decoration->graphic->w / 2);
            decoration->y       = TFT_HEIGHT - 1;
            decoration->rotateDeg
                = (int32_t)(esp_random() % (MAX_DECORATION_ROTATE_DEG * 2 + 1)) - MAX_DECORATION_ROTATE_DEG;

            if (jukeboxIsDecorationUpsideDownable(noteGraphics[index]) && (esp_random() % 4) == 0)
            {
                decoration->rotateDeg += 180;
            }

            if (decoration->rotateDeg < 0)
            {
                decoration->rotateDeg += 360;
            }

            if (jukebox->isPlaying)
            {
                decoration->speed
                    = MIN_DECORATION_SPEED_PLAYING
                      + (esp_random() % (MAX_DECORATION_SPEED_PLAYING - MIN_DECORATION_SPEED_PLAYING + 1));
            }
            else
            {
                decoration->speed = MIN_DECORATION_SPEED_PAUSED
                                    + (esp_random() % (MAX_DECORATION_SPEED_PAUSED - MIN_DECORATION_SPEED_PAUSED + 1));
            }
            jukebox->usSinceLastDecoration = 0;
            spawnDecoration                = false;
            spawnedDecoration              = true;
        }

        if (decoration->graphic != 0)
        {
            if (!spawnedDecoration)
            {
                decoration->y -= decoration->speed * (elapsedUs / 1000000.0);
            }

            drawWsg(decoration->graphic, decoration->x, round(decoration->y), false, false, decoration->rotateDeg);

            if (decoration->y < -decoration->graphic->h)
            {
                decoration->graphic   = 0;
                decoration->x         = 0;
                decoration->y         = 0;
                decoration->rotateDeg = 0;
                decoration->speed     = 0;
            }
        }
    }

    // Plot jukebox sprite
    int16_t spriteWidth = jukebox->jukeboxSprite.w;
    drawWsgSimple(&jukebox->jukeboxSprite, (TFT_WIDTH - spriteWidth) / 2,
                  TFT_HEIGHT - jukebox->jukeboxSprite.h - JUKEBOX_SPRITE_Y_OFFSET);

    // Draw the menu text
    char str[100];
    int64_t selectedItem     = jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val);
    int64_t selectedPlayback = jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val);
    int64_t selectedCategory = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
    int64_t selectedMode     = jukeboxListValueToIndex(jukebox->uiItems[UI_MODE].cur->val);
    snprintf(str, sizeof(str), "%s %s\n", str_playback, playbacks[selectedPlayback]);
    int16_t x        = CORNER_OFFSET;
    int16_t y        = CORNER_OFFSET;
    int16_t boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
    drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_PLAYBACK ? c555 : c444, str, &x, &y,
                             TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 25);
    if (selectedItem == UI_PLAYBACK)
    {
        drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                      (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
        drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                      (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
    }
    snprintf(str, sizeof(str), "%s %s\n", str_category, categories[selectedCategory]);
    x        = CORNER_OFFSET;
    y        = CORNER_OFFSET + 30;
    boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
    drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_CATEGORY ? c555 : c444, str, &x, &y,
                             TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 55);
    if (selectedItem == UI_CATEGORY)
    {
        drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                      (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
        drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                      (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
    }
    if (selectedMode == ARRAY_SIZE(modes))
    {
        snprintf(str, sizeof(str), "%s ALL\n", str_mode);
    }
    else
    {
        snprintf(str, sizeof(str), "%s %s\n", str_mode, modes[selectedMode].mode->modeName);
    }
    x        = CORNER_OFFSET;
    y        = CORNER_OFFSET + 60;
    boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
    drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_MODE ? c555 : c444, str, &x, &y,
                             TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 85);
    if (selectedItem == UI_MODE)
    {
        drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                      (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
        drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                      (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
    }
    snprintf(str, sizeof(str), "%s %s\n", str_track, jukeboxGetTrackNameFromGuid(jukeboxGetCurrentTrackGuid()));
    x        = CORNER_OFFSET;
    y        = CORNER_OFFSET + 90;
    boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 60);
    drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_TRACK ? c555 : c444, str, &x, &y,
                             TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 150);
    if (selectedItem == UI_TRACK)
    {
        drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                      (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, CORNER_OFFSET + 88);
        drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                      (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, CORNER_OFFSET + 88);
    }

    // Draw A text (play or stop)
    x = 210;
    y = 160;
    drawWsgSimple(&jukebox->buttonWsgs[4] + ((jukebox->buttonState & PB_A) != 0), x, y);
    x -= 35;
    y += 35;
    const char* btnText = jukebox->isPlaying ? str_stop : str_start;
    drawTextWordWrapCentered(&jukebox->radiostars, c555, btnText, &x, &y, x + 100, 240);

    // Draw B text (skip)
    x = 40;
    y = 160;
    drawWsgSimple(&jukebox->buttonWsgs[6] + ((jukebox->buttonState & PB_B) != 0), x, y);
    x -= 35;
    y += 35;
    btnText = jukebox->isPlaying ? str_skip : str_exit;
    drawTextWordWrapCentered(&jukebox->radiostars, c555, btnText, &x, &y, x + 100, 240);

#ifdef SW_VOL_CONTROL
    // Warn the user that the swadge is muted, if that's the case
    if (getBgmVolumeSetting() == getBgmVolumeSettingBounds()->min)
    {
        drawText(&jukebox->radiostars, c551, str_bgm_muted,
                 (TFT_WIDTH - textWidth(&jukebox->radiostars, str_bgm_muted)) / 2, TFT_HEIGHT / 2);
    }
    else if (getSfxVolumeSetting() == getSfxVolumeSettingBounds()->min)
    {
        drawText(&jukebox->radiostars, c551, str_sfx_muted,
                 (TFT_WIDTH - textWidth(&jukebox->radiostars, str_sfx_muted)) / 2, TFT_HEIGHT / 2);
    }
#endif
}

/**
 * @brief Draw a portion of the background when requested
 *
 * @param x The X offset to draw
 * @param y The Y offset to draw
 * @param w The width to draw
 * @param h The height to draw
 * @param up The current number of the update call
 * @param upNum The total number of update calls for this frame
 */
static void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    fillDisplayArea(x, y, x + w, y + h, c303);
}

/**
 * @brief Callback after a song is done playing. Handles looping
 */
static void jukeboxTrackDoneCb(void)
{
    jukeboxPlayback_t playback = (jukeboxPlayback_t)jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val);
    if (!jukebox->playingSilence && (PLAYBACK_AUTOPLAY == playback || PLAYBACK_SHUFFLE == playback))
    {
        jukebox->playingSilence = true;
        globalMidiPlayerPlaySongCb(&jukebox->silence, 0, jukeboxTrackDoneCb);
        return;
    }

    midiPlayerReset(globalMidiPlayerGet(MIDI_BGM));
    midiPlayerReset(globalMidiPlayerGet(MIDI_SFX));

    jukebox->playingSilence = false;

    switch (playback)
    {
        case PLAYBACK_ONCE:
        {
            jukebox->isPlaying = false;
            break;
        }
        case PLAYBACK_AUTOPLAY:
        {
            jukebox->uiItems[UI_TRACK].cur
                = getNextWraparound(jukebox->uiItems[UI_TRACK].options, jukebox->uiItems[UI_TRACK].cur);
            jukeboxPlayCurrentTrack();
            break;
        }
        case PLAYBACK_SHUFFLE:
        {
            if (jukebox->uiItems[UI_TRACK].cur->next)
            {
                jukebox->uiItems[UI_TRACK].cur = jukebox->uiItems[UI_TRACK].cur->next;
                jukeboxPlayCurrentTrack();
            }
            else
            {
                jukebox->isPlaying = false;
            }
            break;
        }
        case PLAYBACK_LOOP:
        {
            jukeboxPlayCurrentTrack();
            break;
        }
        case PLAYBACK_COUNT:
        default:
        {
            ESP_LOGE("jukebox", "Invalid playback option: %d", playback);
            jukebox->isPlaying = false;
            break;
        }
    }
}

/**
 * @brief Load all MIDIs referenced by the Modes
 *
 * @param categoryArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @return A 2D array of loaded MIDIs aligned to the Modes and their songs
 */
static midiFile_t* jukeboxLoadModes(const jukeboxMode_t* modeArray, uint8_t numModes)
{
    int guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        guid += modeArray[modeIdx].numTracks;
    }
    // Allocate an array of pointers, one for each category
    midiFile_t* loadedMidis = heap_caps_calloc(guid, sizeof(midiFile_t), MALLOC_CAP_SPIRAM);

    guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        for (int trackIdx = 0; trackIdx < modeArray[modeIdx].numTracks; trackIdx++)
        {
            // Load it
            loadMidiFile(modeArray[modeIdx].tracks[trackIdx].fIdx, &loadedMidis[guid], true);
            guid++;
        }
    }
    return loadedMidis;
}

/**
 * @brief Free all loaded MIDIs
 *
 * @param modeArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @param midis A 2D array of MIDIs to free
 */
static void jukeboxFreeModes(const jukeboxMode_t* modeArray, uint8_t numModes, midiFile_t* midis)
{
    int guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        for (int trackIdx = 0; trackIdx < modeArray[modeIdx].numTracks; trackIdx++)
        {
            unloadMidiFile(&midis[guid]);
            guid++;
        }
    }
    heap_caps_free(midis);
}

/**
 * @brief Return if a graphic can be rotated 180 degrees
 *
 * @param i The index of the graphic
 * @return true if it can be flipped, false if it can't
 */
static bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i)
{
    switch (i)
    {
        default:
        case F_CLEF_WSG:
        case TREBLE_CLEF_WSG:
        {
            return false;
        }
        case QUAVER_WSG:
        case DOUBLE_QUAVER_WSG:
        case HALF_NOTE_WSG:
        case TAILLESS_QUAVER_WSG:
        case TWO_TAIL_QUAVER_WSG:
        case WHOLE_NOTE_WSG:
        {
            return true;
        }
    }
}
