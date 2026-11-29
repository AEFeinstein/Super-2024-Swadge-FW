/*
 * dance.c
 *
 *  Created on: Nov 10, 2018
 *      Author: adam
 */

//==============================================================================
// Includes
//==============================================================================

#include <esp_sleep.h>
#include <esp_heap_caps.h>

#include "dance.h"
#include "settingsManager.h"
#include "mainMenu.h"
#include "swadgePass.h"

#define DANCE_IMPLEMENTATION
#include "dance_Comet.h"
// #include "dance_Condiment.h"
#include "dance_SharpRainbow.h"
#include "dance_SmoothRainbow.h"
#include "dance_RainbowSolid.h"
#include "dance_Sweep.h"
#include "dance_Rise.h"
#include "dance_Pulse.h"
#include "dance_Fire.h"
#include "dance_BinaryCounter.h"
#include "dance_PoliceSiren.h"
#include "dance_PureRandom.h"
#include "dance_Christmas.h"
#include "dance_HardwareIndices.h"
#include "dance_Flashlight.h"
#include "dance_None.h"
#include "dance_RandomDance.h"
#include "portableDance.h"

//==============================================================================
// Defines
//==============================================================================

// Sleep the TFT after 5s
#define TFT_TIMEOUT_US 5000000

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    portableDance_t* dance;

    bool blankScreen;

    uint32_t buttonPressedTimer;

    menu_t* menu;
    menuZorldoRenderer_t* menuRenderer;
    bool rebuildMenuAfterPatternChange;

    const char** danceNames;
    int32_t* danceVals;

    const char** colorNames;
    const int32_t* colorVals;

    int32_t bcastTimer;
    int32_t listenTimer;
    bool maySleep;

    swadgePassPacket_t packet;
    int32_t swadgePassCount;
} danceMode_t;

//==============================================================================
// Prototypes
//==============================================================================

static void danceEnterMode(void);
static void danceExitMode(void);
static void danceMainLoop(int64_t elapsedUs);
static bool danceMenuCb(const char* label, bool selected, uint32_t value, menu_t* menu);

static void danceEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len, int8_t rssi);
static void danceEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status);

static void setupMenu(const char* currentLabel);
static void rebuildDanceMenu(void);
static void addColorChannelSettings(menu_t* colorMenu, int32_t color);
static void addDanceSettings(menu_t* parentMenu, bool isWing);
static void setDanceColorChannel(bool isWing, uint32_t shift, uint32_t preservedMask, uint32_t value);

//==============================================================================
// Const Variables
//==============================================================================

// Some menu titles
static const char danceName[]      = "Light Dances";
static const char str_body[]       = "Body";
static const char str_wings[]      = "Wings";
static const char str_color[]      = "Color";
static const char str_body_color[] = "Body Color";
static const char str_wing_color[] = "Wings Color";

// some label titles
static const char str_exit[]         = "Exit";
static const char str_brightness[]   = "Brightness";
static const char str_split[]        = "Fairy Split: ";
static const char str_useArgColor[]  = "Use My Own Color: ";
static const char str_On[]           = "On";
static const char str_Off[]          = "Off";
static const char* strs_on_off[]     = {str_Off, str_On};
static const int32_t trueFalseVals[] = {
    false,
    true,
};
static const char str_speed[]    = "Speed: ";
static const char* speedLabels[] = {
    "1/8x", "1/6x", "1/4x", "1/3x", "1/2x", "1x", "1.5x", "2x", "4x",
};
static const int32_t speedVals[] = {
    64, // 1/8x
    48, // 1/6x
    32, // 1/4x
    24, // 1/3x
    16, // 1/2x
    8,  // 1x
    6,  // 1.5x
    4,  // 2x
    2,  // 4x
};
static const char str_pattern[] = "Pattern: ";
static const char str_red[]     = "Red: ";
static const char str_green[]   = "Green: ";
static const char str_blue[]    = "Blue: ";
static const char* colors[]     = {
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
};
static const int32_t colorVals[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
};

static const char nvsNs[] = "light_dances";

const ledDance_t ledDances[] = {
    {
        .func      = danceComet,
        .userColor = true,
        .name      = "Comet",
        .stateSize = sizeof(danceCometState_t),
    },
    // {.func = danceCondiment, .arg = RGB_2_ARG(0xFF, 0x00, 0x00), .name = "Ketchup"},
    // {.func = danceCondiment, .arg = RGB_2_ARG(0xFF, 0xFF, 0x00), .name = "Mustard"},
    // {.func = danceCondiment, .arg = RGB_2_ARG(0x00, 0xFF, 0x00), .name = "Relish"},
    // {.func = danceCondiment, .arg = RGB_2_ARG(0xFF, 0xFF, 0xFF), .name = "Mayo"},
    {
        .func      = danceSharpRainbow,
        .userColor = false,
        .name      = "Rainbow Sharp",
        .stateSize = sizeof(danceSharpRainbowState_t),
    },
    {
        .func      = danceSmoothRainbow,
        .arg       = 20000,
        .userColor = false,
        .name      = "Rainbow Slow",
        .stateSize = sizeof(danceSmoothRainbowState_t),
    },
    {
        .func      = danceSmoothRainbow,
        .arg       = 4000,
        .userColor = false,
        .name      = "Rainbow Fast",
        .stateSize = sizeof(danceSmoothRainbowState_t),
    },
    {
        .func      = danceRainbowSolid,
        .userColor = false,
        .name      = "Rainbow Solid",
        .stateSize = sizeof(danceRainbowSolidState_t),
    },
    {
        .func      = danceSweep,
        .userColor = true,
        .name      = "Sweep",
        .stateSize = sizeof(danceSweepState_t),
    },
    {
        .func      = danceRise,
        .userColor = true,
        .name      = "Rise",
        .stateSize = sizeof(danceRiseState_t),
    },
    {
        .func      = dancePulse,
        .userColor = true,
        .name      = "Pulse",
        .stateSize = sizeof(dancePulseState_t),
    },
    {
        .func      = danceFire,
        .arg       = RGB_2_ARG(0xFF, 51, 0),
        .userColor = true,
        .name      = "Fire",
        .stateSize = sizeof(danceFireState_t),
    },
    {
        .func      = danceBinaryCounter,
        .userColor = false,
        .name      = "Binary",
        .stateSize = sizeof(danceBinaryCounterState_t),
    },
    {
        .func      = dancePoliceSiren,
        .userColor = false,
        .name      = "Siren",
        .stateSize = sizeof(dancePoliceSirenState_t),
    },
    {
        .func      = dancePureRandom,
        .userColor = true,
        .name      = "Random LEDs",
        .stateSize = sizeof(dancePureRandomState_t),
    },
    {
        .func      = danceChristmas,
        .arg       = 1,
        .userColor = false,
        .name      = "Holiday 1",
        .stateSize = sizeof(danceChristmasState_t),
    },
    {
        .func      = danceChristmas,
        .userColor = false,
        .name      = "Holiday 2",
        .stateSize = sizeof(danceChristmasState_t),
    },
    {
        .func      = danceFlashlight,
        .arg       = 0xFFFFFF,
        .userColor = true,
        .name      = "Flashlight",
        .stateSize = sizeof(danceFlashlightState_t),
    },
    {
        .func      = hardwareIndices,
        .userColor = true,
        .name      = "Cool SAO",
        .stateSize = sizeof(hardwareIndicesState_t),
    },
    {
        .func      = danceNone,
        .userColor = false,
        .name      = "None",
    },
    {
        .func      = danceRandomDance,
        .userColor = true,
        .name      = "Shuffle All",
        .stateSize = sizeof(danceRandomDanceState_t),
        .deinit    = danceRandomDanceDeinit,
    },
};

//==============================================================================
// Variables
//==============================================================================

swadgeMode_t danceMode = {
    .modeName        = danceName,
    .fnEnterMode     = danceEnterMode,
    .fnExitMode      = danceExitMode,
    .fnMainLoop      = danceMainLoop,
    .wifiMode        = ESP_NOW,
    .fnEspNowRecvCb  = danceEspNowRecvCb,
    .fnEspNowSendCb  = danceEspNowSendCb,
    .fnAudioCallback = NULL,
    .overrideUsb     = false,
};

danceMode_t* danceState;

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Enter the LED dance mode and allocate resources
 */
void danceEnterMode(void)
{
    // No speaker output for LEDs!
    setDacShutdown(true);

    danceState = heap_caps_calloc(1, sizeof(danceMode_t), MALLOC_CAP_8BIT);

    // Initialize SwadgePass
    initSwadgePassReceiver();
    fillSwadgePassPacket(&danceState->packet);
    danceState->swadgePassCount = 0;

    danceState->dance = initPortableDance(nvsNs);

    danceState->blankScreen = false;

    danceState->buttonPressedTimer = 0;

    danceState->maySleep = true;
    espNowPreLightSleep();

    danceState->menuRenderer = initMenuZorldoRenderer(NULL, NULL);
    setZorldoLedsOn(danceState->menuRenderer, false);

    danceState->menu       = initMenu(danceName, danceMenuCb);
    danceState->danceNames = heap_caps_calloc(ARRAY_SIZE(ledDances), sizeof(char*), MALLOC_CAP_SPIRAM);
    danceState->danceVals  = heap_caps_calloc(ARRAY_SIZE(ledDances), sizeof(int32_t), MALLOC_CAP_SPIRAM);
    for (int32_t dIdx = 0; dIdx < ARRAY_SIZE(ledDances); dIdx++)
    {
        danceState->danceNames[dIdx] = ledDances[dIdx].name;
        danceState->danceVals[dIdx]  = dIdx;
    }
    danceState->colorNames = colors;
    danceState->colorVals  = colorVals;
    setupMenu(str_brightness);
}

void setupMenu(const char* currentLabel)
{
    // Add brightness to the menu
    addSettingsItemToMenu(danceState->menu, str_brightness, getLedBrightnessSettingBounds(), getLedBrightnessSetting());

    settingParam_t sp_tf = {
        .min = trueFalseVals[0],
        .max = trueFalseVals[ARRAY_SIZE(trueFalseVals) - 1],
        .def = trueFalseVals[0],
    };
    addSettingsOptionsItemToMenu(danceState->menu, str_split, strs_on_off, trueFalseVals, ARRAY_SIZE(strs_on_off),
                                 &sp_tf, danceState->dance->split);

    if (danceState->dance->split)
    {
        menu_t* bodyMenu = startSubMenu(danceState->menu, str_body);
        addDanceSettings(bodyMenu, false);
        bodyMenu = endSubMenu(bodyMenu);

        menu_t* wingMenu = startSubMenu(danceState->menu, str_wings);
        addDanceSettings(wingMenu, true);
        wingMenu = endSubMenu(wingMenu);
    }
    else
    {
        addDanceSettings(danceState->menu, false);
    }

    addSingleItemToMenu(danceState->menu, str_exit);
    menuNavigateToItem(danceState->menu, currentLabel);
}

static void addDanceSettings(menu_t* parentMenu, bool isWing)
{
    const settingParam_t danceParam = {
        .min = 0,
        .max = ARRAY_SIZE(ledDances) - 1,
    };
    const settingParam_t speedParam = {
        .min = speedVals[0],
        .max = speedVals[ARRAY_SIZE(speedVals) - 1],
    };
    const settingParam_t onOffParam = {
        .min = trueFalseVals[0],
        .max = trueFalseVals[ARRAY_SIZE(trueFalseVals) - 1],
        .def = trueFalseVals[0],
    };

    uint8_t danceIndex = isWing ? danceState->dance->wingDanceIndex : danceState->dance->danceIndex;
    int32_t speed      = isWing ? danceState->dance->wingSpeed : danceState->dance->speed;
    bool useArgColor   = isWing ? danceState->dance->winguseArgColor : danceState->dance->useArgColor;
    int32_t color      = isWing ? danceState->dance->wingColor : danceState->dance->color;

    addSettingsOptionsItemToMenu(parentMenu, str_pattern, danceState->danceNames, danceState->danceVals,
                                 ARRAY_SIZE(ledDances), &danceParam, danceIndex);

    const ledDance_t* dance = danceState->dance->dances[danceIndex].dance;
    if (dance->userColor)
    {
        menu_t* colorMenu = startSubMenu(parentMenu, str_color);
        if (isWing)
        {
            colorMenu->title = str_wing_color;
        }
        else if (danceState->dance->split)
        {
            colorMenu->title = str_body_color;
        }

        addSettingsOptionsItemToMenu(colorMenu, str_useArgColor, strs_on_off, trueFalseVals, ARRAY_SIZE(strs_on_off),
                                     &onOffParam, useArgColor);
        if (useArgColor)
        {
            addColorChannelSettings(colorMenu, color);
        }
        colorMenu = endSubMenu(colorMenu);
    }

    addSettingsOptionsItemToMenu(parentMenu, str_speed, speedLabels, speedVals, ARRAY_SIZE(speedVals), &speedParam,
                                 speed);
}

static void rebuildDanceMenu(void)
{
    bool isWingMenu  = danceState->menu->title == str_wings;
    menu_t* rootMenu = danceState->menu;
    while (rootMenu->parentMenu)
    {
        rootMenu = rootMenu->parentMenu;
    }

    deinitMenu(rootMenu);
    danceState->menu = initMenu(danceName, danceMenuCb);

    if (danceState->dance->split)
    {
        setupMenu(isWingMenu ? str_wings : str_body);
        danceState->menu = menuSelectCurrentItem(danceState->menu);
        menuNavigateToItem(danceState->menu, str_pattern);
    }
    else
    {
        setupMenu(str_pattern);
    }
}

static void addColorChannelSettings(menu_t* colorMenu, int32_t color)
{
    bool hadBack = colorMenu->items->last && ((menuItem_t*)colorMenu->items->last->val)->label == mnuBackStr;
    if (hadBack)
    {
        removeSingleItemFromMenu(colorMenu, mnuBackStr);
    }

    const settingParam_t colorParam = {
        .min = 0,
        .max = ARRAY_SIZE(colors) - 1,
    };

    addSettingsOptionsItemToMenu(colorMenu, str_red, danceState->colorNames, danceState->colorVals, ARRAY_SIZE(colors),
                                 &colorParam, ARG_R(color) / 17);
    addSettingsOptionsItemToMenu(colorMenu, str_green, danceState->colorNames, danceState->colorVals,
                                 ARRAY_SIZE(colors), &colorParam, ARG_G(color) / 17);
    addSettingsOptionsItemToMenu(colorMenu, str_blue, danceState->colorNames, danceState->colorVals, ARRAY_SIZE(colors),
                                 &colorParam, ARG_B(color) / 17);

    if (hadBack)
    {
        addSingleItemToMenu(colorMenu, mnuBackStr);
    }
}

/**
 * @brief Exit the LED dance mode and free resources
 */
void danceExitMode(void)
{
    if (danceState->blankScreen)
    {
        // Turn the screen on
        enableTFTBacklight();
        setTFTBacklightBrightness(getTftBrightnessSetting());
    }
    deinitMenuZorldoRenderer(danceState->menuRenderer);
    deinitMenu(danceState->menu);

    deinitSwadgePassReceiver();

    freePortableDance(danceState->dance);

    heap_caps_free(danceState->danceNames);
    heap_caps_free(danceState->danceVals);
    heap_caps_free(danceState);
    danceState = NULL;
}

/**
 * @brief Run the main loop for the LED dance mode
 *
 * @param elapsedUs The time elapsed since the last invocation of this function, in microseconds
 */
void danceMainLoop(int64_t elapsedUs)
{
    // Poll for button inputs
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        // Reset this on any button event
        danceState->buttonPressedTimer = 0;

        // This button press will wake the display, so don't process it
        if (danceState->blankScreen)
        {
            return;
        }

        danceState->menu = menuButton(danceState->menu, evt);
        if (danceState->rebuildMenuAfterPatternChange)
        {
            danceState->rebuildMenuAfterPatternChange = false;
            rebuildDanceMenu();
        }
    }

    // Light the LEDs!
    portableDanceMainLoop(danceState->dance, elapsedUs);

    // If the screen is blank
    if (danceState->blankScreen)
    {
        // If a button has been pressed recently
        if (danceState->buttonPressedTimer < TFT_TIMEOUT_US)
        {
            // Turn the screen on
            enableTFTBacklight();
            setTFTBacklightBrightness(getTftBrightnessSetting());
            danceState->blankScreen = false;
            // Draw to it
            drawMenuZorldo(danceState->menu, danceState->menuRenderer, elapsedUs);

#if defined(CONFIG_HARDWARE_PULSE)
            // Set the LED eyes. First do a read to nudge it out of deep sleep
            uint32_t var;
            ch32v003ReadMemory((uint8_t*)&var, sizeof(var), 0x08000000);
            // Then reprogram it
            ch32v003RunBinaryAsset(FIRMWARE_CFUN_BIN);
#endif
        }
    }
    else
    {
        // Check if it should be blanked
        danceState->buttonPressedTimer += elapsedUs;
        if (danceState->buttonPressedTimer >= TFT_TIMEOUT_US)
        {
            disableTFTBacklight();
            danceState->blankScreen = true;

#if defined(CONFIG_HARDWARE_PULSE)
            // Sleep the ch32
            ch32v003RunBinaryAsset(DEEP_SLEEP_CFUN_BIN);
#endif
        }
        else
        {
            // Screen is not blank, draw to it
            drawMenuZorldo(danceState->menu, danceState->menuRenderer, elapsedUs);

            // Uncomment to draw a count of SwadgePasses received this session
            // font_t* f = danceState->menuRenderer->menuFont;
            // char str[16];
            // sprintf(str, "SP: %" PRId32, danceState->swadgePassCount);
            // drawText(f, c000, str, (TFT_WIDTH - textWidth(f, str)) / 2, TFT_HEIGHT - f->height);
        }
    }

    // Only sleep with a blank screen, otherwise the screen flickers
    if (danceState->blankScreen && danceState->maySleep)
    {
        // Wait for any LED transactions to finish, otherwise RMT will do weird things during CPU sleep
        flushLeds();
        /* Light sleep for 100ms
         * The longer the sleep, the choppier the LED animations, but more power saving.
         */
        esp_sleep_enable_timer_wakeup(1000000 / 10);
        esp_light_sleep_start();
    }

    // Count down the RX listening timer if it's active
    if (danceState->listenTimer)
    {
        danceState->listenTimer -= elapsedUs;
        // Check if it elapsed
        if (0 >= danceState->listenTimer)
        {
            danceState->listenTimer = 0;
            // Allow the mode to sleep again
            danceState->maySleep = true;
            // Turn off wifi before sleeping
            espNowPreLightSleep();
        }
    }

    danceState->bcastTimer -= elapsedUs;
    if (danceState->bcastTimer <= 0)
    {
        // Broadcast every 7.5s, +/- 1.875s
        danceState->bcastTimer = (5625000 + (esp_random() % 3750000));
        // Turn on WiFi before transmitting
        espNowPostLightSleep();
        // Transmit a packet
        sendSwadgePass(&danceState->packet);
        // Stay awake after packet transmission
        danceState->maySleep = false;
    }
}

/**
 * @brief Callback for the menu options
 *
 * @param label The menu option that was selected or changed
 * @param selected True if the option was selected, false if it was only changed
 * @param value The setting value for this operation
 * @return true to go up a menu level, false to remain here
 */
bool danceMenuCb(const char* label, bool selected, uint32_t value, menu_t* menu)
{
    if (selected && str_exit == label)
    {
        // Exit to the main menu
        switchToSwadgeMode(&mainMenuMode);
    }
    else if (str_brightness == label)
    {
        setLedBrightnessSetting(value);
    }
    else if (str_split == label && danceState->dance->split != (bool)value)
    {
        portableDanceSetSplit(danceState->dance, (bool)value);
        removeAllItemsFromMenu(danceState->menu);
        setupMenu(label);
    }
    else if (str_speed == label)
    {
        portableDanceSetSpeed(danceState->dance, (int32_t)value, menu->title == str_wings);
    }
    else if ((str_pattern == label)
             && ((menu->title == str_wings && danceState->dance->wingDanceIndex != value)
                 || ((menu->title == str_body || menu->title == danceName) && danceState->dance->danceIndex != value)))
    {
        bool isWing      = menu->title == str_wings;
        uint8_t oldIndex = isWing ? danceState->dance->wingDanceIndex : danceState->dance->danceIndex;
        portableDanceSetByIndex(danceState->dance, value, isWing);

        const ledDance_t* oldDance = danceState->dance->dances[oldIndex].dance;
        const ledDance_t* newDance = danceState->dance->dances[value].dance;
        bool hadColorMenu          = oldDance->userColor;
        bool hasColorMenu          = newDance->userColor;
        if (hadColorMenu != hasColorMenu)
        {
            danceState->rebuildMenuAfterPatternChange = true;
        }
    }
    else if (str_useArgColor == label)
    {
        bool isWing     = menu->title == str_wing_color;
        bool wasEnabled = isWing ? danceState->dance->winguseArgColor : danceState->dance->useArgColor;
        if (isWing)
        {
            portableDanceSetWinguseArgColor(danceState->dance, (bool)value);
        }
        else
        {
            portableDanceSetuseArgColor(danceState->dance, (bool)value);
        }

        if (wasEnabled != (bool)value)
        {
            if (value)
            {
                addColorChannelSettings(menu, isWing ? danceState->dance->wingColor : danceState->dance->color);
            }
            else
            {
                removeSettingsItemFromMenu(menu, str_red);
                removeSettingsItemFromMenu(menu, str_green);
                removeSettingsItemFromMenu(menu, str_blue);
            }
        }
    }
    else if (str_red == label)
    {
        setDanceColorChannel(menu->title == str_wing_color, 16, 0x00FFFF, value);
    }
    else if (str_green == label)
    {
        setDanceColorChannel(menu->title == str_wing_color, 8, 0xFF00FF, value);
    }
    else if (str_blue == label)
    {
        setDanceColorChannel(menu->title == str_wing_color, 0, 0xFFFF00, value);
    }
    return false;
}

static void setDanceColorChannel(bool isWing, uint32_t shift, uint32_t preservedMask, uint32_t value)
{
    int32_t color = isWing ? danceState->dance->wingColor : danceState->dance->color;
    color         = (color & preservedMask) | ((value * 17) << shift);
    portableDanceSetColor(danceState->dance, color, isWing);
}

/**
 * @return The number of different dances
 */
uint8_t getNumDances(void)
{
    return ARRAY_SIZE(ledDances);
}

/**
 * Get a random number from a range.
 *
 * This isn't true-random, unless bound is a power of 2. But it's close enough?
 * The problem is that rand() returns a number between [0, 2^64), and the
 * size of the range may not be even divisible by bound
 *
 * For what it's worth, this is what Arduino's random() does. It lies!
 *
 * @param bound An upper bound of the random range to return
 * @return A number in the range [0,bound), which does not include bound
 */
uint32_t danceRand(uint32_t bound)
{
    if (bound == 0)
    {
        return 0;
    }
    return rand() % bound;
}

//==============================================================================
// ESP-NOW Functions
//==============================================================================

/**
 * @brief Receive an ESP-NOW packet. If the packet is a Swadgepass, it will be saved to NVM
 *
 * @param esp_now_info Information about the transmission, including The MAC addresses
 * @param data The received packet
 * @param len The length of the received packet
 * @param rssi The signal strength of the received packet
 */
static void danceEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len, int8_t rssi)
{
    receiveSwadgePass(esp_now_info, data, len, rssi);
    danceState->swadgePassCount++;
}

/**
 * @brief Callback when sending an ESP-NOW packet. This will keep the Swadge awake after transmission.
 *
 * @param mac_addr The MAC address which the data was sent to
 * @param status   The status of the transmission
 */
static void danceEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status)
{
    ESP_LOGI("ESPNOW", "danceEspNowSendCb %s (%d)",
             ESP_NOW_SEND_SUCCESS == status ? "ESP_NOW_SEND_SUCCESS" : "ESP_NOW_SEND_FAIL", status);

    if (ESP_NOW_SEND_SUCCESS == status)
    {
        // Stay awake for 700ms after transmitting
        danceState->listenTimer = 700000;
    }
}
