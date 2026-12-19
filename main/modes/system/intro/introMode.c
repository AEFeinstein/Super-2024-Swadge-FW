#include "introMode.h"
#include "fairyCollection.h"

#include <esp_log.h>
#include <inttypes.h>
#include <stdint.h>

#include "mainMenu.h"
#include "fs_font.h"
#include "fs_wsg.h"
#include "fs_json.h"
#include "swadge.h"
#include "macros.h"
#include "menu.h"
#include "font.h"
#include "shapes.h"
#include "wsg.h"
#include "nameList.h"
#include "swadgeClock.h"
#include "fairyDraw.h"

#include "embeddedOut.h"
#include "bunny.h"

// #define CUSTOM_INTRO_SOUND //this is for playing a sample at the start of tutorial mode; hot dog used this, pulse
// uses INTRO_MUSIC

#define INTRO_MUSIC // this is for playing a midi at the start of tutorial mode

static void introEnterMode(void);
static void introExitMode(void);
static void introMainLoop(int64_t elapsedUs);
static void introBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void introAudioCallback(uint16_t* samples, uint32_t sampleCnt);

#ifdef CUSTOM_INTRO_SOUND
static void introDacCallback(uint8_t* samples, int16_t len);
#endif

// static void introMenuCb(const char*, bool selected, uint32_t settingVal);
static void introTutorialCb(tutorialState_t* state, const tutorialStep_t* prev, const tutorialStep_t* next,
                            bool backtrack);
static bool introCheckQuickSettingsTrigger(const tutorialState_t* state, const tutorialTrigger_t* trigger);
static bool introCheckClockTrigger(const tutorialState_t* state, const tutorialTrigger_t* trigger);

static void introDrawSwadgeButtons(int64_t elapsedUs, int16_t x, int16_t y, buttonBit_t buttons);
#ifdef CONFIG_HARDWARE_FAIRY
static void introDrawLinearTouchpad(void);
#else
static vec_t getTouchScreenCoord(vec_t touchPoint);
static void introDrawSwadgeTouchpad(int64_t elapsedUs, vec_t touchPoint, list_t* touchHist);
#endif
static void introDrawSwadgeImu(int64_t elapsedUs);
static void introDrawSwadgeSpeaker(int64_t elapsedUs);
static void introSetSpeakerLeds(bool enabled, const tutorialStep_t* step);
static void introWriteSpeakerLeds(bool enabled, const tutorialStep_t* step);
static void introDrawSwadgeMicrophone(int64_t elapsedUs, uint16_t* fuzzed_bins, uint16_t maxValue);
static void introSwadgePass(int64_t elapsedUs);
static void introFairy(drawFairy_t* df, int64_t elapsedUs);
static void playIntro(int64_t elapsedUs);

#define ALL_BUTTONS  (PB_UP | PB_DOWN | PB_LEFT | PB_RIGHT | PB_A | PB_B | PB_START | PB_SELECT)
#define DPAD_BUTTONS (PB_UP | PB_DOWN | PB_LEFT | PB_RIGHT)

// #define ALL_TOUCH (TB_CENTER | TB_RIGHT | TB_UP | TB_LEFT | TB_DOWN)

static const char startTitle[] = "Welcome!";
// static const char holdLongerMessage[] = "Almost! Keep holding MENU for one second to exit.";
static const char endTitle[] = "Mission Complete!";
// static const char endDetail[] = "You are now Swadge Certified! Remember, with great power comes great
// responsibility.";

static const char dpadTitle[]     = "The D-Pad";
static const char aBtnTitle[]     = "A Button";
static const char bBtnTitle[]     = "B Button";
static const char mnuBtnTitle[]   = "Menu Button";
static const char quickmnuTitle[] = "Quick Settings";
static const char pauseBtnTitle[] = "Pause Button";
static const char clockTitle[]    = "Clock";
static const char spkTitle[]      = "Speaker";
static const char spkBlueLightDetail[]
    = "For the best experience, use audio jack under the blue light. Press A to continue.";
static const char micTitle[] = "Microphone";
#ifdef CONFIG_HARDWARE_FAIRY
static const char touchpadTitle[] = "Touchstrips";
#else
static const char touchpadTitle[] = "Touchpad";
#endif
static const char imuTitle[]  = "Tilt Controls";
static const char passTitle[] = "SwadgePass";
static const char sonaTitle[] = "Your fairy";
static const char exitTitle[] = "Mission Complete";

static const char* suffixes[] = {"\nIf you don't like it, you can adjust it in the next step. Leave the main menu "
                                 "idling to enter \"Light Dances\" mode to send and receive fairies.",
                                 "\nIf you don't like it, you can adjust it in the Fairy Creator Mode. Leave the main "
                                 "menu idling to enter \"Light Dances\" mode to send and receive fairies."};

/* clang-format off */
static const cnfsFileIdx_t introwsgs[] = {
    TRIHARD_ANIM_0001_WSG, TRIHARD_ANIM_0002_WSG, TRIHARD_ANIM_0003_WSG, TRIHARD_ANIM_0004_WSG, TRIHARD_ANIM_0005_WSG,
    TRIHARD_ANIM_0006_WSG, TRIHARD_ANIM_0007_WSG, TRIHARD_ANIM_0008_WSG, TRIHARD_ANIM_0009_WSG, TRIHARD_ANIM_0010_WSG,
    TRIHARD_ANIM_0011_WSG, TRIHARD_ANIM_0012_WSG, TRIHARD_ANIM_0013_WSG, TRIHARD_ANIM_0014_WSG, TRIHARD_ANIM_0015_WSG,
    TRIHARD_ANIM_0016_WSG, TRIHARD_ANIM_0017_WSG, TRIHARD_ANIM_0018_WSG, TRIHARD_ANIM_0019_WSG, TRIHARD_ANIM_0020_WSG,
    TRIHARD_ANIM_0021_WSG, TRIHARD_ANIM_0022_WSG, TRIHARD_ANIM_0023_WSG, TRIHARD_ANIM_0024_WSG, TRIHARD_ANIM_0025_WSG,
    TRIHARD_ANIM_0026_WSG, TRIHARD_ANIM_0027_WSG, TRIHARD_ANIM_0028_WSG, TRIHARD_ANIM_0029_WSG, TRIHARD_ANIM_0030_WSG,
    TRIHARD_ANIM_0031_WSG, TRIHARD_ANIM_0032_WSG, TRIHARD_ANIM_0033_WSG, TRIHARD_ANIM_0034_WSG, TRIHARD_ANIM_0035_WSG,
    TRIHARD_ANIM_0036_WSG, TRIHARD_ANIM_0037_WSG, TRIHARD_ANIM_0038_WSG, TRIHARD_ANIM_0039_WSG, TRIHARD_ANIM_0040_WSG,
    SWADGE_MAGFEST_WSG,    ZORLDO_MENU_EWI_WSG,
    SPARKLE_0_WSG, SPARKLE_1_WSG, SPARKLE_2_WSG, SPARKLE_3_WSG, SPARKLE_4_WSG,
};
/* clang-format on */

// the positions for sparkles on the letters M E M E S
static const vec_t sparkles[] = {
    {85, 66}, {198, 130}, {41, 98}, {192, 102}, {218, 130},
};

static const tutorialStep_t buttonsSteps[] = {
    {
        .trigger = {
            .type = BUTTON_PRESS_ANY,
            .buttons = ALL_BUTTONS,
        },
        .title = startTitle,
        .detail = "Press any button to continue",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS_ALL,
            .buttons = DPAD_BUTTONS,
        },
        .title = dpadTitle,
        .detail = "The four buttons on the left side of the Swadge are the D-Pad. Try them all out!", 
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = aBtnTitle,
        .detail = "The A Button is used to select, or trigger an action. Tap it!",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_B,
        },
        .title = bBtnTitle,
        .detail = "The B Button is used to go back, or trigger a second action. Back it up!",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_START,
        },
        .title = pauseBtnTitle,
        .detail = "The Pause button is mode-specific, but usually pauses a game. Tap it!",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = clockTitle,
        .detail = "New in 2027, the swadge has a clock! Set the time on the next screen. Press A to continue.",
    },
    {
        .trigger = {
            .type = CUSTOM_TRIGGER,
            .custom.checkFn = introCheckClockTrigger,
        },
        .title = clockTitle,
        .detail = "Set the time by pressing A, adjust fields with D-Pad, then press A to save.",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = clockTitle,
        .detail = "Once the clock drifts you can always set it again later. Press A to continue.",
    },
#ifdef CONFIG_HARDWARE_FAIRY
    {
        .trigger = {
            .type = TOUCH_PONG,
            .intData = -1,
        },
        .title = touchpadTitle,
        .detail = "Use the touchstrips to hit the puck 3 times! Fingers on the back of the touch zones may create false inputs."
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = touchpadTitle,
        .detail = "A real Gordie Howe hat trick! Press A to continue."
    },
#else
    {
        .trigger = {
            .type = TOUCH_SPIN,
            .intData = -1,
        },
        .title = touchpadTitle,
        .detail = "The joystick is a touchpad! Try it by spinning your finger around it clockwise."
    },
    {
        .trigger = {
            .type = TOUCH_SPIN,
            .intData = 1,
        },
        .title = touchpadTitle,
        .detail = "OK, now spin your finger around it counter-clockwise."
    },
#endif
    {
        .trigger = {
            .type = IMU_ORIENT,
            .orientation = {0, 0, 245},
        },
        .title = imuTitle,
        .detail = "The Swadge is tilt-sensitive. Try looking at the bunny top-down by putting the Swadge face up on a flat surface.",
    },
    {
        .trigger = {
            .type = IMU_ORIENT,
            .orientation = {0, 0, -245},
        },
        .title = imuTitle,
        .detail = "Now try looking at the bunny from the bottom. You may need to hold the Swadge over your head.",
    },
    {
        .trigger = {
            .type = MIC_LOUD,
        },
        .title = micTitle,
        .detail = "The metal dot to the left of the screen is a microphone. Give a roar (or blow on it) to continue."
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = spkTitle,
        .detail = "The Swadge has a speaker and audio jack! The volume dial is behind the yellow lights. Press A to continue."
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_A,
        },
        .title = spkTitle,
        .detail = spkBlueLightDetail
    },
    {
        .trigger = {
            .type = BUTTON_PRESS,
            .buttons = PB_SELECT,
        },
        .title = mnuBtnTitle,
        .detail = "The Menu button is special! A short press opens up the Quick Settings menu.",
    },
    {
        .trigger = {
            .type = BUTTON_RELEASE,
            .buttons = PB_SELECT,
        },
        .backtrack = {
            .type = TIME_PASSED,
            .intData = EXIT_TIME_US,
        },
        .backtrackSteps = 1,
        .backtrackMessage = "That's too long! Try again!",
        .title = mnuBtnTitle,
        .detail = "Now let go!",
    },
    {
        .trigger = {
            .type = CUSTOM_TRIGGER,
            .custom.checkFn = introCheckQuickSettingsTrigger,
        },
        .title = quickmnuTitle,
        .detail = "It's in most modes except Main Menu & Gamepad. Press Menu again to close.",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS_ANY,
            .buttons = PB_A,
            
        },
        .title = passTitle,
        .detail = "\"Light Dances\" mode is when the screen is off and LED lights are animated. It consumes very little power.",
    },
    {
        .trigger = {
            .type = BUTTON_PRESS_ANY,
            .buttons = PB_B, 
                    },
        .title = sonaTitle,
        .detail = "This is a fairy! You can make yours in the Fairy Creator Mode. Press B to continue.",
    },
    {

        .trigger = {
            .type = TIME_PASSED,
            
            .intData = EXIT_TIME_US / 3,
        },
        .backtrack = {
            .type = NO_TRIGGER,
            
        },
        .backtrackSteps = 1,
        .title = exitTitle,
        .detail = "Exiting in 3...",
    },
    {
        .trigger = {
            .type = TIME_PASSED,
            .intData = EXIT_TIME_US / 3,
        },
        .backtrack = {
            .type = NO_TRIGGER,
            
        },
        .backtrackSteps = 2,
        
        .title = exitTitle,
        .detail = "Exiting in 2...",
    },
    {
        .trigger = {
            .type = TIME_PASSED,
            .intData = EXIT_TIME_US / 3,
        },
        .backtrack = {
            .type = NO_TRIGGER,
           
        },
        .backtrackSteps = 3,

        .title = exitTitle,
        .detail = "Exiting...",
    },
    {
        .trigger = {
            .type = NO_TRIGGER
        },
        .title = endTitle,
        .detail = "Exiting...",
    },
};

static const char introName[] = "Tutorial";

const trophyData_t tutorialTrophies[] = {
    {
        .title       = "Hello World",
        .description = "Welcome to the Swadge!",
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .image       = NO_IMAGE_SET,
    },
    {
        .title       = "Do a Flip",
        .description = "Flip your Swadge upside down",
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .image       = NO_IMAGE_SET,
    },
    {
        .title       = "The Bare Minimum",
        .description = "Complete Tutorial Mode",
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .image       = NO_IMAGE_SET,
    },
};

// Individual mode settings
const trophySettings_t tutorialTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 3,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = introName,
};

// This is passed to the swadgeMode_t
const trophyDataList_t trophyTutorialData = {
    .settings = &tutorialTrophySettings,
    .list     = tutorialTrophies,
    .length   = ARRAY_SIZE(tutorialTrophies),
};

swadgeMode_t introMode = {
    .modeName                 = introName,
    .wifiMode                 = ESP_NOW, // changed this to generate username
    .overrideUsb              = false,
    .usesAccelerometer        = true,
    .usesThermometer          = false,
    .overrideSelectBtn        = true,
    .fnEnterMode              = introEnterMode,
    .fnExitMode               = introExitMode,
    .fnMainLoop               = introMainLoop,
    .fnAudioCallback          = introAudioCallback,
    .fnBackgroundDrawCallback = introBackgroundDrawCallback,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
    .trophyData               = &trophyTutorialData,
#ifdef CUSTOM_INTRO_SOUND
    .fnDacCb = introDacCallback,
#else
    .fnDacCb = NULL,
#endif

};

#ifdef CUSTOM_INTRO_SOUND
typedef struct
{
    const uint8_t* sample;
    size_t sampleCount;

    // Number of times each sample in the file needs to be played to match the audio sample rate
    uint8_t factor;

    // Number of audio samples played
    size_t progress;
} audioSamplePlayer_t;

bool playSample(audioSamplePlayer_t* player, uint8_t* samples, int16_t len);
#endif

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t rot;

    bool flipLR;
    bool flipUD;

    wsg_t* icon;
    bool visible;
} iconPos_t;

typedef enum
{
    DRAW_BUTTONS,
    DRAW_TOUCHPAD,
    DRAW_IMU,
    DRAW_SPK,
    DRAW_MIC,
    SWADGE_PASS,
    PROFILE,
    SONA,
    END,
    MAGCOM,
} introDrawMode_t;

typedef struct
{
    font_t smallFont;
    font_t bigFont;
    font_t logoFont;
    font_t logoFontOutline;

    // Holds all the internal tutorial state
    tutorialState_t tut;

    struct
    {
        struct
        {
            wsg_t a;
            wsg_t b;
            wsg_t menu;
            wsg_t pause;
            wsg_t up;
        } button;

        // struct
        // {
        //     wsg_t base;
        //     wsg_t joystick;
        //     wsg_t spin;
        // } touch;

        wsg_t speaker;
        wsg_t touchGem;
        wsg_t swadge;
        wsg_t rink;
        wsg_t paddle;
        wsg_t sona;
    } icon;

    buttonBit_t buttons;
    vec_t touch;
    list_t touchHist;
    int32_t angle;
    int32_t angleTimer;

    iconPos_t buttonIcons[8];
    int16_t swadgeViewWidth;
    int16_t swadgeViewHeight;

    bool quickSettingsOpened;

#ifdef CUSTOM_INTRO_SOUND
    bool playingSound;
    bool introComplete;
    audioSamplePlayer_t samplePlayer;
#endif

    menu_t* bgMenu;
    menuZorldoRenderer_t* renderer;
    introDrawMode_t drawMode;

    // Microphone test
    dft32_data dd;
    embeddedNf_data end;
    embeddedOut_data eod;
    uint8_t samplesProcessed;
    uint16_t maxValue;

    // Speaker test
    midiFile_t song;

    // animation intro
    midiFile_t intro_song;
    int animateidx;
    int64_t animatetimer;
    wsg_t* introimgs;
    int8_t sparkleIdx;   // which of the 5 sparkle positions is being rendered. -1 for none.
    int8_t sparkleFrame; // the current sparkle frame being rendered. Increment sparkleIdx when it exceeds 4.

    // Fairy
    savedProfile_t fsp;
    drawFairy_t df;

} introVars_t;

static introVars_t* iv;

static const char TAG[] = "TUT";

/**
 * This function is called when this mode is started. It should initialize
 * variables and start the mode.
 */
static void introEnterMode(void)
{
    iv = heap_caps_calloc(1, sizeof(introVars_t), MALLOC_CAP_8BIT);

    loadFont(IBM_VGA_8_FONT, &iv->smallFont, true);
    loadFont(RIGHTEOUS_150_FONT, &iv->bigFont, true);
    loadFont(RETRO_LOGO_FONT, &iv->logoFont, true);
    makeOutlineFont(&iv->logoFont, &iv->logoFontOutline, true);

#ifdef CUSTOM_INTRO_SOUND
    iv->samplePlayer.sample = cnfsGetFile(INTROJINGLE_MID, &iv->samplePlayer.sampleCount);
    iv->samplePlayer.factor = 2;
#endif

    loadWsg(BUTTON_A_WSG, &iv->icon.button.a, true);
    loadWsg(BUTTON_B_WSG, &iv->icon.button.b, true);
    loadWsg(BUTTON_MENU_WSG, &iv->icon.button.menu, true);
    loadWsg(BUTTON_PAUSE_WSG, &iv->icon.button.pause, true);
    loadWsg(BUTTON_UP_WSG, &iv->icon.button.up, true);

    loadWsg(SPK_WSG, &iv->icon.speaker, true);
    loadWsg(TOUCH_GEM_WSG, &iv->icon.touchGem, true);
    loadWsg(FAIRY_SWADGE_CHOPPED_WSG, &iv->icon.swadge, true);
    loadWsg(SWADGE_RINK_WSG, &iv->icon.rink, true);
    loadWsg(PADDLE_WSG, &iv->icon.paddle, true);
    loadWsg(PINKIE_WSG, &iv->icon.sona, true);

    iv->bgMenu   = initMenu(startTitle, NULL);
    iv->renderer = initMenuZorldoRenderer(NULL, NULL);

    // up
    iv->buttonIcons[0].icon    = &iv->icon.button.up;
    iv->buttonIcons[0].visible = true;
    iv->buttonIcons[0].x       = 51;
    iv->buttonIcons[0].y       = 2;

    // down
    iv->buttonIcons[1].icon    = &iv->icon.button.up;
    iv->buttonIcons[1].flipUD  = true;
    iv->buttonIcons[1].visible = true;
    iv->buttonIcons[1].x       = 51;
    iv->buttonIcons[1].y       = 22;

    // left
    iv->buttonIcons[2].icon    = &iv->icon.button.up;
    iv->buttonIcons[2].rot     = 270;
    iv->buttonIcons[2].visible = true;
    iv->buttonIcons[2].x       = 41;
    iv->buttonIcons[2].y       = 12;

    // right
    iv->buttonIcons[3].icon    = &iv->icon.button.up;
    iv->buttonIcons[3].rot     = 90;
    iv->buttonIcons[3].visible = true;
    iv->buttonIcons[3].x       = 61;
    iv->buttonIcons[3].y       = 12;

    // a
    iv->buttonIcons[4].icon    = &iv->icon.button.a;
    iv->buttonIcons[4].visible = true;
    iv->buttonIcons[4].x       = 184;
    iv->buttonIcons[4].y       = 10;

    // b
    iv->buttonIcons[5].icon    = &iv->icon.button.b;
    iv->buttonIcons[5].visible = true;
    iv->buttonIcons[5].x       = 164;
    iv->buttonIcons[5].y       = 16;

    // start (pause)
    iv->buttonIcons[6].icon    = &iv->icon.button.pause;
    iv->buttonIcons[6].visible = true;
    iv->buttonIcons[6].x       = 28;
    iv->buttonIcons[6].y       = 100;

    // select (menu)
    iv->buttonIcons[7].icon    = &iv->icon.button.menu;
    iv->buttonIcons[7].visible = true;
    iv->buttonIcons[7].x       = 38;
    iv->buttonIcons[7].y       = 110;

    iv->swadgeViewWidth  = iv->icon.swadge.w * 1;
    iv->swadgeViewHeight = iv->icon.swadge.w * 1;

    tutorialSetup(&iv->tut, introTutorialCb, buttonsSteps, ARRAY_SIZE(buttonsSteps), iv);
    if (!initClockTutorialHandoff())
    {
        ESP_LOGE(TAG, "Failed to initialize clock tutorial handoff in NVS");
    }

    int32_t clockTutorialStepIndex;
    if (getClockTutorialStepIndex(&clockTutorialStepIndex))
    {
        if (clockTutorialStepIndex < 0 || (size_t)clockTutorialStepIndex >= ARRAY_SIZE(buttonsSteps))
        {
            ESP_LOGE(TAG, "Invalid clock tutorial step index in NVS: %" PRId32, clockTutorialStepIndex);
            if (!endClockTutorial())
            {
                ESP_LOGE(TAG, "Failed to clear invalid clock tutorial handoff from NVS");
            }
        }
        else
        {
            iv->tut.curStep  = &buttonsSteps[clockTutorialStepIndex];
            iv->animateidx   = 130;
            iv->animatetimer = 0;
        }
    }

#ifdef CUSTOM_INTRO_SOUND
    iv->playingSound  = true;
    iv->introComplete = false;
    switchToSpeaker();
#endif

#ifdef INTRO_MUSIC
    switchToSpeaker();
    loadMidiFile(INTROJINGLE_MID, &iv->intro_song, true);
    midiPlayer_t* player = globalMidiPlayerGet(MIDI_BGM);
    midiGmOn(player);
    globalMidiPlayerPlaySong(&iv->intro_song, MIDI_BGM);

    iv->introimgs = heap_caps_calloc(sizeof(wsg_t), ARRAY_SIZE(introwsgs), MALLOC_CAP_8BIT);
    for (int i = 0; i < ARRAY_SIZE(introwsgs); i++)
    {
        loadWsg(introwsgs[i], &iv->introimgs[i], true);
    }
#endif

    // Load the test MIDI file
    loadMidiFile(TQM_ADVENTURE_AWAITS_MID, &iv->song, true);

    // Init CC
    InitColorChord(&iv->end, &iv->dd);
    iv->maxValue = 1;

    // Fairy
    iv->df.fsp = &iv->fsp;
    fcGenerateRandomFairy(&iv->df);
}

/**
 * This function is called when the mode is exited. It should free any allocated memory.
 */
static void introExitMode(void)
{
    if (iv->tut.curStep != NULL && spkTitle == iv->tut.curStep->title)
    {
        introSetSpeakerLeds(false, iv->tut.curStep);
    }

    clear(&iv->touchHist);

    deinitMenuZorldoRenderer(iv->renderer);
    deinitMenu(iv->bgMenu);

    freeFont(&iv->smallFont);
    freeFont(&iv->bigFont);
    freeFont(&iv->logoFont);
    freeFont(&iv->logoFontOutline);

    fcFreeFairyImgs(&iv->df);

    freeWsg(&iv->icon.button.a);
    freeWsg(&iv->icon.button.b);
    freeWsg(&iv->icon.button.menu);
    freeWsg(&iv->icon.button.pause);
    freeWsg(&iv->icon.button.up);
    freeWsg(&iv->icon.speaker);
    freeWsg(&iv->icon.touchGem);
    freeWsg(&iv->icon.swadge);
    freeWsg(&iv->icon.rink);
    freeWsg(&iv->icon.paddle);
    freeWsg(&iv->icon.sona);

    unloadMidiFile(&iv->song);

#ifdef INTRO_MUSIC

    unloadMidiFile(&iv->intro_song);
    for (int i = 0; i < ARRAY_SIZE(introwsgs); i++)
    {
        freeWsg(&iv->introimgs[i]);
    }
#endif

    heap_caps_free(iv);
}

/**
 * This function is called from the main loop. It's pretty quick, but the
 * timing may be inconsistent.
 *
 * @param elapsedUs The time elapsed since the last time this function was called. Use this value to determine when
 * it's time to do things
 */
static void introMainLoop(int64_t elapsedUs)
{
#ifdef INTRO_MUSIC
    if (iv->animateidx < 130)
    {
        playIntro(elapsedUs);
        return;
    }
#endif

#ifdef CUSTOM_INTRO_SOUND
    if (iv->playingSound || !iv->introComplete)
    {
        const paletteColor_t bgLineColors[] = {c444, c555};
        const paletteColor_t outlineCol     = c025;
        const paletteColor_t textCol        = c025;

        for (int i = 0; i < TFT_WIDTH; i++)
        {
            drawLineFast(i, 0, i, TFT_HEIGHT, bgLineColors[i % 2]);
        }

        static int32_t timer = 0;

        const char mag[]  = "MA";
        const char fest[] = "GFest";

        const char sub[]  = "Sw";
        const char sub2[] = "adge";

        int16_t magW   = textWidth(&iv->logoFont, mag);
        int16_t festW  = textWidth(&iv->logoFont, fest);
        int16_t kernAG = -3;

        int16_t titleWidth = magW + 1 + festW + kernAG;
        int16_t titleX     = (TFT_WIDTH - titleWidth) / 2;
        int16_t titleY     = (TFT_HEIGHT - iv->bigFont.height - iv->smallFont.height - 6) / 2;

        int16_t magX  = titleX;
        int16_t festX = magX + magW + 1 + kernAG;

        int16_t subOneWidth = textWidth(&iv->logoFont, sub);
        int16_t kernWA      = -8;
        int16_t subWidth    = textWidth(&iv->logoFont, sub) + textWidth(&iv->logoFont, sub2) + kernWA + 1;
        int16_t subX        = (TFT_WIDTH - subWidth) / 2;
        int16_t subY        = titleY + iv->bigFont.height + 5;

        // #define STRIPE_TEXT

    #ifdef STRIPE_TEXT
        paletteColor_t colors[] = {c003, c003, c034, c003, c003, c003, c034, c003};
        int magColOffset        = ((timer % 400000) / 100000);
        int festColOffset       = (magColOffset + (3 - magW % 4)) % 4;
        drawTextMulticolored(&iv->logoFont, mag, magX, titleY, colors + magColOffset, 4, magW);
        drawTextMulticolored(&iv->logoFont, fest, festX, titleY, colors + festColOffset, 4, festW);
    #else
        drawText(&iv->logoFont, textCol, mag, magX, titleY);
        drawText(&iv->logoFont, textCol, fest, festX, titleY);
    #endif
        drawText(&iv->logoFontOutline, outlineCol, mag, magX, titleY);
        drawText(&iv->logoFontOutline, outlineCol, fest, festX, titleY);

    #ifdef STRIPE_TEXT
        int swColOffset   = 3 - ((timer % 600000) / 150000);
        int adgeColOffset = (swColOffset + (3 - (subOneWidth + kernWA) % 4)) % 4;
        drawTextMulticolored(&iv->logoFont, sub, subX, subY, colors + swColOffset, 4, subOneWidth);
        drawTextMulticolored(&iv->logoFont, sub2, subX + subOneWidth + kernWA, subY, colors + adgeColOffset, 4,
                             subTwoWidth);
    #else
        drawText(&iv->logoFont, textCol, sub, subX, subY);
        drawText(&iv->logoFont, textCol, sub2, subX + subOneWidth + kernWA, subY);
    #endif
        drawText(&iv->logoFontOutline, outlineCol, sub, subX, subY);
        drawText(&iv->logoFontOutline, outlineCol, sub2, subX + subOneWidth + kernWA, subY);

        timer += elapsedUs;

        // Return early -- Don't do the rest of the stuff yet
        if (iv->playingSound)
        {
            return;
        }
        else
        {
            static int postTimerStart = 0;
            if (postTimerStart == 0)
            {
                postTimerStart = timer;
            }

            // Wait 2 seconds after sound ending before continuing
            if ((timer - postTimerStart) >= 2000000)
            {
                iv->introComplete = true;
            }
            else
            {
                return;
            }
        }
    }
#endif

    trophyUpdate(&tutorialTrophies[0], 1, 1);

    // Process button events
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
#ifdef CUSTOM_INTRO_SOUND
        if (!iv->introComplete)
        {
            iv->introComplete = true;
            break;
        }
#endif
        iv->buttons = evt.state;

        tutorialOnButton(&iv->tut, &evt);
    }

#ifdef CUSTOM_INTRO_SOUND
    if (!iv->introComplete)
    {
        return;
    }
#endif

#ifdef CONFIG_HARDWARE_FAIRY
    getTouchLinear(iv->tut.linearTouchState, ARRAY_SIZE(iv->tut.linearTouchState));
    tutorialOnLinearTouch(elapsedUs, &iv->tut, &iv->angleTimer, iv->tut.linearTouchState);
    // if(touchState[0].touched || touchState[1].touched)
#else
    int32_t phi, r, intensity;
    if (getTouchJoystick(&phi, &r, &intensity))
    {
        getTouchCartesian(phi, r, &iv->touch.x, &iv->touch.y);
        tutorialOnTouch(&iv->tut, phi, r, intensity);

        // Save this point to draw a trail
        vec_t screenTouch = getTouchScreenCoord(iv->touch);
        intptr_t tPoint   = ((screenTouch.x & 0xFFFF) << 16) | (screenTouch.y & 0xFFFF);
        push(&iv->touchHist, (void*)tPoint);
    }
    else
    {
        iv->touch.x = 0;
        iv->touch.y = 0;
        tutorialOnTouch(&iv->tut, 0, 0, 0);
        clear(&iv->touchHist);
    }
#endif

    // Get the current acceleration
    int16_t a_x;
    int16_t a_y;
    int16_t a_z;
    if (ESP_OK != accelGetOrientVec(&a_x, &a_y, &a_z))
    {
        a_x = 0;
        a_y = 0;
        a_z = 0;
    }
    // Values are roughly -256 to 256
    tutorialOnMotion(&iv->tut, a_x, a_y, a_z);

    // Find the overall sound energy
    int32_t energy = 0;
    for (uint16_t i = 0; i < FIX_BINS; i++)
    {
        // Find the max value
        if (iv->end.fuzzed_bins[i] > iv->maxValue)
        {
            iv->maxValue = iv->end.fuzzed_bins[i];
        }
        energy += iv->end.fuzzed_bins[i];
    }
    tutorialOnSound(&iv->tut, energy);

    tutorialCheckTriggers(&iv->tut);

    // Fill the display area with a dark cyan

    const char* title  = iv->tut.curStep->title;
    const char* detail = iv->tut.curStep->detail;

    if (iv->tut.tempMessage && (!iv->tut.tempMessageExpiry || iv->tut.tempMessageExpiry > esp_timer_get_time()))
    {
        detail = iv->tut.tempMessage;
    }

    int16_t titleY    = 20;
    iv->bgMenu->title = title;
    drawMenuZorldo(iv->bgMenu, iv->renderer, elapsedUs);

    int16_t detailYmin = TFT_HEIGHT - 67;
    int16_t detailYmax = TFT_HEIGHT - 20;
    int16_t detailX    = 25;

    uint16_t detailH = textWordWrapHeight(&iv->smallFont, detail, TFT_WIDTH - 60, detailYmax - detailYmin);
    int16_t detailY  = ((detailYmax + detailYmin) >> 1) - (detailH >> 1);

    switch (iv->drawMode)
    {
        default:
        case DRAW_BUTTONS:
        {
            int16_t viewX = ((TFT_WIDTH - iv->swadgeViewWidth) / 2);
            int16_t viewY = titleY + iv->logoFont.height - 5;
            introDrawSwadgeButtons(elapsedUs, viewX, viewY, iv->buttons);
            break;
        }
        case DRAW_TOUCHPAD:
        {
#ifdef CONFIG_HARDWARE_FAIRY
            introDrawLinearTouchpad();
#else
            introDrawSwadgeTouchpad(elapsedUs, iv->touch, &iv->touchHist);
#endif
            break;
        }
        case DRAW_IMU:
        {
            introDrawSwadgeImu(elapsedUs);
            break;
        }
        case DRAW_SPK:
        {
            introDrawSwadgeSpeaker(elapsedUs);
            introWriteSpeakerLeds(true, iv->tut.curStep);
            break;
        }
        case DRAW_MIC:
        {
            introDrawSwadgeMicrophone(elapsedUs, iv->end.fuzzed_bins, iv->maxValue);
            break;
        }
        case SWADGE_PASS:
        {
            introSwadgePass(elapsedUs);
            break;
        }
        case SONA:
        {
            introFairy(&iv->df, elapsedUs);
            break;
        }
        case END:
        {
            if (getTutorialCompletedSetting() == 0)
            {
                trophyUpdate(&tutorialTrophies[2], 1, 1);
                setTutorialCompletedSetting(1);
                switchToSwadgeMode(&fairyCollectionMode);
            }
            else
            {
                switchToSwadgeMode(&mainMenuMode);
            }

            break;
        }
        case MAGCOM:
        {
            playIntro(elapsedUs);
            break;
        }
    }

    const char* remaining
        = drawTextWordWrap(&iv->smallFont, c555, detail, &detailX, &detailY, TFT_WIDTH - 25, detailYmax);
    if (NULL != remaining)
    {
        ESP_LOGI(TAG, "Remaining text: ...%s", remaining);
        // TODO handle remaining text sensibly
    }
}

/**
 * @brief TODO
 *
 * @param samples
 * @param sampleCnt
 */
void introAudioCallback(uint16_t* samples, uint32_t sampleCnt)
{
    // For each sample
    for (uint32_t idx = 0; idx < sampleCnt; idx++)
    {
        // Push to test
        PushSample32(&iv->dd, samples[idx]);

        // If 128 samples have been pushed
        iv->samplesProcessed++;
        if (iv->samplesProcessed >= 128)
        {
            // Update LEDs
            iv->samplesProcessed = 0;
            HandleFrameInfo(&iv->end, &iv->dd);
        }
    }
}

/**
 * @brief TODO
 *
 * @param x
 * @param y
 * @param w
 * @param h
 * @param up
 * @param upNum
 */
static void introBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    accelIntegrate();
}

#ifdef CUSTOM_INTRO_SOUND
bool playSample(audioSamplePlayer_t* player, uint16_t* samples, int16_t len)
{
    for (int i = 0; i < len; i++)
    {
        if (player->progress >= player->sampleCount * player->factor)
        {
            // Set all to silence
            for (int n = 0; n < len; n++)
            {
                samples[i] = INT16_MIN;
            }
            return false;
        }
        else
        {
            samples[i] = player->sample[player->progress / player->factor] << 8;
            player->progress++;
        }
    }
    return player->progress < player->sampleCount * player->factor;
}

static void introDacCallback(uint16_t* samples, int16_t len)
{
    if (iv->playingSound && iv->samplePlayer.sample)
    {
        iv->playingSound = playSample(&iv->samplePlayer, samples, len);
        if (!iv->playingSound)
        {
            ESP_LOGI(TAG, "Finished playing sample");
        }
    }
    else
    {
        globalMidiPlayerFillBuffer(samples, len);
    }
}
#endif

static void introTutorialCb(tutorialState_t* state, const tutorialStep_t* prev, const tutorialStep_t* next,
                            bool backtrack)
{
    ESP_LOGI(TAG, "'%s' Triggered!", prev->title);
    ESP_LOGI(TAG, "Onto '%s'", next->title);

    if (prev != NULL && prev->trigger.type == CUSTOM_TRIGGER && prev->trigger.custom.checkFn == introCheckClockTrigger)
    {
        if (!endClockTutorial())
        {
            ESP_LOGE(TAG, "Failed to clear clock tutorial handoff from NVS");
        }
    }

    if (next != NULL && next->trigger.type == CUSTOM_TRIGGER && next->trigger.custom.checkFn == introCheckClockTrigger)
    {
        int32_t stepIndex = next - buttonsSteps;
        if (!beginClockTutorial(stepIndex))
        {
            ESP_LOGE(TAG, "Failed to save clock tutorial handoff in NVS");
            state->curStep = prev;
            return;
        }

        switchToSwadgeMode(&clockMode);
        return;
    }

    if (next != NULL && spkTitle == next->title)
    {
        introSetSpeakerLeds(true, next);
    }
    else if (prev != NULL && spkTitle == prev->title)
    {
        introSetSpeakerLeds(false, prev);
    }

    // Switch peripherals
    if (spkTitle == next->title)
    {
        if (DRAW_SPK != iv->drawMode)
        {
            switchToSpeaker();

            // Set and play the song
            midiPlayer_t* player = globalMidiPlayerGet(MIDI_BGM);
            midiGmOn(player);
            midiSetFile(player, &iv->song);
            player->loop = true;
            midiPause(player, false);

            iv->drawMode = DRAW_SPK;
        }
        else
        {
            state->lastButton     = 0;
            state->lastButtonDown = 0;
            state->curButtons     = 0;
            state->allButtons     = 0;
        }
    }
    else if (micTitle == next->title)
    {
        trophyUpdate(&tutorialTrophies[1], 1, 1);
        switchToMicrophone();
        iv->drawMode = DRAW_MIC;
    }
    else if (touchpadTitle == next->title)
    {
        globalMidiPlayerPauseAll();
        iv->drawMode = DRAW_TOUCHPAD;
        // Reset touch history and spin state
        clear(&iv->touchHist);
        memset(&iv->tut.spinState, 0, sizeof(touchSpinState_t));
    }
    else if (imuTitle == next->title)
    {
        globalMidiPlayerPauseAll();
        iv->drawMode = DRAW_IMU;
    }
    else if (passTitle == next->title)
    {
        iv->drawMode = SWADGE_PASS;
    }
    else if (sonaTitle == next->title)
    {
        iv->drawMode = SONA;
    }
    else if (exitTitle == next->title)
    {
        iv->drawMode = SONA;
        trophyUpdate(&tutorialTrophies[2], 1, 1);
    }
    else if (endTitle == next->title)
    {
        iv->drawMode = END;
    }
    else
    {
        globalMidiPlayerPauseAll();

        iv->drawMode = DRAW_BUTTONS;
    }

    // TODO maybe don't hardcode this
    int offset = 15;
    if (next == (buttonsSteps + offset))
    {
        setDacShutdown(true);
    }
    else if (next == (buttonsSteps + offset + 2))
    {
        ESP_LOGI(TAG, "Oh it's the one we want: %s", next->title);
        iv->quickSettingsOpened = true;
        openQuickSettings();
    }
    else if (next == (buttonsSteps + offset + 2))
    {
        iv->quickSettingsOpened = false;
    }
    else if (next != NULL && next->trigger.type == NO_TRIGGER)
    {
        ESP_LOGI(TAG, "Last trigger entered!");
    }
}

static bool introCheckQuickSettingsTrigger(const tutorialState_t* state, const tutorialTrigger_t* trigger)
{
    return iv->quickSettingsOpened;
}

static bool introCheckClockTrigger(const tutorialState_t* state, const tutorialTrigger_t* trigger)
{
    return clockTutorialIsComplete();
}

static void introSetSpeakerLeds(bool enabled, const tutorialStep_t* step)
{
    setZorldoLedsOn(iv->renderer, !enabled);
    introWriteSpeakerLeds(enabled, step);
}

static void introWriteSpeakerLeds(bool enabled, const tutorialStep_t* step)
{
    led_t leds[CONFIG_NUM_LEDS] = {{0}};

#if CONFIG_NUM_LEDS >= 7
    if (enabled && step != NULL && step->detail == spkBlueLightDetail)
    {
        leds[7].b = 0xFF;
    }
#endif

#if CONFIG_NUM_LEDS >= 10
    if (enabled && (step == NULL || step->detail != spkBlueLightDetail))
    {
        leds[8].r = 0xFF;
        leds[8].g = 0xFF;
        leds[9].r = 0xFF;
        leds[9].g = 0xFF;
    }
#endif

    setLeds(leds, ARRAY_SIZE(leds));
}

static void introDrawSwadgeButtons(int64_t elapsedUs, int16_t x, int16_t y, buttonBit_t buttons)
{
#define BLINK_ON   550000
#define BLINK_OFF  200000
#define BLINK_TIME (BLINK_ON + BLINK_OFF)

    static const int buttonBlinkOrder[] = {
        1, // UP
        2, // DOWN
        0, // LEFT
        3, // RIGHT
        7, // A
        6, // B
        5, // START
        4, // SELECT
    };
    static int64_t time = 0;
    time += elapsedUs;
    bool blink = true;

    paletteColor_t notPressedColor = c531;
    paletteColor_t pressedColor    = c243;
    paletteColor_t notNeededColor  = c111;

    // Draw the background of the swadge
    drawWsgSimple(&iv->icon.swadge, x, y);

    for (int stage = 0; stage < 2; stage++)
    {
        for (int i = 0; i < 8; i++)
        {
            buttonBit_t button = (1 << i);
            iconPos_t* icon    = &iv->buttonIcons[i];

            if (icon->visible)
            {
                if (stage == 0)
                {
                    int64_t timeOffset = ((7 - buttonBlinkOrder[i]) * (BLINK_TIME / 6)) / 8;
                    bool showBlink     = ((time + timeOffset) % BLINK_TIME) <= BLINK_ON;
                    int16_t circleX    = x + icon->x + icon->icon->w / 2;
                    int16_t circleY    = y + icon->y + icon->icon->h / 2;
                    int16_t strokeW    = 3;
                    int16_t circleR    = icon->icon->w * 3 / 5 + strokeW;
                    if (iv->tut.curStep && iv->tut.curStep->trigger.type == BUTTON_PRESS_ALL
                        && (iv->tut.curStep->trigger.buttons & button) == button)
                    {
                        if ((iv->tut.allButtons & button) == button)
                        {
                            // Solid Green around already-satisfied button
                            drawCircleFilled(circleX, circleY, circleR, pressedColor);
                        }
                        else if (!blink || showBlink)
                        {
                            // Yellow around not-yet-satisfied button that must be pressed
                            drawCircleOutline(circleX, circleY, circleR, strokeW, notPressedColor);
                        }
                    }
                    else if (iv->tut.curStep && iv->tut.curStep->trigger.type == BUTTON_PRESS_ANY
                             && (iv->tut.curStep->trigger.buttons & button) == button)
                    {
                        // Yellow around not-yet-satisfied 'ANY' button
                        if (!blink || showBlink)
                        {
                            drawCircleOutline(circleX, circleY, circleR, strokeW, notPressedColor);
                        }
                    }
                    else if (iv->tut.curStep && iv->tut.curStep->trigger.type == BUTTON_PRESS
                             && iv->tut.curStep->trigger.buttons == button)
                    {
                        if (!blink || showBlink)
                        {
                            // Yellow around not-yet-satisfied 'PRESS' button
                            drawCircleOutline(circleX, circleY, circleR, strokeW, notPressedColor);
                        }
                    }
                    else if ((buttons & button) == button)
                    {
                        // Gray around currently-pressed button that's not otherwise needed
                        drawCircleFilled(circleX, circleY, circleR, notNeededColor);
                    }
                    else if (iv->tut.curStep == (buttonsSteps + 16) && button == PB_SELECT)
                    {
                        // Special case - draw a circle around the Pause button for exiting quick settings
                        drawCircleOutline(circleX, circleY, circleR, strokeW, notPressedColor);
                    }
                }
                else if (stage == 1)
                {
                    drawWsg(icon->icon, x + icon->x, y + icon->y, icon->flipLR, icon->flipUD, icon->rot);
                }
            }
        }
    }
}

#ifdef CONFIG_HARDWARE_FAIRY

/**
 * @brief Draws the linear touchpad tutorial.
 *
 */
static void introDrawLinearTouchpad(void)
{
    if (iv->tut.linearTouchState[0].touched && iv->tut.linearTouchState[1].touched)
    {
        // then the hockey game is shown.
        // show the volley count above the game.
        char volleyCount[15];
        if (iv->tut.pongState.volleyCount < 3)
        {
            sprintf(volleyCount, "%d", iv->tut.pongState.volleyCount);
        }
        else
        {
            sprintf(volleyCount, "%d - PASSED!", iv->tut.pongState.volleyCount);
        }
        int16_t x = 0;
        int16_t y = 65;

        drawTextWordWrapCentered(&iv->smallFont, iv->tut.pongState.volleyCount < 3 ? c555 : c152, volleyCount, &x, &y,
                                 TFT_WIDTH, 105);

        drawWsgSimple(&iv->icon.rink, 18, 85);
        drawCircleFilled(iv->tut.pongState.puckPos.x >> 4, iv->tut.pongState.puckPos.y >> 4, 5, c000);
        drawCircle(iv->tut.pongState.puckPos.x >> 4, iv->tut.pongState.puckPos.y >> 4, 3, c222);
        drawCircle(iv->tut.pongState.puckPos.x >> 4, iv->tut.pongState.puckPos.y >> 4, 2, c111);
    }
    else
    {
        iv->tut.pongState.initialized = false;
        drawWsgSimple(&iv->icon.swadge, 18, 48);
    }

    if (iv->tut.linearTouchState[1].touched)
    {
        drawWsgSimple(&iv->icon.paddle, (iv->tut.pongState.leftPos.x >> 4) - 8,
                      (iv->tut.pongState.leftPos.y >> 4) - 12);
    }
    else
    {
        drawCircleFilled(iv->tut.pongState.leftPos.x >> 4, iv->tut.pongState.leftPos.y >> 4, 8, c531);
    }

    if (iv->tut.linearTouchState[0].touched)
    {
        drawWsgSimple(&iv->icon.paddle, (iv->tut.pongState.rightPos.x >> 4) - 8,
                      (iv->tut.pongState.rightPos.y >> 4) - 12);
    }
    else
    {
        drawCircleFilled(iv->tut.pongState.rightPos.x >> 4, iv->tut.pongState.rightPos.y >> 4, 8, c531);
    }
}

#else

    #define TOUCHPAD_X (TFT_WIDTH / 2)
    #define TOUCHPAD_Y ((TFT_HEIGHT / 2) - 5)

/**
 * @brief TODO
 *
 * @param touchPoint
 * @return vec_t
 */
static vec_t getTouchScreenCoord(vec_t touchPoint)
{
    int32_t tpRadius = iv->icon.touchGem.w / 2;

    // Draw the dot (0 to 1024)
    vec_t cartesianStart = {
        .x = TOUCHPAD_X - tpRadius,
        .y = TOUCHPAD_Y - tpRadius,
    };

    vec_t drawPoint = addVec2d(cartesianStart, divVec2d(mulVec2d(touchPoint, tpRadius * 2), 1024));
    drawPoint.y     = TOUCHPAD_Y + (TOUCHPAD_Y - drawPoint.y);
    return drawPoint;
}

/**
 * @brief TODO doc
 *
 * @param elapsedUs
 * @param touchPoint
 * @param touchHist
 */
static void introDrawSwadgeTouchpad(int64_t elapsedUs, vec_t touchPoint, list_t* touchHist)
{
    // Draw the pad
    drawWsgSimple(&iv->icon.touchGem, TOUCHPAD_X - (iv->icon.touchGem.w / 2), TOUCHPAD_Y - (iv->icon.touchGem.h / 2));

    // Animate how the user should spin
    iv->angleTimer += elapsedUs;
    while (iv->angleTimer > (1000000 / 180))
    {
        iv->angleTimer -= (1000000 / 180);
        iv->angle++;
        if (360 == iv->angle)
        {
            iv->angle = 0;
        }
    }

    // Draw a guide
    int32_t tpRadius = iv->icon.touchGem.w / 2;
    for (int32_t a = 0; a < iv->angle; a++)
    {
        int32_t x = TOUCHPAD_X;
        if (iv->tut.curStep->trigger.intData < 0)
        {
            x += (tpRadius * 3 * getSin1024(a)) / (1024 * 4);
        }
        else
        {
            x -= (tpRadius * 3 * getSin1024(a)) / (1024 * 4);
        }
        int32_t y = TOUCHPAD_Y - (tpRadius * 3 * getCos1024(a)) / (1024 * 4);
        drawCircleFilled(x, y, 4, c555);
    }

    // Draw the touch point
    if (0 != touchPoint.x || 0 != touchPoint.y)
    {
        vec_t drawPoint = getTouchScreenCoord(touchPoint);
        drawCircleFilled(drawPoint.x, drawPoint.y, 5, c511);
    }

    // Draw the touch tail
    node_t* touchNode = touchHist->first;
    while (touchNode && touchNode->next)
    {
        vec_t startPoint = {
            .x = ((intptr_t)touchNode->val >> 16) & 0xFFFF,
            .y = ((intptr_t)touchNode->val) & 0xFFFF,
        };

        vec_t endPoint = {
            .x = ((intptr_t)touchNode->next->val >> 16) & 0xFFFF,
            .y = ((intptr_t)touchNode->next->val) & 0xFFFF,
        };

        drawLineFast(startPoint.x, startPoint.y, endPoint.x, endPoint.y, c511);

        touchNode = touchNode->next;
    }
}

#endif

/**
 * @brief TODO doc
 *
 * @param elapsedUs
 */
static void introDrawSwadgeImu(int64_t elapsedUs)
{
    // static void accelDrawBunny(void)
    // Produce a model matrix from a quaternion.
    float plusx_out[3] = {1, 0, 0};
    float plusy_out[3] = {0, 1, 0};
    float plusz_out[3] = {0, 0, 1};

    mathRotateVectorByQuaternion(plusy_out, LSM6DSL.fqQuat, plusy_out);
    mathRotateVectorByQuaternion(plusx_out, LSM6DSL.fqQuat, plusx_out);
    mathRotateVectorByQuaternion(plusz_out, LSM6DSL.fqQuat, plusz_out);

    int16_t bunny_verts_out[numBunnyVerts() / 3 * 3];
    memset(bunny_verts_out, 0, sizeof(bunny_verts_out));
    int i, vertices = 0;
    for (i = 0; i < numBunnyVerts(); i += 3)
    {
        // Performingthe transform this way is about 700us.
        float bx                          = bunny_verts[i + 2];
        float by                          = bunny_verts[i + 1];
        float bz                          = -bunny_verts[i + 0];
        float bunnyvert[3]                = {bx * plusx_out[0] + by * plusx_out[1] + bz * plusx_out[2],
                                             bx * plusy_out[0] + by * plusy_out[1] + bz * plusy_out[2],
                                             bx * plusz_out[0] + by * plusz_out[1] + bz * plusz_out[2]};
        bunny_verts_out[vertices * 3 + 0] = bunnyvert[0] / 250 + 280 / 2;
        // Convert from right-handed to left-handed coordinate frame.
        bunny_verts_out[vertices * 3 + 1] = -bunnyvert[1] / 250 + 240 / 2;
        bunny_verts_out[vertices * 3 + 2] = bunnyvert[2];
        vertices++;
    }

    for (i = 0; i < numBunnyLines(); i += 2)
    {
        int v1 = bunny_lines[i] * 3;
        int v2 = bunny_lines[i + 1] * 3;
        drawLineFast(bunny_verts_out[v1], bunny_verts_out[v1 + 1], bunny_verts_out[v2], bunny_verts_out[v2 + 1], c511);
    }
}

/**
 * @brief TODO doc
 *
 * @param elapsedUs
 */
static void introDrawSwadgeSpeaker(int64_t elapsedUs)
{
    // Draw speaker icon
    drawWsgSimple(&iv->icon.speaker, (TFT_WIDTH - iv->icon.speaker.w) / 2, 54);
}

/**
 * @brief TODO doc
 *
 * @param elapsedUs
 * @param fuzzed_bins
 * @param maxValue
 */
static void introDrawSwadgeMicrophone(int64_t elapsedUs, uint16_t* fuzzed_bins, uint16_t maxValue)
{
    // Draw the spectrum as a bar graph. Figure out bar and margin size
    int16_t binWidth  = (TFT_WIDTH / FIX_BINS);
    int16_t binMargin = (TFT_WIDTH - (binWidth * FIX_BINS)) / 2;

    int16_t barsTop    = 54;
    int16_t barsBottom = 176;
    int16_t barsCenter = (barsTop + barsBottom) / 2;
    int16_t barsHeight = barsBottom - barsTop;

    // Plot the bars
    for (uint16_t i = 0; i < FIX_BINS; i++)
    {
        uint8_t height       = (barsHeight * fuzzed_bins[i]) / (2 * maxValue);
        height               = MAX(height, 1);
        paletteColor_t color = c511;
        int16_t x0           = binMargin + (i * binWidth);
        int16_t x1           = binMargin + ((i + 1) * binWidth);
        // Big enough, fill an area
        fillDisplayArea(x0, barsCenter - height, x1, barsCenter + height, color);
    }
}

static void introFairy(drawFairy_t* df, int64_t elapsedUs)
{
    fcFairyAnimate(df, elapsedUs);
    fcDrawFairy(df, (TFT_WIDTH - df->imgs[0].w) / 2, (TFT_HEIGHT - df->imgs[0].h) / 2, 0, false);
}

static void playIntro(int64_t elapsedUs)
{
    iv->animatetimer += elapsedUs;
    if (iv->animatetimer >= 100000)
    {
        iv->animateidx++;
        iv->animatetimer = 0;
        ESP_LOGI(TAG, "animate index is %d", iv->animateidx);
    }
    if (iv->animateidx >= 96)
    {
        // background and body LEDs flash starting at frame 96
        paletteColor_t backgroundFlashes[8] = {c555, c455, c344, c233, c122, c022, c011, c000};
        paletteColor_t curColor             = backgroundFlashes[CLAMP((iv->animateidx - 96), 0, 7)];
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, curColor);
        led_t leds[CONFIG_NUM_LEDS] = {{0}};
        // Just flashbang the 6 fairy body LEDs
        for (int i = 0; i < 6; i++)
        {
            uint32_t rgb = paletteToRGB(curColor);
            leds[i].b    = rgb & 0xFF;
            leds[i].g    = (rgb >> 8) & 0xFF;
            leds[i].r    = (rgb >> 16) & 0xFF;
        }
        setLeds(leds, CONFIG_NUM_LEDS);
    }
    else
    {
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);
    }
    int idx      = MIN(iv->animateidx, 39);
    vec_t pos    = (vec_t){(TFT_WIDTH - iv->introimgs[idx].w) / 2, 40};
    vec_t offset = (vec_t){iv->introimgs[idx].w / 2 + 10, iv->introimgs[0].h + 8};
    drawWsgSimple(&iv->introimgs[idx], pos.x, MIN(iv->animateidx, 40));
    drawWsg(&iv->introimgs[idx], pos.x + offset.x + MAX(40 - iv->animateidx, 0),
            pos.y + offset.y + MAX(40 - iv->animateidx, 0), true, false, 120);
    drawWsg(&iv->introimgs[idx], pos.x - offset.x - MAX(40 - iv->animateidx, 0),
            pos.y + offset.y + MAX(40 - iv->animateidx, 0), false, false, 240);
    if (iv->animateidx > 70)
    {
        if (iv->animateidx > 90)
        {
            // sword slides
            drawWsg(&iv->introimgs[41], MAX(72 - (iv->animateidx - 90) * 22 - iv->animatetimer / 9090, -60),
                    MIN(-122 + (iv->animateidx - 90) * 37 + iv->animatetimer / 5555, 100), false, false, 300);
        }
        // shield & text logo
        drawWsgSimple(&iv->introimgs[40], (TFT_WIDTH - iv->introimgs[40].w) / 2,
                      (TFT_HEIGHT - iv->introimgs[40].h) / 2);
        // draw sparkles
        if (iv->animateidx > 100 && iv->sparkleIdx > -1)
        {
            drawWsgSimple(&iv->introimgs[42 + iv->sparkleFrame / 4], sparkles[iv->sparkleIdx].x,
                          sparkles[iv->sparkleIdx].y);
            iv->sparkleFrame++;
            if (iv->sparkleFrame / 4 > 4)
            {
                iv->sparkleIdx++;
                if (iv->sparkleIdx > 4)
                {
                    iv->sparkleIdx = -1;
                }
                else
                {
                    iv->sparkleFrame = 0;
                }
            }
        }
    }
}

static void introSwadgePass(int64_t elapsedUs)
{
    // draw username
    nameData_t username = *getSystemUsername();
    const char prefix[] = "Your username is \n";
    const char* suffix  = suffixes[getTutorialCompletedSetting()];

    int namelen = sizeof(username.nameBuffer);
    int prelen  = sizeof(prefix);
    int suflen  = strlen(suffix);

    char buf[namelen + prelen + suflen + 2];
    snprintf(buf, sizeof(buf) - 1, "%s%s%s", prefix, username.nameBuffer, suffix);

    int16_t x = 25;
    int16_t y = 60;
    drawTextWordWrap(&iv->smallFont, c555, buf, &x, &y, TFT_WIDTH - 25, 160);
}
