//==============================================================================
// Includes
//==============================================================================

#include "swadge.h"

#include "mainMenu.h"

#include "modeIncludeList.h"

#include "settingsManager.h"

#include <stdio.h>

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    menu_t* menu;
    menuZorldoRenderer_t* renderer;
    midiFile_t fanfare;
#if defined(SW_VOL_CONTROL)
    midiFile_t jingle;
    int32_t lastBgmVol;
    int32_t lastSfxVol;
#endif
    int32_t cheatCodeIdx;
    bool debugMode;
#if defined(SW_VOL_CONTROL)
    bool fanfarePlaying;
#endif
    int32_t autoLightDanceTimer;

    bool modeEnterTrophyShowing;
    const swadgeMode_t* pendingMode;

#ifdef CONFIG_HARDWARE_FAIRY
    char batteryRawLabel[48];
    char chargerStateLabel[32];
    char standbyPinLabel[32];
    char chargePinLabel[32];

    int64_t batteryAverageTimerUs;
    uint32_t batteryRawSum;
    uint32_t batteryPctSum;
    uint32_t batteryRawSampleCount;
    uint32_t batteryRawAverage;
    uint32_t batteryPctAverage;
    bool batteryRawAverageReady;
    batteryStatus_t battStat;
    bool powersaveToggled;

#endif
} mainMenu_t;

//==============================================================================
// Function Prototypes
//==============================================================================

static void mainMenuEnterMode(void);
static void mainMenuExitMode(void);
static void mainMenuMainLoop(int64_t elapsedUs);
static bool mainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu);
void addSecretsMenu(void);
#if defined(CONFIG_FACTORY_TEST_NORMAL)
static void fanfareFinishedCb(void);
#endif
static bool _winTrophy(swadgeMode_t* sm);

#ifdef CONFIG_HARDWARE_FAIRY
static void sampleBatteryCalibration(int64_t elapsedUs);
static void updateBatteryCalibrationLabels(void);
void menuPowerConservation(bool status);
#endif

//==============================================================================
// Variables
//==============================================================================

const trophyData_t mainMenuTrophies[] = {
    // This must be at index 0
    {
        .title       = "Wait, this is a thing?!",
        .description = "Unlock the secret menu",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
        .hidden      = true,
        .identifier  = NULL,
    },
    // This must be at index 1
    {
        .title       = "Play the hell out of it",
        .description = "Drain the battery to low power mode",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
        .identifier  = NULL,
    },
    {
        .title       = "Dangerous to sing alone",
        .description = "Play Tomi's Quest for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &rayMode,
    },
    {
        .title       = "What's a Shloog?",
        .description = "Play Bombadeetle for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &bombadeetleMode,
    },
    {
        .title       = "An amazing stone",
        .description = "Play Talky Rocky for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &gossipStoneMode,
    },
    {
        .title       = "Beanboozled",
        .description = "Play Bean Catch for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &beancatchMode,
    },
    {
        .title       = "Picking Flowers",
        .description = "Play Gotta Go! for the first time. Just wash your hands when you're done",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &gottaGoMode,
    },
    {
        .title       = "Synthetic synesthesia",
        .description = "Open Colorchord for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &colorchordMode,
    },
    {
        .title       = "EeEeEeEeEeEe",
        .description = "Open Ftheremin for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &thereminMode,
    },
    {
        .title       = "A jukebox hero",
        .description = "Open Jukebox for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &jukeboxMode,
    },
    {
        .title       = "Legendary lute",
        .description = "Open Loot's Lute for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &karplusStrongMode,
    },
    {
        .title       = "Who needs a tuning fork?",
        .description = "Open Tunernome for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &tunernomeMode,
    },
    {
        .title       = "Dawn of the first minute",
        .description = "Open Clock for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &clockMode,
    },
    {
        .title       = "Achievement hunter",
        .description = "Open Trophy Case for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &tCaseMode,
    },
    {
        .title       = "Blinded by the lights",
        .description = "Open Light Dances on purpose for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &danceMode,
    },
    {
        .title       = "Look!",
        .description = "Open Hey, Listen! for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &heyListenMode,
    },
    {
        .title       = "Give it up for Huey!",
        .description = "Open Charity Mode for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &secretCharityMode,
    },
    {
        .title       = "...Was once not enough?",
        .description = "Open the intro again for some reason",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &introMode,
    },
    {
        .title       = "Switch Amateur Controller",
        .description = "Open Gamepad for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &gamepadMode,
    },
    {
        .title       = "Some might call it a plaza",
        .description = "Open Fairy Collection for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &fairyCollectionMode,
    },
    {
        .title       = "We care that you care <3",
        .description = "Open Credits for the first time",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .identifier  = &modeCredits,
    },
};

const trophySettings_t menuTrophySettings = {
    .drawFromBottom   = false,
    .staticDurationUs = DRAW_STATIC_US * 2,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = mainMenuName,
};

const trophyDataList_t menuTrophyData = {
    .settings = &menuTrophySettings,
    .list     = mainMenuTrophies,
    .length   = ARRAY_SIZE(mainMenuTrophies),
};

// It's good practice to declare immutable strings as const so they get placed in ROM, not RAM
const char mainMenuName[]                       = "Main Menu";
const char mainMenuTitle[]                      = "Swadge";
static const char mainMenuShowSecretsMenuName[] = "Secrets In Menu: ";
static const char mainMenuTalkyName[]           = "Talky Rocky DLC: ";
static const char factoryResetName[]            = "Factory Reset";
static const char confirmResetName[]            = "! Confirm Reset !";

swadgeMode_t mainMenuMode = {
    .modeName                 = mainMenuName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = true,
    .fnEnterMode              = mainMenuEnterMode,
    .fnExitMode               = mainMenuExitMode,
    .fnMainLoop               = mainMenuMainLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = NULL,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
    .trophyData               = &menuTrophyData,
};

mainMenu_t* mainMenu;

static const char tftSettingLabel[] = "TFT";
static const char ledSettingLabel[] = "LED";
#if defined(SW_VOL_CONTROL)
static const char bgmVolSettingLabel[] = "BGM";
static const char sfxVolSettingLabel[] = "SFX";
#endif
const char micSettingLabel[]                 = "MIC";
static const char screenSaverSettingsLabel[] = "Screensaver: ";

#if defined(CONFIG_FACTORY_TEST_NORMAL)

static const char settingsLabel[] = "Settings";

static const int32_t screenSaverSettingsValues[] = {
    0,   // Off
    10,  // 10sec
    20,  // 20sec
    30,  // 30sec
    60,  // 60sec
    120, // 2min
    300, // 5min
};

static const char* const screenSaverSettingsOptions[] = {
    "Off", "10s", "20s", "30s", "1m", "2m", "5m",
};

static const int16_t cheatCode[] = {
    PB_UP, PB_UP, PB_DOWN, PB_DOWN, PB_LEFT, PB_RIGHT, PB_LEFT, PB_RIGHT, PB_B, PB_A,
};

#endif

static const int32_t showSecretsMenuSettingValues[] = {
    SHOW_SECRETS,
    HIDE_SECRETS,
};

static const char* const showSecretsMenuSettingOptions[] = {
    "Show",
    "Hide",
};

static const int32_t talkyOptionsValues[] = {
    false,
    true,
};

static const char* const talkyOptions[] = {
    "Off",
    "On",
};

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize the main menu mode
 */
static void mainMenuEnterMode(void)
{
    // Turn off DAC, for now...
    setDacShutdown(true);

    // Allocate memory for the mode
    mainMenu = heap_caps_calloc(1, sizeof(mainMenu_t), MALLOC_CAP_8BIT);

    // Load a song for when the volume changes
#if defined(SW_VOL_CONTROL)
    loadMidiFile(JINGLE_MID, &mainMenu->jingle, false);
#endif
    loadMidiFile(SECRET_MID, &mainMenu->fanfare, true);
    initGlobalMidiPlayer();
    midiGmOn(globalMidiPlayerGet(MIDI_BGM));

    // Allocate the menu
    mainMenu->menu = initMenu(mainMenuTitle, mainMenuCb);

#if defined(CONFIG_FACTORY_TEST_NORMAL)
    // Initialize all the modes in modeList
    modeListSetMenu(mainMenu->menu);

    // Start a submenu for settings
    mainMenu->menu = startSubMenu(mainMenu->menu, settingsLabel);
    // Get the bounds and current settings to build this menu
    addSettingsItemToMenu(mainMenu->menu, tftSettingLabel, getTftBrightnessSettingBounds(), getTftBrightnessSetting());
    addSettingsItemToMenu(mainMenu->menu, ledSettingLabel, getLedBrightnessSettingBounds(), getLedBrightnessSetting());
    #if defined(SW_VOL_CONTROL)
    addSettingsItemToMenu(mainMenu->menu, bgmVolSettingLabel, getBgmVolumeSettingBounds(), getBgmVolumeSetting());
    addSettingsItemToMenu(mainMenu->menu, sfxVolSettingLabel, getSfxVolumeSettingBounds(), getSfxVolumeSetting());
    #endif
    addSettingsItemToMenu(mainMenu->menu, micSettingLabel, getMicGainSettingBounds(), getMicGainSetting());

    #if defined(SW_VOL_CONTROL)
    // These are just used for playing the sound only when the setting changes
    mainMenu->lastBgmVol = getBgmVolumeSetting();
    mainMenu->lastSfxVol = getSfxVolumeSetting();
    #endif

    addSettingsOptionsItemToMenu(mainMenu->menu, screenSaverSettingsLabel, screenSaverSettingsOptions,
                                 screenSaverSettingsValues, ARRAY_SIZE(screenSaverSettingsValues),
                                 getScreensaverTimeSettingBounds(), getScreensaverTimeSetting());
    // End the submenu for settings
    mainMenu->menu = endSubMenu(mainMenu->menu);

    if (getShowSecretsMenuSetting() == SHOW_SECRETS)
    {
        addSecretsMenu();
    }

#endif

    // Show the battery on the main menu
    setShowBattery(mainMenu->menu, true);

    // Initialize menu renderer
    mainMenu->renderer = initMenuZorldoRenderer(NULL, NULL);
}

/**
 * @brief Deinitialize the main menu mode
 */
static void mainMenuExitMode(void)
{
    // Deinit menu
    deinitMenu(mainMenu->menu);

    // Deinit renderer
    deinitMenuZorldoRenderer(mainMenu->renderer);

    // Free the song
#if defined(SW_VOL_CONTROL)
    unloadMidiFile(&mainMenu->jingle);
#endif
    unloadMidiFile(&mainMenu->fanfare);

    // Free mode memory
    heap_caps_free(mainMenu);
}

/**
 * @brief Main loop for the main menu. Simply handles menu input and draws the menu
 *
 * @param elapsedUs unused
 */
static void mainMenuMainLoop(int64_t elapsedUs)
{
#if defined(CONFIG_FACTORY_TEST_NORMAL)
    // Increment this timer
    mainMenu->autoLightDanceTimer += elapsedUs;
    // If 10s have elapsed with no user input
    if (getScreensaverTimeSetting() != 0 && mainMenu->autoLightDanceTimer >= (getScreensaverTimeSetting() * 1000000))
    {
        // Switch to the LED dance mode
        switchToSwadgeMode(&danceMode);
        return;
    }

    // Pass all button events to the menu
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        // Any button event resets this timer
        mainMenu->autoLightDanceTimer = 0;

        if ((!mainMenu->debugMode) && (evt.down))
        {
            if (evt.button == cheatCode[mainMenu->cheatCodeIdx])
            {
                mainMenu->cheatCodeIdx++;

                if (mainMenu->cheatCodeIdx >= ARRAY_SIZE(cheatCode))
                {
                    mainMenu->cheatCodeIdx = 0;
                    setDacShutdown(false);
                    globalMidiPlayerPlaySongCb(&mainMenu->fanfare, MIDI_BGM, fanfareFinishedCb);
    #if defined(SW_VOL_CONTROL)
                    mainMenu->fanfarePlaying = true;
    #endif
                    // Return to the top level menu
                    while (mainMenu->menu->parentMenu)
                    {
                        mainMenu->menu = mainMenu->menu->parentMenu;
                    }

                    addSecretsMenu();

                    return;
                }

                // Do not forward the A or START in the cheat code to the rest of the mode
                if (evt.button == PB_A || evt.button == PB_B)
                {
                    return;
                }
            }
            else
            {
                mainMenu->cheatCodeIdx = 0;
            }
        }

        // Only accept button input if a trophy isn't showing
        if (false == mainMenu->modeEnterTrophyShowing)
        {
            mainMenu->menu = menuButton(mainMenu->menu, evt);
        }
    }

#endif // CONFIG_FACTORY_TEST_NORMAL
#ifdef CONFIG_HARDWARE_FAIRY

    mainMenu->battStat = readBatteryStatus();
    if (mainMenu->battStat.percent == 15
        && mainMenu->powersaveToggled == false) // once it hits this threshold, toggle the power conservation mode
    {
        trophyUpdate(&mainMenuTrophies[1], 1, true);

        menuPowerConservation(true);
        mainMenu->powersaveToggled = true; // toggle true to prevent doing this every frame
    }
    if (mainMenu->battStat.percent >= 18
        && mainMenu->powersaveToggled == true) // after powersaving mode has been run and it has been charged past 18%
    {
        menuPowerConservation(false);
        mainMenu->powersaveToggled = false;
    }

    if (mainMenu->debugMode)
    {
        sampleBatteryCalibration(elapsedUs);
        updateBatteryCalibrationLabels();
    }
#endif

    // check battery status
    if (mainMenu->battStat.lowState == 1 && mainMenu->battStat.chargeState == BATT_NOT_CHARGING)
    {
        setLedBrightness(0);
        setTFTBacklightBrightness(0);

        font_t* font         = mainMenu->renderer->menuFont;
        const char warning[] = "Battery is low. Please power down and charge your Swadge.";
#define INNER_MARGIN 16
        int16_t xOff = 20 + INNER_MARGIN + 1;
        int16_t yOff = 54 + INNER_MARGIN + 32 + 1;
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c231);
        drawTextWordWrapCentered(font, c000, warning, &xOff, &yOff,   //
                                 TFT_WIDTH - (20 + INNER_MARGIN + 1), //
                                 TFT_HEIGHT - 23 - INNER_MARGIN + 1);

        xOff = 20 + INNER_MARGIN;
        yOff = 54 + INNER_MARGIN + 32;
        drawTextWordWrapCentered(font, c555, warning, &xOff, &yOff, //
                                 TFT_WIDTH - 24 - INNER_MARGIN,     //
                                 TFT_HEIGHT - 23 - INNER_MARGIN);
    }
    else
    {
        // Draw the menu
        drawMenuZorldo(mainMenu->menu, mainMenu->renderer, elapsedUs);
    }

#if defined(CONFIG_FACTORY_TEST_NORMAL)

    // If a trophy was showing, but the animation is done
    if (mainMenu->modeEnterTrophyShowing && !isTrophyDrawing())
    {
        // Finally switch to the pending mode
        switchToSwadgeMode(mainMenu->pendingMode);
    }

#elif defined(CONFIG_FACTORY_TEST_WARNING)

    font_t* font         = mainMenu->renderer->menuFont;
    const char warning[] = "Take me to VR Zone or http://adam.feinste.in/swadge/fairy to get flashed please!";
    #define INNER_MARGIN 16
    int16_t xOff         = 20 + INNER_MARGIN + 1;
    int16_t yOff         = 54 + INNER_MARGIN + 32 + 1;
    drawTextWordWrapCentered(font, c000, warning, &xOff, &yOff,   //
                             TFT_WIDTH - (20 + INNER_MARGIN + 1), //
                             TFT_HEIGHT - 23 - INNER_MARGIN + 1);

    xOff = 20 + INNER_MARGIN;
    yOff = 54 + INNER_MARGIN + 32;
    drawTextWordWrapCentered(font, c555, warning, &xOff, &yOff, //
                             TFT_WIDTH - 24 - INNER_MARGIN,     //
                             TFT_HEIGHT - 23 - INNER_MARGIN);

#endif
}

#if defined(CONFIG_FACTORY_TEST_NORMAL)
/**
 * @brief Callback after the fanfare is done playing to disable the DAC again
 */
static void fanfareFinishedCb(void)
{
    setDacShutdown(true);
}
#endif

/**
 * @brief Callback for when menu items are selected
 *
 * @param label The menu item that was selected or moved to
 * @param selected true if the item was selected, false if it was moved to
 * @param settingVal The value of the setting, if the menu item is a settings item
 * @return true to go up a menu level, false to remain here
 */
static bool mainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu)
{
    // Stop the buzzer first no matter what, so that it turns off
    // if we scroll away from the BGM or SFX settings.

#if defined(SW_VOL_CONTROL)
    // Stop the buzzer when changing volume, not for fanfare
    if (false == mainMenu->fanfarePlaying)
    {
        globalMidiPlayerStop(true);
    }
#endif

    if (selected)
    {
        // These items enter other modes, so they must be selected
        for (int i = 0; i < modeListGetCount(); i++)
        {
            swadgeMode_t* current = allSwadgeModes[i];
            if (label == current->modeName)
            {
                // If entering this mode won a trophy
                if (_winTrophy(current))
                {
                    // Wait for the trophy to be shown before switching modes
                    mainMenu->modeEnterTrophyShowing = true;
                    mainMenu->pendingMode            = current;
                }
                else
                {
                    // Otherwise immediately enter the mode
                    switchToSwadgeMode(current);
                }
            }
        }
        if (label == tCaseMode.modeName)
        {
            switchToSwadgeMode(&tCaseMode);
        }
        if (label == confirmResetName)
        {
            if (eraseNvs())
            {
                switchToSwadgeMode(&factoryTestMode);
            }
            else
            {
                switchToSwadgeMode(&mainMenuMode);
            }
        }
    }
    else
    {
        // Settings are not selected, they're scrolled to
        if (tftSettingLabel == label)
        {
            setTftBrightnessSetting(settingVal);
        }
        else if (ledSettingLabel == label)
        {
            setLedBrightnessSetting(settingVal);
        }
#if defined(SW_VOL_CONTROL)
        else if (bgmVolSettingLabel == label)
        {
            if (settingVal != mainMenu->lastBgmVol)
            {
                mainMenu->lastBgmVol = settingVal;
                setBgmVolumeSetting(settingVal);
                globalMidiPlayerPlaySong(&mainMenu->jingle, MIDI_BGM);
                mainMenu->fanfarePlaying = false;
            }
        }
        else if (sfxVolSettingLabel == label)
        {
            if (settingVal != mainMenu->lastSfxVol)
            {
                mainMenu->lastSfxVol = settingVal;
                setSfxVolumeSetting(settingVal);
                globalMidiPlayerPlaySong(&mainMenu->jingle, MIDI_SFX);
                mainMenu->fanfarePlaying = false;
            }
        }
#endif
        else if (micSettingLabel == label)
        {
            setMicGainSetting(settingVal);
        }
        else if (screenSaverSettingsLabel == label)
        {
            setScreensaverTimeSetting(settingVal);
        }
        else if (mainMenuShowSecretsMenuName == label)
        {
            setShowSecretsMenuSetting(settingVal);
        }
        else if (mainMenuTalkyName == label)
        {
            setTalkyDlcSetting(settingVal);
        }
    }
    return false;
}

#ifdef CONFIG_HARDWARE_FAIRY
static void sampleBatteryCalibration(int64_t elapsedUs)
{
    mainMenu->batteryAverageTimerUs += elapsedUs;
    mainMenu->batteryRawSum += mainMenu->battStat.adc;
    mainMenu->batteryPctSum += mainMenu->battStat.percent;
    mainMenu->batteryRawSampleCount++;

    if (mainMenu->batteryAverageTimerUs >= 5000000 && mainMenu->batteryRawSampleCount > 0)
    {
        mainMenu->batteryRawAverage      = mainMenu->batteryRawSum / mainMenu->batteryRawSampleCount;
        mainMenu->batteryPctAverage      = mainMenu->batteryPctSum / mainMenu->batteryRawSampleCount;
        mainMenu->batteryAverageTimerUs  = 0;
        mainMenu->batteryRawSum          = 0;
        mainMenu->batteryPctSum          = 0;
        mainMenu->batteryRawSampleCount  = 0;
        mainMenu->batteryRawAverageReady = true;
    }
}

static void updateBatteryCalibrationLabels(void)
{
    uint32_t chargeSignals = getCh32v003Chargemon() & 0x03;
    bool standbyLow        = (chargeSignals & 0x01) != 0;
    bool chargeLow         = (chargeSignals & 0x02) != 0;

    const char* chargeState;
    switch (chargeSignals)
    {
        case 0x00:
            chargeState = "Unexpected";
            break;

        case 0x01:
            chargeState = "Full";
            break;

        case 0x02:
            chargeState = "Charging";
            break;

        case 0x03:
            chargeState = "Not charging";
            break;

        default:
            chargeState = "Unknown";
            break;
    }

    if (mainMenu->batteryRawAverageReady)
    {
        snprintf(mainMenu->batteryRawLabel, sizeof(mainMenu->batteryRawLabel), "Battery avg: %lu and pct: %lu",
                 (unsigned long)mainMenu->batteryRawAverage, (unsigned long)mainMenu->batteryPctAverage);
    }
    else
    {
        snprintf(mainMenu->batteryRawLabel, sizeof(mainMenu->batteryRawLabel), "Battery avg: wait...");
    }

    snprintf(mainMenu->chargerStateLabel, sizeof(mainMenu->chargerStateLabel), "Charger: %s", chargeState);
    snprintf(mainMenu->standbyPinLabel, sizeof(mainMenu->standbyPinLabel), "STANDBY pin: %s",
             standbyLow ? "LOW" : "HIGH");

    snprintf(mainMenu->chargePinLabel, sizeof(mainMenu->chargePinLabel), "CHARGE pin: %s", chargeLow ? "LOW" : "HIGH");
}
#endif

void addSecretsMenu(void)
{
    mainMenu->debugMode = true;

    // Return to the root
    while (mainMenu->menu->parentMenu)
    {
        mainMenu->menu = mainMenu->menu->parentMenu;
    }

    // Add the secrets menu
    mainMenu->menu = startSubMenu(mainMenu->menu, "Secrets");

    addSingleItemToMenu(mainMenu->menu, "Git Hash: " GIT_SHA1);

#ifdef CONFIG_HARDWARE_FAIRY
    // Battery diagnostic submenu
    mainMenu->menu = startSubMenu(mainMenu->menu, "Battery");

    updateBatteryCalibrationLabels();
    addSingleItemToMenu(mainMenu->menu, mainMenu->batteryRawLabel);
    addSingleItemToMenu(mainMenu->menu, mainMenu->chargerStateLabel);
    addSingleItemToMenu(mainMenu->menu, mainMenu->standbyPinLabel);
    addSingleItemToMenu(mainMenu->menu, mainMenu->chargePinLabel);

    // Adds Back, then returns to the Secrets menu
    mainMenu->menu = endSubMenu(mainMenu->menu);
#endif

    addSettingsOptionsItemToMenu(mainMenu->menu, mainMenuShowSecretsMenuName, showSecretsMenuSettingOptions,
                                 showSecretsMenuSettingValues, ARRAY_SIZE(showSecretsMenuSettingOptions),
                                 getShowSecretsMenuSettingBounds(), getShowSecretsMenuSetting());

    addSettingsOptionsItemToMenu(mainMenu->menu, mainMenuTalkyName, talkyOptions, talkyOptionsValues,
                                 ARRAY_SIZE(talkyOptions), getTalkyDlcSettingBounds(), getTalkyDlcSetting());
    modeListAddSecretMenuModes(mainMenu->menu);

    mainMenu->menu = startSubMenu(mainMenu->menu, factoryResetName);
    addSingleItemToMenu(mainMenu->menu, confirmResetName);
    // Back is automatically added
    mainMenu->menu = endSubMenu(mainMenu->menu);

    // End the secrets menu
    mainMenu->menu = endSubMenu(mainMenu->menu);

    // Get a trophy
    trophyUpdate(&mainMenuTrophies[0], 1, true);
}

static bool _winTrophy(swadgeMode_t* sm)
{
    for (int32_t idx = 0; idx < ARRAY_SIZE(mainMenuTrophies); idx++)
    {
        if (mainMenuTrophies[idx].identifier == sm)
        {
            return trophyUpdate(&mainMenuTrophies[idx], 1, true);
        }
    }
    return false;
}

void menuPowerConservation(bool status)
{
#define MM_POWERSAVE_LED_KEY    "powersaverLED"
#define MM_POWERSAVE_SCREEN_KEY "powersaverScrn"
    int32_t value = 0;
    if (status)
    {
        value = getLedBrightnessSetting();
        writeNvs32(MM_POWERSAVE_LED_KEY, value);
        setLedBrightness(1);

        value = getTftBrightnessSetting();
        writeNvs32(MM_POWERSAVE_SCREEN_KEY, value);
        setTFTBacklightBrightness(1);
    }
    else
    {
        readNvs32(MM_POWERSAVE_LED_KEY, &value);
        setLedBrightness((uint8_t)value);
        ESP_LOGI("MM", "set led brightness to stored value");

        readNvs32(MM_POWERSAVE_SCREEN_KEY, &value);
        setTFTBacklightBrightness((uint8_t)value);
    }
}
