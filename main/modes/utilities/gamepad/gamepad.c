/**
 * @file gamepad.c
 *
 * There is a lot of confusion about how PC gamepad mappings work.
 *
 * As of writing, tinyusb's hid.h says this:
 *
 * \code{.c}
 * typedef struct TU_ATTR_PACKED
 * {
 *   int8_t  x;         ///< Delta x  movement of left analog-stick
 *   int8_t  y;         ///< Delta y  movement of left analog-stick
 *   int8_t  z;         ///< Delta z  movement of right analog-joystick
 *   int8_t  rz;        ///< Delta Rz movement of right analog-joystick
 *   int8_t  rx;        ///< Delta Rx movement of analog left trigger
 *   int8_t  ry;        ///< Delta Ry movement of analog right trigger
 *   uint8_t hat;       ///< Buttons mask for currently pressed buttons in the DPad/hat
 *   uint32_t buttons;  ///< Buttons mask for currently pressed buttons
 * } hid_gamepad_report_t;
 * \endcode
 *
 * These comments are incorrect, and I suspect it's because the bytes are
 * ordered (rz, rx, ry) rather than (rx, ry, rz). What it should be is:
 *
 * | Axis | Description | Struct Byte |
 * |------|-------------|-------------|
 * | 0    | L Stick X   | x           |
 * | 1    | L Stick Y   | y           |
 * | 2    | R Stick X   | z           |
 * | 3    | R Stick Y   | rx          |
 * | 4    | L Trigger   | ry          |
 * | 5    | R Trigger   | rz          |
 * | 6    | Hat X       | hat         |
 * | 7    | Hat Y       | hat         |
 *
 * On top of this, Steam seems to have a different interpretation of
 * gamepad data than other gamepad testers (https://gpadtester.com/,
 * jstest-gtk, etc.). Ignore Steam's gamepad tester. Remap the inputs in Steam.
 *
 * The Swadge can map the D-Pad to either L Stick, R Stick, or Hat.
 * The Swadge can map the touchpad to either L Stick, R Stick, or more buttons.
 * The Swadge can map the accelerometer to LR Triggers or nothing.
 */

//==============================================================================
// Includes
//==============================================================================

#include <stdlib.h>
#include <string.h>

#include "hdw-imu.h"
#include "tinyusb.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "touchTest.h"
#include "touchUtils.h"
#include "gamepad.h"
#include "mainMenu.h"
#include "settingsManager.h"
#include "swadge.h"

//==============================================================================
// Defines
//==============================================================================

#define Y_OFF 20

#define DPAD_BTN_RADIUS     16
#define DPAD_CLUSTER_RADIUS 45
#define DPAD_CLUSTER_Y_OFF  30

#define START_BTN_RADIUS 10
#define START_BTN_Y_OFF  50
#define START_BTN_SEP    2

#define AB_BTN_RADIUS 25
#define AB_BTN_Y_OFF  15
#define AB_BTN_Y_SEP  8
#define AB_BTN_SEP    2

#define ACCEL_BAR_HEIGHT 8
#define ACCEL_BAR_SEP    1
#define MAX_ACCEL_BAR_W  100

#if !defined(CONFIG_HARDWARE_FAIRY)
    #define TOUCHPAD_DIAM  80
    #define TOUCHPAD_Y_OFF 8
    #define TOUCHPAD_X_OFF 10
#endif

#define GP_NS_CENTERED 128

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    GAMEPAD_MENU,
    GAMEPAD_MAIN_GENERIC,
    GAMEPAD_MAIN_NS
} gamepadScreen_t;

typedef enum
{
    GAMEPAD_GENERIC,
    GAMEPAD_NS,
} gamepadType_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    font_t ibmFont;
    font_t logbookFont;

    menu_t* menu;
    menuZorldoRenderer_t* renderer;
    gamepadScreen_t screen;

    hid_gamepad_report_t gpState;
    hid_gamepad_ns_report_t gpNsState;

    uint16_t previousButtons;
    uint8_t previousHat;
    uint8_t bmpSlot;
    uint8_t previousHatsDrawn;

    uint8_t gamepadType;
    bool isPluggedIn;

    int64_t exitTimer;
} gamepad_t;

//==============================================================================
// Functions Prototypes
//==============================================================================

void gamepadEnterMode(void);
void gamepadExitMode(void);

void gamepadGenericMainLoop(int64_t elapsedUs);
void gamepadGenericButtonCb(buttonEvt_t* evt);
void gamepadGenericReportStateToHost(void);

void gamepadNsMainLoop(int64_t elapsedUs);
void gamepadNsButtonCb(buttonEvt_t* evt);
void gamepadNsReportStateToHost(void);

bool gamepadMainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu);
void gamepadMenuLoop(int64_t elapsedUs);
void gamepadStart(gamepadType_t type);

static void gp_backgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);

static const char* getButtonName(hid_gamepad_button_bm_t button);
static void drawLinearTouch(bool isNs);

//==============================================================================
// Variables
//==============================================================================

static const char str_pc[]              = "Computer";
static const char str_ns[]              = "Switch";
static const char str_accel_pc[]        = "Accel: ";
static const char str_touch_pc[]        = "Touch: ";
static const char str_dpad_mapping_pc[] = "D-Pad: ";
static const char str_touch_ns[]        = "Touch: ";
static const char str_dpad_mapping_ns[] = "D-Pad: ";
static const char str_exit[]            = "Exit";
static const char str_continue[]        = "Continue";
static const char str_confirm[]         = "Confirm";

static const char* const dpadMappingSettingsOptions[] = {"D-Pad", "Left Stick", "Right Stick"};

static const int32_t dpadMappingSettingsValues[]
    = {GAMEPAD_DPAD_NORMAL_SETTING, GAMEPAD_DPAD_L_STICK_SETTING, GAMEPAD_DPAD_R_STICK_SETTING};

static const char str_stick_intensity_ns[] = "D-Pad Stick Intensity";
static const char str_stick_intensity_pc[] = "D-Pad Stick Intensity";

static const int32_t accelSettingsValues[] = {0, 1};

static const char* const accelSettingsOptions[] = {
    "Off",
    "On",
};

#if !defined(CONFIG_HARDWARE_FAIRY)

static const int32_t touchSettingsValues[]
    = {GAMEPAD_TOUCH_MORE_BUTTONS_SETTING, GAMEPAD_TOUCH_L_STICK_SETTING, GAMEPAD_TOUCH_R_STICK_SETTING};

static const char* const touchSettingsOptions[] = {
    "More Buttons",
    "Stick L",
    "Stick R",
};

static const char str_stick_recenter_ns[] = "Touch Stick Recenter: ";
static const char str_stick_recenter_pc[] = "Touch Stick Recenter: ";

static const char* const touchStickRecenterSettingsOptions[] = {"Off", "On"};

static const int32_t touchStickRecenterSettingsValues[] = {0, 1};

#endif

gamepad_t* gamepad;

swadgeMode_t gamepadMode = {
    .modeName                 = "Gamepad",
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = true,
    .usesAccelerometer        = true,
    .usesThermometer          = false,
    .overrideSelectBtn        = true,
    .fnEnterMode              = gamepadEnterMode,
    .fnExitMode               = gamepadExitMode,
    .fnMainLoop               = gamepadMenuLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = gp_backgroundDrawCallback,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,

};

/// @brief  Switch Descriptor
static const tusb_desc_device_t nsDescriptor = {
    .bLength            = 18U,
    .bDescriptorType    = 1,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = 64,
    .idVendor           = 0x0f0d,
    .idProduct          = 0x0092,
    .bcdDevice          = 0x0100,
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01,
};

/// @brief PC string Descriptor
static const char* hid_string_descriptor[5] = {
    // array of pointer to string descriptors
    (char[]){0x09, 0x04},   // 0: is supported language is English (0x0409)
    "Magfest",              // 1: Manufacturer
    "Swadge Controller",    // 2: Product
    "123456",               // 3: Serials
    "Swadge HID interface", // 4: HID
};

/// @brief PC report Descriptor
static const uint8_t hid_report_descriptor[] = {TUD_HID_REPORT_DESC_GAMEPAD()};

/// @brief PC Config Descriptor
static const uint8_t hid_configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1,                                                        // Configuration number
                          1,                                                        // interface count
                          0,                                                        // string index
                          (TUD_CONFIG_DESC_LEN + (CFG_TUD_HID * TUD_HID_DESC_LEN)), // total length
                          TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP,                       // attribute
                          100),                                                     // power in mA

    TUD_HID_DESCRIPTOR(0,                             // Interface number
                       4,                             // string index
                       false,                         // boot protocol
                       sizeof(hid_report_descriptor), // report descriptor len
                       0x81,                          // EP In address
                       16,                            // size
                       10),                           // polling interval
};

/// @brief PC tusb configuration
static const tinyusb_config_t pc_tusb_cfg = {
    .device_descriptor        = NULL,
    .string_descriptor        = hid_string_descriptor,
    .external_phy             = false,
    .configuration_descriptor = hid_configuration_descriptor,
};

// @brief Switch report descriptor by touchgadget
uint8_t const switch_hid_report_descriptor[] = {
    // Gamepad for Nintendo Switch
    // 14 buttons, 1 8-way dpad, 2 analog sticks (4 axes)
    0x05, 0x01,       // Usage Page (Generic Desktop Ctrls)
    0x09, 0x05,       // Usage (Game Pad)
    0xA1, 0x01,       // Collection (Application)
    0x15, 0x00,       //   Logical Minimum (0)
    0x25, 0x01,       //   Logical Maximum (1)
    0x35, 0x00,       //   Physical Minimum (0)
    0x45, 0x01,       //   Physical Maximum (1)
    0x75, 0x01,       //   Report Size (1)
    0x95, 0x0E,       //   Report Count (14)
    0x05, 0x09,       //   Usage Page (Button)
    0x19, 0x01,       //   Usage Minimum (0x01)
    0x29, 0x0E,       //   Usage Maximum (0x0E)
    0x81, 0x02,       //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x02,       //   Report Count (2)
    0x81, 0x01,       //   Input (Const,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x05, 0x01,       //   Usage Page (Generic Desktop Ctrls)
    0x25, 0x07,       //   Logical Maximum (7)
    0x46, 0x3B, 0x01, //   Physical Maximum (315)
    0x75, 0x04,       //   Report Size (4)
    0x95, 0x01,       //   Report Count (1)
    0x65, 0x14,       //   Unit (System: English Rotation, Length: Centimeter)
    0x09, 0x39,       //   Usage (Hat switch)
    0x81, 0x42,       //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,Null State)
    0x65, 0x00,       //   Unit (None)
    0x95, 0x01,       //   Report Count (1)
    0x81, 0x01,       //   Input (Const,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x26, 0xFF, 0x00, //   Logical Maximum (255)
    0x46, 0xFF, 0x00, //   Physical Maximum (255)
    0x09, 0x30,       //   Usage (X)
    0x09, 0x31,       //   Usage (Y)
    0x09, 0x32,       //   Usage (Z)
    0x09, 0x35,       //   Usage (Rz)
    0x75, 0x08,       //   Report Size (8)
    0x95, 0x04,       //   Report Count (4)
    0x81, 0x02,       //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,       //   Report Size (8)
    0x95, 0x01,       //   Report Count (1)
    0x81, 0x01,       //   Input (Const,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,             // End Collection
};

// @brief  Switch tusb configuration
static const tinyusb_config_t ns_tusb_cfg = {
    .device_descriptor        = &nsDescriptor,
    .string_descriptor        = NULL,
    .external_phy             = false,
    .configuration_descriptor = hid_configuration_descriptor,
};

static const uint32_t linearTouchMap[2][4] = {
    {
        GAMEPAD_BUTTON_Y,
        GAMEPAD_BUTTON_TL,
        GAMEPAD_BUTTON_TL2,
        GAMEPAD_BUTTON_THUMBL,
    },
    {
        GAMEPAD_BUTTON_X,
        GAMEPAD_BUTTON_TR,
        GAMEPAD_BUTTON_TR2,
        GAMEPAD_BUTTON_THUMBR,
    },
};

static const uint32_t linearTouchMapNs[2][4] = {
    {
        GAMEPAD_NS_BUTTON_Y,
        GAMEPAD_NS_BUTTON_TL,
        GAMEPAD_NS_BUTTON_TL2,
        GAMEPAD_NS_BUTTON_THUMBL,
    },
    {
        GAMEPAD_NS_BUTTON_X,
        GAMEPAD_NS_BUTTON_TR,
        GAMEPAD_NS_BUTTON_TR2,
        GAMEPAD_NS_BUTTON_THUMBR,
    },
};

static const char* linearTouchText[2][4] = {
    {
        "Y",
        "L1",
        "L2",
        "L3",
    },
    {
        "X",
        "R1",
        "R2",
        "R3",
    },
};

//==============================================================================
// Functions
//==============================================================================

/**
 * Enter the gamepad mode, allocate memory, initialize USB
 */
void gamepadEnterMode(void)
{
    // Disable speaker for gamepad
    setDacShutdown(true);

    // Allocate and zero memory
    gamepad = (gamepad_t*)heap_caps_calloc(1, sizeof(gamepad_t), MALLOC_CAP_8BIT);

    // Load the fonts
    loadFont(LOGBOOK_FONT, &(gamepad->logbookFont), false);
    loadFont(IBM_VGA_8_FONT, &(gamepad->ibmFont), false);

    // Initialize menu
    gamepad->menu = initMenu(gamepadMode.modeName, gamepadMainMenuCb);

    gamepad->menu = startSubMenu(gamepad->menu, str_ns);
    addSingleItemToMenu(gamepad->menu, str_continue);
    addSettingsOptionsItemToMenu(gamepad->menu, str_dpad_mapping_ns, dpadMappingSettingsOptions,
                                 dpadMappingSettingsValues, ARRAY_SIZE(dpadMappingSettingsValues),
                                 getGamepadNsDpadSettingBounds(), getGamepadNsDpadSetting());
    addSettingsItemToMenu(gamepad->menu, str_stick_intensity_ns, getGamepadNsDpadStickIntensitySettingBounds(),
                          getGamepadNsDpadStickIntensitySetting());

#if !defined(CONFIG_HARDWARE_FAIRY)
    addSettingsOptionsItemToMenu(gamepad->menu, str_touch_ns, touchSettingsOptions, touchSettingsValues,
                                 ARRAY_SIZE(touchSettingsOptions), getGamepadNsTouchSettingBounds(),
                                 getGamepadNsTouchSetting());
    addSettingsOptionsItemToMenu(gamepad->menu, str_stick_recenter_ns, touchStickRecenterSettingsOptions,
                                 touchStickRecenterSettingsValues, ARRAY_SIZE(touchStickRecenterSettingsOptions),
                                 getGamepadNsTouchStickRecenterSettingBounds(),
                                 getGamepadNsTouchStickRecenterSetting());
#endif
    gamepad->menu = endSubMenu(gamepad->menu);

    gamepad->menu = startSubMenu(gamepad->menu, str_pc);
    addSingleItemToMenu(gamepad->menu, str_continue);
    addSettingsOptionsItemToMenu(gamepad->menu, str_dpad_mapping_pc, dpadMappingSettingsOptions,
                                 dpadMappingSettingsValues, ARRAY_SIZE(dpadMappingSettingsValues),
                                 getGamepadPcDpadSettingBounds(), getGamepadPcDpadSetting());
    addSettingsItemToMenu(gamepad->menu, str_stick_intensity_pc, getGamepadPcDpadStickIntensitySettingBounds(),
                          getGamepadPcDpadStickIntensitySetting());
#if !defined(CONFIG_HARDWARE_FAIRY)
    addSettingsOptionsItemToMenu(gamepad->menu, str_touch_pc, touchSettingsOptions, touchSettingsValues,
                                 ARRAY_SIZE(touchSettingsOptions), getGamepadPcTouchSettingBounds(),
                                 getGamepadPcTouchSetting());
    addSettingsOptionsItemToMenu(gamepad->menu, str_stick_recenter_pc, touchStickRecenterSettingsOptions,
                                 touchStickRecenterSettingsValues, ARRAY_SIZE(touchStickRecenterSettingsOptions),
                                 getGamepadPcTouchStickRecenterSettingBounds(),
                                 getGamepadPcTouchStickRecenterSetting());
#endif
    addSettingsOptionsItemToMenu(gamepad->menu, str_accel_pc, accelSettingsOptions, accelSettingsValues,
                                 ARRAY_SIZE(accelSettingsOptions), getGamepadPcAccelSettingBounds(),
                                 getGamepadPcAccelSetting());
    gamepad->menu = endSubMenu(gamepad->menu);

    gamepad->menu = startSubMenu(gamepad->menu, str_exit);
    addSingleItemToMenu(gamepad->menu, str_confirm);
    gamepad->menu = endSubMenu(gamepad->menu);

    // Initialize menu renderer
    gamepad->renderer         = initMenuZorldoRenderer(NULL, NULL);
    gamepad->renderer->ledsOn = false;

    // Set up the IMU
    accelSetRegistersAndReset();
}

/**
 * Exit the gamepad mode and free memory
 */
void gamepadExitMode(void)
{
    deinitMenu(gamepad->menu);
    deinitMenuZorldoRenderer(gamepad->renderer);
    freeFont(&(gamepad->logbookFont));
    freeFont(&(gamepad->ibmFont));

    heap_caps_free(gamepad);
}

bool gamepadMainMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu)
{
    if (selected)
    {
        if (label == str_pc)
        {
            gamepadStart(GAMEPAD_GENERIC);
            // gamepad->screen = GAMEPAD_MAIN_GENERIC;
            return false;
        }
        else if (label == str_ns)
        {
            gamepadStart(GAMEPAD_NS);
            // gamepad->screen = GAMEPAD_MAIN_NS;
            return false;
        }
        else if (label == str_confirm)
        {
            // Exit to main menu
            switchToSwadgeMode(&mainMenuMode);
            return false;
        }
        else if (label == str_continue)
        {
            switch (gamepad->gamepadType)
            {
                case GAMEPAD_NS:
                    gamepad->screen = GAMEPAD_MAIN_NS;
                    return false;
                case GAMEPAD_GENERIC:
                default:
                    gamepad->screen = GAMEPAD_MAIN_GENERIC;
                    return false;
            }
        }
    }
    else
    {
        if (label == str_touch_ns)
        {
            setGamepadNsTouchSetting(settingVal);
        }
        else if (label == str_dpad_mapping_ns)
        {
            setGamepadNsDpadSetting(settingVal);
        }
        else if (label == str_stick_intensity_ns)
        {
            setGamepadNsDpadStickIntensitySetting(settingVal);
        }
#if !defined(CONFIG_HARDWARE_FAIRY)
        else if (label == str_stick_recenter_ns)
        {
            setGamepadNsTouchStickRecenterSetting(settingVal);
        }
#endif
        else if (label == str_accel_pc)
        {
            setGamepadPcAccelSetting(settingVal);
        }
        else if (label == str_touch_pc)
        {
            setGamepadPcTouchSetting(settingVal);
        }
        else if (label == str_dpad_mapping_pc)
        {
            setGamepadPcDpadSetting(settingVal);
        }
        else if (label == str_stick_intensity_pc)
        {
            setGamepadPcDpadStickIntensitySetting(settingVal);
        }
#if !defined(CONFIG_HARDWARE_FAIRY)
        else if (label == str_stick_recenter_pc)
        {
            setGamepadPcTouchStickRecenterSetting(settingVal);
        }
#endif
    }
    return false;
}

void gamepadStart(gamepadType_t type)
{
    gamepad->gamepadType = type;

    if (gamepad->gamepadType == GAMEPAD_NS)
    {
        initTusb(&ns_tusb_cfg, switch_hid_report_descriptor);
    }
    else
    {
        // Unused code for unique HID serials
        // If there are device conflicts with 2+ Swadges, uncomment and figure out if we need to convert the MAC to
        // alphanumeric
        // const uint8_t macBytes = 6;
        // uint8_t mac[macBytes];
        // if (ESP_OK == getMacAddrNvs(mac))
        // {
        //     memcpy(&hid_string_descriptor[3], mac, macBytes);
        // }
        initTusb(&pc_tusb_cfg, hid_report_descriptor);
    }

    gamepad->gpNsState.x  = GP_NS_CENTERED;
    gamepad->gpNsState.y  = GP_NS_CENTERED;
    gamepad->gpNsState.rx = GP_NS_CENTERED;
    gamepad->gpNsState.ry = GP_NS_CENTERED;

    led_t leds[CONFIG_NUM_LEDS];
    memset(leds, 0, sizeof(leds));
    setLeds(leds, CONFIG_NUM_LEDS);

    setFrameRateUs(16666);
    // setFrameRateUs(8333);
}

/**
 * Call the appropriate main loop function for the screen being displayed
 *
 * @param elapsedUd Time.deltaTime
 */
void gamepadMenuLoop(int64_t elapsedUs)
{
    buttonEvt_t evt      = {0};
    bool eventsProcessed = false;

    switch (gamepad->screen)
    {
        case GAMEPAD_MENU:
        {
            while (checkButtonQueueWrapper(&evt))
            {
                gamepad->menu = menuButton(gamepad->menu, evt);
            }
            drawMenuZorldo(gamepad->menu, gamepad->renderer, elapsedUs);
            break;
        }
        case GAMEPAD_MAIN_GENERIC:
        {
            while (checkButtonQueueWrapper(&evt))
            {
                gamepadGenericButtonCb(&evt);
                eventsProcessed = true;
            }

            if (!eventsProcessed)
            {
                gamepadGenericReportStateToHost();
            }

            gamepadGenericMainLoop(elapsedUs);
            break;
        }
        case GAMEPAD_MAIN_NS:
        {
            while (checkButtonQueueWrapper(&evt))
            {
                gamepadNsButtonCb(&evt);
                eventsProcessed = true;
            }

            if (!eventsProcessed)
            {
                gamepadNsReportStateToHost();
            }

            gamepadNsMainLoop(elapsedUs);
            break;
        }
            // No wifi mode stuff
    }

    accelIntegrate();
}

/**
 * Draw the gamepad state to the display when it changes
 *
 * @param elapsedUs unused
 */
void gamepadNsMainLoop(int64_t elapsedUs __attribute__((unused)))
{
    // Check if plugged in or not
    if (tud_ready() != gamepad->isPluggedIn)
    {
        gamepad->isPluggedIn = tud_ready();
    }

    if (gamepad->exitTimer > 0)
    {
        gamepad->exitTimer += elapsedUs;
        int16_t numPx = (gamepad->exitTimer * TFT_WIDTH) / EXIT_TIME_US;
        fillDisplayArea(0, TFT_HEIGHT - 10, numPx, TFT_HEIGHT, c333);

        if (gamepad->exitTimer > EXIT_TIME_US)
        {
            gamepad->screen    = GAMEPAD_MENU;
            gamepad->exitTimer = 0;
        }
    }

    // Always Draw some reminder text, centered
    const char reminderText[] = "Menu + Pause for Options";
    int16_t tWidth            = textWidth(&gamepad->ibmFont, reminderText);
    drawText(&gamepad->ibmFont, c555, reminderText, (TFT_WIDTH - tWidth) >> 1, 10);

    // Draw button combo text, centered
    const char captureText[] = "Down + Select:  Capture";
    tWidth                   = textWidth(&gamepad->ibmFont, captureText);
    int16_t textX            = (TFT_WIDTH - tWidth) / 2;
    int16_t afterText
        = drawText(&gamepad->ibmFont, c555, captureText, textX, TFT_HEIGHT - gamepad->ibmFont.height * 2 - 12);

    const char homeText1[] = "Down + Start:";
    drawText(&gamepad->ibmFont, c555, homeText1, textX, TFT_HEIGHT - gamepad->ibmFont.height - 10);

    const char* homeText2 = getButtonName(GAMEPAD_NS_BUTTON_HOME);
    tWidth                = textWidth(&gamepad->ibmFont, homeText2);
    drawText(&gamepad->ibmFont, c555, homeText2, afterText - tWidth - 1, TFT_HEIGHT - gamepad->ibmFont.height - 10);

    // If it's plugged in, draw buttons
    if (gamepad->isPluggedIn)
    {
        // Helper function pointer
        void (*drawFunc)(int, int, int, paletteColor_t);

        // A list of all the hat directions, in order
        static const uint8_t hatDirs[] = {
            GAMEPAD_NS_HAT_UP,   GAMEPAD_NS_HAT_UP_RIGHT,  GAMEPAD_NS_HAT_RIGHT, GAMEPAD_NS_HAT_DOWN_RIGHT,
            GAMEPAD_NS_HAT_DOWN, GAMEPAD_NS_HAT_DOWN_LEFT, GAMEPAD_NS_HAT_LEFT,  GAMEPAD_NS_HAT_UP_LEFT,
        };

        // For each hat direction
#if defined(CONFIG_HARDWARE_PULSE)
        uint8_t hatsDrawn = 0;
#endif
        for (uint8_t i = 0; i < ARRAY_SIZE(hatDirs); i++)
        {
            // The degree around the cluster
            int16_t deg = i * 45;
            // The center of the cluster
            int16_t xc = TFT_WIDTH / 4;
            int16_t yc = (TFT_HEIGHT / 2) - DPAD_CLUSTER_Y_OFF + Y_OFF;
            // Draw the button around the cluster
            xc += ((getSin1024(deg) * DPAD_CLUSTER_RADIUS) / 1024);
            yc += ((-getCos1024(deg) * DPAD_CLUSTER_RADIUS) / 1024);

            bool isPressed = false;
            switch (getGamepadNsDpadSetting())
            {
                case GAMEPAD_DPAD_NORMAL_SETTING:
                {
                    isPressed = (gamepad->gpNsState.hat == hatDirs[i]);
                    break;
                }
                case GAMEPAD_DPAD_L_STICK_SETTING:
                case GAMEPAD_DPAD_R_STICK_SETTING:
                {
                    switch (hatDirs[i])
                    {
                        case GAMEPAD_NS_HAT_UP:
                        {
                            isPressed
                                = (GP_NS_CENTERED == gamepad->gpNsState.x) && (GP_NS_CENTERED > gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_UP_RIGHT:
                        {
                            isPressed
                                = (GP_NS_CENTERED < gamepad->gpNsState.x) && (GP_NS_CENTERED > gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_RIGHT:
                        {
                            isPressed
                                = (GP_NS_CENTERED < gamepad->gpNsState.x) && (GP_NS_CENTERED == gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_DOWN_RIGHT:
                        {
                            isPressed
                                = (GP_NS_CENTERED < gamepad->gpNsState.x) && (GP_NS_CENTERED < gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_DOWN:
                        {
                            isPressed
                                = (GP_NS_CENTERED == gamepad->gpNsState.x) && (GP_NS_CENTERED < gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_DOWN_LEFT:
                        {
                            isPressed
                                = (GP_NS_CENTERED > gamepad->gpNsState.x) && (GP_NS_CENTERED < gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_LEFT:
                        {
                            isPressed
                                = (GP_NS_CENTERED > gamepad->gpNsState.x) && (GP_NS_CENTERED == gamepad->gpNsState.y);
                            break;
                        }
                        case GAMEPAD_NS_HAT_UP_LEFT:
                        {
                            isPressed
                                = (GP_NS_CENTERED > gamepad->gpNsState.x) && (GP_NS_CENTERED > gamepad->gpNsState.y);
                            break;
                        }
                    }
                    break;
                }
            }

#if defined(CONFIG_HARDWARE_PULSE)
            if (isPressed)
            {
                hatsDrawn |= (1 << i);
            }
#endif
            drawFunc = isPressed ? &drawCircleFilled : &drawCircle;
            drawFunc(xc, yc, DPAD_BTN_RADIUS, c551);
        }

        // Select button
        drawFunc = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_MINUS) ? &drawCircleFilled : &drawCircle;

        int16_t x = (TFT_WIDTH / 2) - START_BTN_RADIUS - START_BTN_SEP;
        int16_t y = ((3 * TFT_WIDTH) / 4) - START_BTN_Y_OFF + Y_OFF;
        drawFunc(x, y, START_BTN_RADIUS, c333);

        const char* buttonName = getButtonName(GAMEPAD_NS_BUTTON_MINUS);
        drawText(&gamepad->ibmFont, c444, buttonName, x - textWidth(&gamepad->ibmFont, buttonName) / 2,
                 y - gamepad->ibmFont.height / 2);

        // Start button
        drawFunc = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_PLUS) ? &drawCircleFilled : &drawCircle;

        x = (TFT_WIDTH / 2) + START_BTN_RADIUS + START_BTN_SEP;
        drawFunc(x, y, START_BTN_RADIUS, c333);

        buttonName = getButtonName(GAMEPAD_NS_BUTTON_PLUS);
        drawText(&gamepad->ibmFont, c444, buttonName, x - textWidth(&gamepad->ibmFont, buttonName) / 2,
                 y - gamepad->ibmFont.height / 2);

        // Button A
        drawFunc = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_A) ? &drawCircleFilled : &drawCircle;

        drawFunc(((3 * TFT_WIDTH) / 4) + AB_BTN_RADIUS + AB_BTN_SEP,
                 (TFT_HEIGHT / 4) - AB_BTN_Y_SEP - AB_BTN_Y_OFF + Y_OFF, AB_BTN_RADIUS, c243);

        // Button B
        drawFunc = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_B) ? &drawCircleFilled : &drawCircle;

        drawFunc(((3 * TFT_WIDTH) / 4) - AB_BTN_RADIUS - AB_BTN_SEP,
                 (TFT_HEIGHT / 4) + AB_BTN_Y_SEP - AB_BTN_Y_OFF + Y_OFF, AB_BTN_RADIUS, c401);

#if defined(CONFIG_HARDWARE_FAIRY)

        drawLinearTouch(true);

#else

        // Draw touch pad
        int16_t tBarX = TFT_WIDTH - TOUCHPAD_DIAM / 2 - TOUCHPAD_X_OFF;

        bool touched;
        int32_t phi, r, intensity;
        touched = getTouchJoystick(&phi, &r, &intensity);

        if (!touched)
        {
            phi       = 0;
            r         = 0;
            intensity = 0;
        }

        gamepadTouch_t touchSetting = getGamepadNsTouchSetting();
        switch (touchSetting)
        {
            default:
                touchDrawVector(&gamepad->ibmFont, "", c333, tBarX, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF,
                                TOUCHPAD_DIAM / 2, touched, phi, r);
                break;
            case GAMEPAD_TOUCH_MORE_BUTTONS_SETTING:
                touchDrawCircle(&gamepad->ibmFont, "", tBarX, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF,
                                TOUCHPAD_DIAM / 2, 8, false, touched, getTouchJoystickZones(phi, r, false, true));
                drawText(&gamepad->ibmFont, c444, "ZL+ZR", tBarX - 19, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 30);
                drawText(&gamepad->ibmFont, c444, "ZR", tBarX + 16, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 16);
                drawText(&gamepad->ibmFont, c444, "ZL", tBarX - 28, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 16);
                drawText(&gamepad->ibmFont, c444, "X", tBarX + 26, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 6);
                drawText(&gamepad->ibmFont, c444, "Y", tBarX - 32, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 6);
                drawText(&gamepad->ibmFont, c444, "R", tBarX + 20, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 24);
                drawText(&gamepad->ibmFont, c444, "L", tBarX - 24, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 24);
                drawText(&gamepad->ibmFont, c444, "L+R", tBarX - 11, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 36);
                break;
        }
#endif

        // Here is where I would put NS accel handling code... if I had any!

        // Display controller state on Eye LED arrays
#if defined(CONFIG_HARDWARE_PULSE)
        uint8_t bitmap[EYE_LED_H][EYE_LED_W] = {0};
        uint8_t btnBrightness                = 0;

        // Only draw when there's a change
        if (hatsDrawn != gamepad->previousHatsDrawn || gamepad->gpNsState.buttons != gamepad->previousButtons)
        {
            gamepad->previousHatsDrawn = hatsDrawn;

            bitmap[5][0]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_TL) ? EYE_LED_BRIGHT : 0;
            bitmap[5][5]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_TL2) ? EYE_LED_BRIGHT : 0;
            bitmap[5][6]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_TR2) ? EYE_LED_BRIGHT : 0;
            bitmap[5][11] = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_TR) ? EYE_LED_BRIGHT : 0;

            bitmap[0][0]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_CAPTURE) ? EYE_LED_BRIGHT : 0;
            bitmap[0][5]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_MINUS) ? EYE_LED_BRIGHT : 0;
            bitmap[0][6]  = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_PLUS) ? EYE_LED_BRIGHT : 0;
            bitmap[0][11] = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_HOME) ? EYE_LED_BRIGHT : 0;

            btnBrightness = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_X) ? EYE_LED_BRIGHT : 0;
            bitmap[5][8]  = btnBrightness;
            bitmap[5][9]  = btnBrightness;
            bitmap[4][8]  = btnBrightness;
            bitmap[4][9]  = btnBrightness;

            btnBrightness = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_A) ? EYE_LED_BRIGHT : 0;
            bitmap[3][10] = btnBrightness;
            bitmap[3][11] = btnBrightness;
            bitmap[2][10] = btnBrightness;
            bitmap[2][11] = btnBrightness;

            btnBrightness = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_B) ? EYE_LED_BRIGHT : 0;
            bitmap[1][8]  = btnBrightness;
            bitmap[1][9]  = btnBrightness;
            bitmap[0][8]  = btnBrightness;
            bitmap[0][9]  = btnBrightness;

            btnBrightness = (gamepad->gpNsState.buttons & GAMEPAD_NS_BUTTON_Y) ? EYE_LED_BRIGHT : 0;
            bitmap[3][6]  = btnBrightness;
            bitmap[3][7]  = btnBrightness;
            bitmap[2][6]  = btnBrightness;
            bitmap[2][7]  = btnBrightness;

            if (hatsDrawn
                & ((1 << (GAMEPAD_NS_HAT_UP)) | (1 << (GAMEPAD_NS_HAT_UP_LEFT)) | (1 << (GAMEPAD_NS_HAT_UP_RIGHT))))
            {
                bitmap[5][2] = EYE_LED_BRIGHT;
                bitmap[5][3] = EYE_LED_BRIGHT;
                bitmap[4][2] = EYE_LED_BRIGHT;
                bitmap[4][3] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_NS_HAT_RIGHT)) | (1 << (GAMEPAD_NS_HAT_UP_RIGHT))
                   | (1 << (GAMEPAD_NS_HAT_DOWN_RIGHT))))
            {
                bitmap[3][4] = EYE_LED_BRIGHT;
                bitmap[3][5] = EYE_LED_BRIGHT;
                bitmap[2][4] = EYE_LED_BRIGHT;
                bitmap[2][5] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_NS_HAT_DOWN)) | (1 << (GAMEPAD_NS_HAT_DOWN_RIGHT))
                   | (1 << (GAMEPAD_NS_HAT_DOWN_LEFT))))
            {
                bitmap[1][2] = EYE_LED_BRIGHT;
                bitmap[1][3] = EYE_LED_BRIGHT;
                bitmap[0][2] = EYE_LED_BRIGHT;
                bitmap[0][3] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_NS_HAT_LEFT)) | (1 << (GAMEPAD_NS_HAT_UP_LEFT)) | (1 << (GAMEPAD_NS_HAT_DOWN_LEFT))))
            {
                bitmap[3][0] = EYE_LED_BRIGHT;
                bitmap[3][1] = EYE_LED_BRIGHT;
                bitmap[2][0] = EYE_LED_BRIGHT;
                bitmap[2][1] = EYE_LED_BRIGHT;
            }

            // Write and select the bitmap to an unused slot
            ch32v003WriteBitmap(gamepad->bmpSlot, bitmap);
            ch32v003SelectBitmap(gamepad->bmpSlot);

            // Set up the next slot for the next frame
            gamepad->bmpSlot = (gamepad->bmpSlot + 1) % CH32V003_MAX_IMAGE_SLOTS;

            // Save current state as new "previous" for stable eye drawing.
            gamepad->previousButtons = gamepad->gpNsState.buttons;
            gamepad->previousHat     = gamepad->gpNsState.hat;
        }
#endif

        // Send state to host
        // gamepadNsReportStateToHost();
    }
    else
    {
        // If it's not plugged in, give a hint
        const char* plugInText = "Plug USB-C into Switch please!";

        tWidth = textWidth(&gamepad->ibmFont, plugInText);
        drawText(&gamepad->ibmFont, c555, plugInText, (TFT_WIDTH - tWidth) / 2,
                 (TFT_HEIGHT - gamepad->ibmFont.height) / 2);
    }
}

/**
 * Draw the gamepad state to the display when it changes
 *
 * @param elapsedUs unused
 */
void gamepadGenericMainLoop(int64_t elapsedUs __attribute__((unused)))
{
    // Check if plugged in or not
    if (tud_ready() != gamepad->isPluggedIn)
    {
        gamepad->isPluggedIn = tud_ready();
    }

    if (gamepad->exitTimer > 0)
    {
        gamepad->exitTimer += elapsedUs;
        int16_t numPx = (gamepad->exitTimer * TFT_WIDTH) / EXIT_TIME_US;
        fillDisplayArea(0, TFT_HEIGHT - 10, numPx, TFT_HEIGHT, c333);

        if (gamepad->exitTimer > EXIT_TIME_US)
        {
            gamepad->screen    = GAMEPAD_MENU;
            gamepad->exitTimer = 0;
        }
    }

    // Always Draw some reminder text, centered
    const char reminderText[] = "Menu + Pause for Options";
    int16_t tWidth            = textWidth(&gamepad->ibmFont, reminderText);
    drawText(&gamepad->ibmFont, c555, reminderText, (TFT_WIDTH - tWidth) >> 1, 10);

    // If it's plugged in, draw buttons
    if (gamepad->isPluggedIn)
    {
        // Helper function pointer
        void (*drawFunc)(int, int, int, paletteColor_t);

        // A list of all the hat directions, in order
        static const uint8_t hatDirs[] = {
            GAMEPAD_HAT_UP,   GAMEPAD_HAT_UP_RIGHT,  GAMEPAD_HAT_RIGHT, GAMEPAD_HAT_DOWN_RIGHT,
            GAMEPAD_HAT_DOWN, GAMEPAD_HAT_DOWN_LEFT, GAMEPAD_HAT_LEFT,  GAMEPAD_HAT_UP_LEFT,
        };

        // For each hat direction
#if defined(CONFIG_HARDWARE_PULSE)
        uint8_t hatsDrawn = 0;
#endif
        for (uint8_t i = 0; i < ARRAY_SIZE(hatDirs); i++)
        {
            // The degree around the cluster
            int16_t deg = i * 45;
            // The center of the cluster
            int16_t xc = TFT_WIDTH / 4;
            int16_t yc = (TFT_HEIGHT / 2) - DPAD_CLUSTER_Y_OFF + Y_OFF;
            // Draw the button around the cluster
            xc += ((getSin1024(deg) * DPAD_CLUSTER_RADIUS) / 1024);
            yc += ((-getCos1024(deg) * DPAD_CLUSTER_RADIUS) / 1024);

            bool isPressed = false;
            switch (getGamepadPcDpadSetting())
            {
                case GAMEPAD_DPAD_NORMAL_SETTING:
                {
                    isPressed = (gamepad->gpState.hat == hatDirs[i]);
                    break;
                }
                case GAMEPAD_DPAD_L_STICK_SETTING:
                case GAMEPAD_DPAD_R_STICK_SETTING:
                {
                    switch (hatDirs[i])
                    {
                        case GAMEPAD_HAT_UP:
                        {
                            isPressed = (0 == gamepad->gpState.x) && (0 > gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_UP_RIGHT:
                        {
                            isPressed = (0 < gamepad->gpState.x) && (0 > gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_RIGHT:
                        {
                            isPressed = (0 < gamepad->gpState.x) && (0 == gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_DOWN_RIGHT:
                        {
                            isPressed = (0 < gamepad->gpState.x) && (0 < gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_DOWN:
                        {
                            isPressed = (0 == gamepad->gpState.x) && (0 < gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_DOWN_LEFT:
                        {
                            isPressed = (0 > gamepad->gpState.x) && (0 < gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_LEFT:
                        {
                            isPressed = (0 > gamepad->gpState.x) && (0 == gamepad->gpState.y);
                            break;
                        }
                        case GAMEPAD_HAT_UP_LEFT:
                        {
                            isPressed = (0 > gamepad->gpState.x) && (0 > gamepad->gpState.y);
                            break;
                        }
                    }
                    break;
                }
            }

#if defined(CONFIG_HARDWARE_PULSE)
            if (isPressed)
            {
                hatsDrawn |= (1 << i);
            }
#endif
            drawFunc = isPressed ? &drawCircleFilled : &drawCircle;
            drawFunc(xc, yc, DPAD_BTN_RADIUS, c551);
        }

        // Select button
        drawFunc = (gamepad->gpState.buttons & GAMEPAD_BUTTON_SELECT) ? &drawCircleFilled : &drawCircle;

        int16_t x = (TFT_WIDTH / 2) - START_BTN_RADIUS - START_BTN_SEP;
        int16_t y = ((3 * TFT_WIDTH) / 4) - START_BTN_Y_OFF + Y_OFF;
        drawFunc(x, y, START_BTN_RADIUS, c333);

        // Start button
        drawFunc = (gamepad->gpState.buttons & GAMEPAD_BUTTON_START) ? &drawCircleFilled : &drawCircle;

        x = (TFT_WIDTH / 2) + START_BTN_RADIUS + START_BTN_SEP;
        drawFunc(x, y, START_BTN_RADIUS, c333);

        // Button A
        drawFunc = (gamepad->gpState.buttons & GAMEPAD_BUTTON_B) ? &drawCircleFilled : &drawCircle;

        drawFunc(((3 * TFT_WIDTH) / 4) + AB_BTN_RADIUS + AB_BTN_SEP,
                 (TFT_HEIGHT / 4) - AB_BTN_Y_SEP - AB_BTN_Y_OFF + Y_OFF, AB_BTN_RADIUS, c243);

        // Button B
        drawFunc = (gamepad->gpState.buttons & GAMEPAD_BUTTON_A) ? &drawCircleFilled : &drawCircle;

        drawFunc(((3 * TFT_WIDTH) / 4) - AB_BTN_RADIUS - AB_BTN_SEP,
                 (TFT_HEIGHT / 4) + AB_BTN_Y_SEP - AB_BTN_Y_OFF + Y_OFF, AB_BTN_RADIUS, c401);

#if defined(CONFIG_HARDWARE_FAIRY)

        drawLinearTouch(false);

#else
        // Draw touch pad
        int16_t tBarX = TFT_WIDTH - TOUCHPAD_DIAM / 2 - TOUCHPAD_X_OFF;

        bool touched;
        int32_t phi, r, intensity;
        touched = getTouchJoystick(&phi, &r, &intensity);

        if (!touched)
        {
            phi       = 0;
            r         = 0;
            intensity = 0;
        }

        gamepadTouch_t touchSetting = getGamepadPcTouchSetting();
        switch (touchSetting)
        {
            default:
                touchDrawVector(&gamepad->ibmFont, "", c333, tBarX, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF,
                                TOUCHPAD_DIAM / 2, touched, phi, r);
                break;
            case GAMEPAD_TOUCH_MORE_BUTTONS_SETTING:
                touchDrawCircle(&gamepad->ibmFont, "", tBarX, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF,
                                TOUCHPAD_DIAM / 2, 8, false, touched, getTouchJoystickZones(phi, r, false, true));
                drawText(&gamepad->ibmFont, c444, "L2+R2", tBarX - 19, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 30);
                drawText(&gamepad->ibmFont, c444, "R2", tBarX + 16, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 16);
                drawText(&gamepad->ibmFont, c444, "L2", tBarX - 28, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF + 16);
                drawText(&gamepad->ibmFont, c444, "X", tBarX + 26, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 6);
                drawText(&gamepad->ibmFont, c444, "Y", tBarX - 32, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 6);
                drawText(&gamepad->ibmFont, c444, "R", tBarX + 20, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 24);
                drawText(&gamepad->ibmFont, c444, "L", tBarX - 24, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 24);
                drawText(&gamepad->ibmFont, c444, "L+R", tBarX - 11, TFT_HEIGHT / 2 - TOUCHPAD_Y_OFF + Y_OFF - 36);
                break;
        }
#endif

        if (getGamepadPcAccelSetting())
        {
            // Declare variables to receive acceleration
            int16_t a_x, a_y, a_z;
            // Get the current acceleration and map it to right stick
            if (ESP_OK == accelIntegrate() && ESP_OK == accelGetOrientVec(&a_x, &a_y, &a_z))
            {
                // Values are roughly -256 to 256, so divide, clamp, and save
                gamepad->gpState.ry = -CLAMP((a_x) / 2, -128, 127);
                gamepad->gpState.rz = CLAMP((a_y) / 2, -128, 127);
                // gamepad->gpState.rz = CLAMP((a_z) / 2, -128, 127); //Nothing to map this to!
            }

            // Set up drawing accel bars
            int16_t barY = (TFT_HEIGHT * 3) / 4;

            // Plot X accel
            // int16_t barWidth = ((gamepad->gpState.rx + 128) * MAX_ACCEL_BAR_W) / 256;
            // fillDisplayArea(TFT_WIDTH - barWidth, barY, TFT_WIDTH, barY + ACCEL_BAR_HEIGHT, c500);
            // barY += (ACCEL_BAR_HEIGHT + ACCEL_BAR_SEP);

            // Plot Y accel
            int16_t barWidth = ((gamepad->gpState.ry + 128) * MAX_ACCEL_BAR_W) / 256;
            fillDisplayArea(TFT_WIDTH - barWidth, barY, TFT_WIDTH, barY + ACCEL_BAR_HEIGHT, c050);
            barY += (ACCEL_BAR_HEIGHT + ACCEL_BAR_SEP);

            // Plot Z accel
            barWidth = ((gamepad->gpState.rz + 128) * MAX_ACCEL_BAR_W) / 256;
            fillDisplayArea(TFT_WIDTH - barWidth, barY, TFT_WIDTH, barY + ACCEL_BAR_HEIGHT, c005);
            // barY += (ACCEL_BAR_HEIGHT + ACCEL_BAR_SEP);
        }

        // Display controller state on Eye LED arrays
#if defined(CONFIG_HARDWARE_PULSE)
        uint8_t bitmap[EYE_LED_H][EYE_LED_W] = {0};
        uint8_t btnBrightness                = 0;

        // Only draw when there's a change
        if (hatsDrawn != gamepad->previousHatsDrawn || gamepad->gpState.buttons != gamepad->previousButtons)
        {
            gamepad->previousHatsDrawn = hatsDrawn;

            bitmap[5][5] = (gamepad->gpState.buttons & GAMEPAD_BUTTON_TL) ? EYE_LED_BRIGHT : 0;
            bitmap[5][6] = (gamepad->gpState.buttons & GAMEPAD_BUTTON_TR) ? EYE_LED_BRIGHT : 0;

            bitmap[0][5] = (gamepad->gpState.buttons & GAMEPAD_BUTTON_TL2) ? EYE_LED_BRIGHT : 0;
            bitmap[0][6] = (gamepad->gpState.buttons & GAMEPAD_BUTTON_TR2) ? EYE_LED_BRIGHT : 0;

            bitmap[0][0]  = (gamepad->gpState.buttons & GAMEPAD_BUTTON_SELECT) ? EYE_LED_BRIGHT : 0;
            bitmap[0][11] = (gamepad->gpState.buttons & GAMEPAD_BUTTON_START) ? EYE_LED_BRIGHT : 0;

            btnBrightness = (gamepad->gpState.buttons & GAMEPAD_BUTTON_X) ? EYE_LED_BRIGHT : 0;
            bitmap[5][8]  = btnBrightness;
            bitmap[5][9]  = btnBrightness;
            bitmap[4][8]  = btnBrightness;
            bitmap[4][9]  = btnBrightness;

            btnBrightness = (gamepad->gpState.buttons & GAMEPAD_BUTTON_B) ? EYE_LED_BRIGHT : 0;
            bitmap[3][10] = btnBrightness;
            bitmap[3][11] = btnBrightness;
            bitmap[2][10] = btnBrightness;
            bitmap[2][11] = btnBrightness;

            btnBrightness = (gamepad->gpState.buttons & GAMEPAD_BUTTON_A) ? EYE_LED_BRIGHT : 0;
            bitmap[1][8]  = btnBrightness;
            bitmap[1][9]  = btnBrightness;
            bitmap[0][8]  = btnBrightness;
            bitmap[0][9]  = btnBrightness;

            btnBrightness = (gamepad->gpState.buttons & GAMEPAD_BUTTON_Y) ? EYE_LED_BRIGHT : 0;
            bitmap[3][6]  = btnBrightness;
            bitmap[3][7]  = btnBrightness;
            bitmap[2][6]  = btnBrightness;
            bitmap[2][7]  = btnBrightness;

            if (hatsDrawn
                & ((1 << (GAMEPAD_HAT_UP - 1)) | (1 << (GAMEPAD_HAT_UP_LEFT - 1)) | (1 << (GAMEPAD_HAT_UP_RIGHT - 1))))
            {
                bitmap[5][2] = EYE_LED_BRIGHT;
                bitmap[5][3] = EYE_LED_BRIGHT;
                bitmap[4][2] = EYE_LED_BRIGHT;
                bitmap[4][3] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_HAT_RIGHT - 1)) | (1 << (GAMEPAD_HAT_UP_RIGHT - 1))
                   | (1 << (GAMEPAD_HAT_DOWN_RIGHT - 1))))
            {
                bitmap[3][4] = EYE_LED_BRIGHT;
                bitmap[3][5] = EYE_LED_BRIGHT;
                bitmap[2][4] = EYE_LED_BRIGHT;
                bitmap[2][5] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_HAT_DOWN - 1)) | (1 << (GAMEPAD_HAT_DOWN_RIGHT - 1))
                   | (1 << (GAMEPAD_HAT_DOWN_LEFT - 1))))
            {
                bitmap[1][2] = EYE_LED_BRIGHT;
                bitmap[1][3] = EYE_LED_BRIGHT;
                bitmap[0][2] = EYE_LED_BRIGHT;
                bitmap[0][3] = EYE_LED_BRIGHT;
            }

            if (hatsDrawn
                & ((1 << (GAMEPAD_HAT_LEFT - 1)) | (1 << (GAMEPAD_HAT_UP_LEFT - 1))
                   | (1 << (GAMEPAD_HAT_DOWN_LEFT - 1))))
            {
                bitmap[3][0] = EYE_LED_BRIGHT;
                bitmap[3][1] = EYE_LED_BRIGHT;
                bitmap[2][0] = EYE_LED_BRIGHT;
                bitmap[2][1] = EYE_LED_BRIGHT;
            }

            // Write and select the bitmap to an unused slot
            ch32v003WriteBitmap(gamepad->bmpSlot, bitmap);
            ch32v003SelectBitmap(gamepad->bmpSlot);

            // Set up the next slot for the next frame
            gamepad->bmpSlot = (gamepad->bmpSlot + 1) % CH32V003_MAX_IMAGE_SLOTS;

            // Save current state as new "previous" for stable eye drawing.
            gamepad->previousButtons = gamepad->gpState.buttons;
            gamepad->previousHat     = gamepad->gpState.hat;
        }
#endif

        // Send state to host
        // gamepadGenericReportStateToHost();
    }
    else
    {
        // If it's not plugged in, give a hint
        const char* plugInText = "Plug USB-C into computer please!";

        tWidth = textWidth(&gamepad->ibmFont, plugInText);
        drawText(&gamepad->ibmFont, c555, plugInText, (TFT_WIDTH - tWidth) / 2,
                 (TFT_HEIGHT - gamepad->ibmFont.height) / 2);
    }
}

/**
 * Button callback. Send the button state over USB and save it for drawing
 *
 * @param evt The button event that occurred
 */
void gamepadNsButtonCb(buttonEvt_t* evt)
{
    if (evt->button == PB_START || evt->button == PB_SELECT || evt->button == (PB_START | PB_SELECT))
    {
        if ((evt->state & PB_START) && (evt->state & PB_SELECT))
        {
            gamepad->exitTimer = 1;
        }
        else
        {
            gamepad->exitTimer = 0;
        }
    }

    // Build a list of all independent buttons held down
    gamepad->gpNsState.buttons
        &= ~(GAMEPAD_NS_BUTTON_A | GAMEPAD_NS_BUTTON_B | GAMEPAD_NS_BUTTON_PLUS | GAMEPAD_NS_BUTTON_MINUS
             | GAMEPAD_NS_BUTTON_HOME | GAMEPAD_NS_BUTTON_CAPTURE | GAMEPAD_NS_BUTTON_X | GAMEPAD_NS_BUTTON_Y
             | GAMEPAD_NS_BUTTON_TL | GAMEPAD_NS_BUTTON_TR | GAMEPAD_NS_BUTTON_TL2 | GAMEPAD_NS_BUTTON_TR2);

    if (evt->state & PB_A)
    {
        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_A;
    }
    if (evt->state & PB_B)
    {
        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_B;
    }
    if (evt->state & PB_START)
    {
        if (evt->state & PB_DOWN)
        {
            gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_HOME;
        }
        else
        {
            gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_PLUS;
        }
    }
    if (evt->state & PB_SELECT)
    {
        if (evt->state & PB_DOWN)
        {
            gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_CAPTURE;
        }
        else
        {
            gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_MINUS;
        }
    }

    // Figure out which way the D-Pad is pointing
    switch (getGamepadNsDpadSetting())
    {
        case GAMEPAD_DPAD_NORMAL_SETTING:
        default:
        {
            gamepad->gpNsState.hat = GAMEPAD_NS_HAT_CENTERED;
            if (evt->state & PB_UP)
            {
                if (evt->state & PB_RIGHT)
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_UP_RIGHT;
                }
                else if (evt->state & PB_LEFT)
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_UP_LEFT;
                }
                else
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_UP;
                }
            }
            else if (evt->state & PB_DOWN)
            {
                if (evt->state & PB_RIGHT)
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_DOWN_RIGHT;
                }
                else if (evt->state & PB_LEFT)
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_DOWN_LEFT;
                }
                else
                {
                    gamepad->gpNsState.hat = GAMEPAD_NS_HAT_DOWN;
                }
            }
            else if (evt->state & PB_RIGHT)
            {
                gamepad->gpNsState.hat = GAMEPAD_NS_HAT_RIGHT;
            }
            else if (evt->state & PB_LEFT)
            {
                gamepad->gpNsState.hat = GAMEPAD_NS_HAT_LEFT;
            }
            break;
        }
        case GAMEPAD_DPAD_L_STICK_SETTING:
        {
            gamepad->gpNsState.x = GP_NS_CENTERED;
            gamepad->gpNsState.y = GP_NS_CENTERED;
            int32_t intensity    = getGamepadNsDpadStickIntensitySetting();

            if (evt->state & PB_UP)
            {
                gamepad->gpNsState.y = GP_NS_CENTERED - intensity;
            }
            if (evt->state & PB_DOWN)
            {
                gamepad->gpNsState.y = GP_NS_CENTERED + intensity;
            }
            if (evt->state & PB_RIGHT)
            {
                gamepad->gpNsState.x = GP_NS_CENTERED + intensity;
            }
            if (evt->state & PB_LEFT)
            {
                gamepad->gpNsState.x = GP_NS_CENTERED - intensity;
            }
            break;
        }
        case GAMEPAD_DPAD_R_STICK_SETTING:
        {
            gamepad->gpNsState.rx = GP_NS_CENTERED;
            gamepad->gpNsState.ry = GP_NS_CENTERED;
            int32_t intensity     = getGamepadNsDpadStickIntensitySetting();

            if (evt->state & PB_UP)
            {
                gamepad->gpNsState.ry = GP_NS_CENTERED - intensity;
            }
            if (evt->state & PB_DOWN)
            {
                gamepad->gpNsState.ry = GP_NS_CENTERED + intensity;
            }
            if (evt->state & PB_RIGHT)
            {
                gamepad->gpNsState.rx = GP_NS_CENTERED + intensity;
            }
            if (evt->state & PB_LEFT)
            {
                gamepad->gpNsState.rx = GP_NS_CENTERED - intensity;
            }
            break;
        }
    }

    // Send state to host
    gamepadNsReportStateToHost();
}

/**
 * Button callback. Send the button state over USB and save it for drawing
 *
 * @param evt The button event that occurred
 */
void gamepadGenericButtonCb(buttonEvt_t* evt)
{
    if (evt->button == PB_START || evt->button == PB_SELECT || evt->button == (PB_START | PB_SELECT))
    {
        if ((evt->state & PB_START) && (evt->state & PB_SELECT))
        {
            gamepad->exitTimer = 1;
        }
        else
        {
            gamepad->exitTimer = 0;
        }
    }

    // Build a list of all independent buttons held down
    gamepad->gpState.buttons &= ~(GAMEPAD_BUTTON_B | GAMEPAD_BUTTON_A | GAMEPAD_BUTTON_TR2 | GAMEPAD_BUTTON_TL2
                                  | GAMEPAD_BUTTON_11 | GAMEPAD_BUTTON_10 | GAMEPAD_BUTTON_X | GAMEPAD_BUTTON_C
                                  | GAMEPAD_BUTTON_4 | GAMEPAD_BUTTON_5 | GAMEPAD_BUTTON_TL | GAMEPAD_BUTTON_TR
                                  | GAMEPAD_BUTTON_12 | GAMEPAD_BUTTON_13 | GAMEPAD_BUTTON_14 | GAMEPAD_BUTTON_15);

    // Map to XBOX style, not labels
    if (evt->state & PB_A)
    {
        gamepad->gpState.buttons |= GAMEPAD_BUTTON_B;
    }
    if (evt->state & PB_B)
    {
        gamepad->gpState.buttons |= GAMEPAD_BUTTON_A;
    }
    if (evt->state & PB_START)
    {
        gamepad->gpState.buttons |= GAMEPAD_BUTTON_START;
    }
    if (evt->state & PB_SELECT)
    {
        gamepad->gpState.buttons |= GAMEPAD_BUTTON_SELECT;
    }

    // Figure out which way the D-Pad is pointing
    switch (getGamepadPcDpadSetting())
    {
        case GAMEPAD_DPAD_NORMAL_SETTING:
        default:
        {
            gamepad->gpState.hat = GAMEPAD_HAT_CENTERED;
            if (evt->state & PB_UP)
            {
                if (evt->state & PB_RIGHT)
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_UP_RIGHT;
                }
                else if (evt->state & PB_LEFT)
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_UP_LEFT;
                }
                else
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_UP;
                }
            }
            else if (evt->state & PB_DOWN)
            {
                if (evt->state & PB_RIGHT)
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_DOWN_RIGHT;
                }
                else if (evt->state & PB_LEFT)
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_DOWN_LEFT;
                }
                else
                {
                    gamepad->gpState.hat = GAMEPAD_HAT_DOWN;
                }
            }
            else if (evt->state & PB_RIGHT)
            {
                gamepad->gpState.hat = GAMEPAD_HAT_RIGHT;
            }
            else if (evt->state & PB_LEFT)
            {
                gamepad->gpState.hat = GAMEPAD_HAT_LEFT;
            }
            break;
        }
        case GAMEPAD_DPAD_L_STICK_SETTING:
        {
            gamepad->gpState.x = 0;
            gamepad->gpState.y = 0;
            int32_t intensity  = getGamepadPcDpadStickIntensitySetting();

            if (evt->state & PB_UP)
            {
                gamepad->gpState.y = -intensity;
            }
            if (evt->state & PB_DOWN)
            {
                gamepad->gpState.y = intensity;
            }
            if (evt->state & PB_RIGHT)
            {
                gamepad->gpState.x = intensity;
            }
            if (evt->state & PB_LEFT)
            {
                gamepad->gpState.x = -intensity;
            }
            break;
        }
        case GAMEPAD_DPAD_R_STICK_SETTING:
        {
            gamepad->gpState.z  = 0;
            gamepad->gpState.rx = 0;
            int32_t intensity   = getGamepadPcDpadStickIntensitySetting();

            if (evt->state & PB_UP)
            {
                gamepad->gpState.rx = -intensity;
            }
            if (evt->state & PB_DOWN)
            {
                gamepad->gpState.rx = intensity;
            }
            if (evt->state & PB_RIGHT)
            {
                gamepad->gpState.z = intensity;
            }
            if (evt->state & PB_LEFT)
            {
                gamepad->gpState.z = -intensity;
            }
            break;
        }
    }

    // Send state to host
    gamepadGenericReportStateToHost();
}

/**
 * @brief Send the state over USB to the host
 */
void gamepadNsReportStateToHost(void)
{
    // Only send data if USB is ready
    if (tud_ready())
    {
#if defined(CONFIG_HARDWARE_FAIRY)

        linearTouch_t strips[2];
        if (ARRAY_SIZE(strips) == getTouchLinear(strips, ARRAY_SIZE(strips)))
        {
            for (int side = 0; side < ARRAY_SIZE(strips); side++)
            {
                // First clear all buttons on this side
                gamepad->gpNsState.buttons &= ~(linearTouchMapNs[side][0] | linearTouchMapNs[side][1]
                                                | linearTouchMapNs[side][2] | linearTouchMapNs[side][3]);

                // If there is a touch
                if (strips[side].touched)
                {
                    int pos = CLAMP(strips[side].position / 256, 0, 3);
                    gamepad->gpNsState.buttons |= linearTouchMapNs[side][pos];
                }
            }
        }

#else
        bool touched;
        int32_t phi, r, intensity;
        touched                     = getTouchJoystick(&phi, &r, &intensity);
        gamepadTouch_t touchSetting = getGamepadNsTouchSetting();

        int32_t x, y;
        if (touched)
        {
            getTouchCartesian(phi, r, &x, &y);
            x = (255 * x) / 1024;
            y = (-255 * y) / 1024;
        }
        else
        {
            x = GP_NS_CENTERED;
            y = GP_NS_CENTERED;
        }

        switch (touchSetting)
        {
            case GAMEPAD_TOUCH_MORE_BUTTONS_SETTING:
            {
                gamepad->gpNsState.buttons &= ~(GAMEPAD_NS_BUTTON_X | GAMEPAD_NS_BUTTON_Y | GAMEPAD_NS_BUTTON_TL
                                                | GAMEPAD_NS_BUTTON_TR | GAMEPAD_NS_BUTTON_TL2 | GAMEPAD_NS_BUTTON_TR2);
                if (!touched)
                {
                    break;
                }

                touchJoystick_t tdir = getTouchJoystickZones(phi, r, false, true);
                switch (tdir)
                {
                    case TB_CENTER:
                    default:
                    {
                        break;
                    }
                    case TB_RIGHT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_X;
                        break;
                    }
                    case TB_UP_RIGHT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TR;
                        break;
                    }
                    case TB_UP:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TR;
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TL;
                        break;
                    }
                    case TB_UP_LEFT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TL;
                        break;
                    }
                    case TB_LEFT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_Y;
                        break;
                    }
                    case TB_DOWN_LEFT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TL2;
                        break;
                    }
                    case TB_DOWN:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TL2;
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TR2;
                        break;
                    }
                    case TB_DOWN_RIGHT:
                    {
                        gamepad->gpNsState.buttons |= GAMEPAD_NS_BUTTON_TR2;
                        break;
                    }
                }
                break;
            }
            case GAMEPAD_TOUCH_L_STICK_SETTING:
            {
                if (touched || getGamepadNsTouchStickRecenterSetting())
                {
                    gamepad->gpNsState.x = x;
                    gamepad->gpNsState.y = y;
                }
                break;
            }
            case GAMEPAD_TOUCH_R_STICK_SETTING:
            {
                if (touched || getGamepadNsTouchStickRecenterSetting())
                {
                    gamepad->gpNsState.rx = x;
                    gamepad->gpNsState.ry = y;
                }
                break;
            }
        }
#endif

        tud_hid_gamepad_report_ns(HID_ITF_PROTOCOL_NONE, gamepad->gpNsState.x, gamepad->gpNsState.y,
                                  gamepad->gpNsState.z, gamepad->gpNsState.rz, gamepad->gpNsState.rx,
                                  gamepad->gpNsState.ry, gamepad->gpNsState.hat, gamepad->gpNsState.buttons);
    }
}

/**
 * @brief Send the state over USB to the host
 */
void gamepadGenericReportStateToHost(void)
{
    // Only send data if USB is ready
    if (tud_ready())
    {
#if defined(CONFIG_HARDWARE_FAIRY)

        linearTouch_t strips[2];
        if (ARRAY_SIZE(strips) == getTouchLinear(strips, ARRAY_SIZE(strips)))
        {
            for (int side = 0; side < ARRAY_SIZE(strips); side++)
            {
                // First clear all buttons on this side
                gamepad->gpState.buttons &= ~(linearTouchMap[side][0] | linearTouchMap[side][1]
                                              | linearTouchMap[side][2] | linearTouchMap[side][3]);

                // If there is a touch
                if (strips[side].touched)
                {
                    int pos = CLAMP(strips[side].position / 256, 0, 3);
                    gamepad->gpState.buttons |= linearTouchMap[side][pos];
                }
            }
        }

#else
        bool touched;
        int32_t phi, r, intensity;
        touched = getTouchJoystick(&phi, &r, &intensity);

        int32_t x, y;
        if (touched)
        {
            getTouchCartesian(phi, r, &x, &y);
            x = (255 * x) / 1024 - 128;
            y = (-255 * y) / 1024 - 128;
        }
        else
        {
            x = 0;
            y = 0;
        }

        gamepadTouch_t touchSetting = getGamepadPcTouchSetting();
        switch (touchSetting)
        {
            case GAMEPAD_TOUCH_MORE_BUTTONS_SETTING:
            {
                gamepad->gpState.buttons &= ~(GAMEPAD_BUTTON_X | GAMEPAD_BUTTON_Y | GAMEPAD_BUTTON_TL
                                              | GAMEPAD_BUTTON_TR | GAMEPAD_BUTTON_TL2 | GAMEPAD_BUTTON_TR2);
                if (!touched)
                {
                    break;
                }

                touchJoystick_t tdir = getTouchJoystickZones(phi, r, false, true);
                switch (tdir)
                {
                    case TB_CENTER:
                    default:
                    {
                        break;
                    }
                    case TB_RIGHT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_Y;
                        break;
                    }
                    case TB_UP_RIGHT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TR;
                        break;
                    }
                    case TB_UP:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TR;
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TL;
                        break;
                    }
                    case TB_UP_LEFT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TL;
                        break;
                    }
                    case TB_LEFT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_X;
                        break;
                    }
                    case TB_DOWN_LEFT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TL2;
                        break;
                    }
                    case TB_DOWN:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TL2;
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TR2;
                        break;
                    }
                    case TB_DOWN_RIGHT:
                    {
                        gamepad->gpState.buttons |= GAMEPAD_BUTTON_TR2;
                        break;
                    }
                }
                break;
            }
            case GAMEPAD_TOUCH_L_STICK_SETTING:
            {
                if (touched || getGamepadPcTouchStickRecenterSetting())
                {
                    gamepad->gpState.x = x;
                    gamepad->gpState.y = y;
                }
                break;
            }
            case GAMEPAD_TOUCH_R_STICK_SETTING:
            {
                if (touched || getGamepadPcTouchStickRecenterSetting())
                {
                    gamepad->gpState.z  = x;
                    gamepad->gpState.rx = y;
                }
                break;
            }
        }
#endif

        // Send the state over USB
        tud_hid_gamepad_report(HID_ITF_PROTOCOL_NONE, gamepad->gpState.x, gamepad->gpState.y, gamepad->gpState.z,
                               gamepad->gpState.rz, gamepad->gpState.rx, gamepad->gpState.ry, gamepad->gpState.hat,
                               gamepad->gpState.buttons);
    }
}

static const char* getButtonName(hid_gamepad_button_bm_t button)
{
    switch (button)
    {
        case GAMEPAD_NS_BUTTON_Y:
        {
            return "Y";
        }
        case GAMEPAD_NS_BUTTON_B:
        {
            return "B";
        }
        case GAMEPAD_NS_BUTTON_A:
        {
            return "A";
        }
        case GAMEPAD_NS_BUTTON_X:
        {
            return "X";
        }
        case GAMEPAD_NS_BUTTON_TL:
        {
            return "L";
        }
        case GAMEPAD_NS_BUTTON_TR:
        {
            return "R";
        }
        case GAMEPAD_NS_BUTTON_TL2:
        {
            return "ZL";
        }
        case GAMEPAD_NS_BUTTON_TR2:
        {
            return "ZR";
        }
        case GAMEPAD_NS_BUTTON_MINUS:
        {
            return "-";
        }
        case GAMEPAD_NS_BUTTON_PLUS:
        {
            return "+";
        }
        case GAMEPAD_NS_BUTTON_HOME:
        {
            return "HOME";
        }
        case GAMEPAD_NS_BUTTON_CAPTURE:
        {
            return "Capture";
        }
        case GAMEPAD_NS_BUTTON_THUMBL:
        {
            return "Left Stick";
        }
        case GAMEPAD_NS_BUTTON_THUMBR:
        {
            return "Right Stick";
        }
        case GAMEPAD_NS_BUTTON_Z:
        default:
        {
            return "";
        }
    }
}

static void gp_backgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    fillDisplayArea(x, y, x + w, y + h, c000);
}

static void drawLinearTouch(bool isNs)
{
#define RECT_X   177
#define RECT_Y   115
#define RECT_W   38
#define RECT_H   100
#define RECT_GAP 12

    const uint32_t (*ltm)[4] = linearTouchMap;
    if (isNs)
    {
        ltm = linearTouchMapNs;
    }

    int16_t rX = RECT_X;
    int16_t rY = RECT_Y;

    // Draw rectangle
    drawRect(rX, rY, rX + RECT_W, rY + RECT_H, c004);

    // Draw dividers
    for (int line = 0; line < 3; line++)
    {
        int lY = rY + (RECT_H / 4) * (1 + line);
        drawLineFast(rX, lY, rX + RECT_W - 1, lY, c004);
    }

    // Fill pressed button
    for (int i = 0; i < ARRAY_SIZE(linearTouchMap[0]); i++)
    {
        if (gamepad->gpState.buttons & ltm[0][i])
        {
            rY += i * (RECT_H / 4);
            drawRectFilled(rX, rY, rX + RECT_W, rY + (RECT_H / 4), c004);
            break;
        }
    }

    // Draw text
    font_t* f  = &gamepad->ibmFont;
    int16_t tX = RECT_X;
    for (int i = 0; i < 4; i++)
    {
        int16_t tWidth = textWidth(f, linearTouchText[0][i]);

        drawText(f, c555, linearTouchText[0][i], //
                 tX + (RECT_W - tWidth) / 2,     //
                 RECT_Y + ((RECT_H / 4) - f->height) / 2 + ((RECT_H / 4) * i));
    }

    // Reset for other rectangle
    rX = RECT_X + RECT_W + RECT_GAP;
    rY = RECT_Y;

    // Draw rectangle
    drawRect(rX, rY, rX + RECT_W, rY + RECT_H, c004);

    // Draw dividers
    for (int line = 0; line < 3; line++)
    {
        int lY = rY + (RECT_H / 4) * (1 + line);
        drawLineFast(rX, lY, rX + RECT_W - 1, lY, c004);
    }

    // Fill pressed button
    for (int i = 0; i < ARRAY_SIZE(linearTouchMap[1]); i++)
    {
        if (gamepad->gpState.buttons & ltm[1][i])
        {
            rY += i * (RECT_H / 4);
            drawRectFilled(rX, rY, rX + RECT_W, rY + (RECT_H / 4), c004);
            break;
        }
    }

    // Draw text
    tX = RECT_X + RECT_W + RECT_GAP;
    for (int i = 0; i < 4; i++)
    {
        int16_t tWidth = textWidth(f, linearTouchText[1][i]);

        drawText(f, c555, linearTouchText[1][i], //
                 tX + (RECT_W - tWidth) / 2,     //
                 RECT_Y + ((RECT_H / 4) - f->height) / 2 + ((RECT_H / 4) * i));
    }
}
