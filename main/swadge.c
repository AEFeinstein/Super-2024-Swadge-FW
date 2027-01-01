/*! \mainpage Swadge ESP32-S2/S3
 *
 * Generated on \showdate "%A, %B %-d, %H:%M:%S"
 *
 * \section intro_sec Introduction
 *
 * Welcome to the Swadge API documentation! Here you will find information on how to use all hardware features of a
 * Swadge and write a Swadge mode. A Swadge is <a href="https://www.magfest.org/">Magfest's</a> electronic swag-badges.
 * They play games and make music and shine bright and do all sorts of cool things.
 *
 * The Swadge GitHub repository can be found at <a
 * href="https://github.com/AEFeinstein/Super-2024-Swadge-FW">https://github.com/AEFeinstein/Super-2024-Swadge-FW</a>.
 * This single repository hosts firmware for multiple years. See <a
 * href="https://github.com/AEFeinstein/Super-2024-Swadge-FW/releases"> the releases</a> for different year's final
 * firmware. The corresponding hardware repositories for the Super Magfest Swadges can be found at:
 * - Gunship - <a
 * href="https://github.com/AEFeinstein/Super-2024-Swadge-HW">https://github.com/AEFeinstein/Super-2024-Swadge-HW</a>
 * - Hot Dog - <a
 * href="https://github.com/AEFeinstein/Super-2025-Swadge-HW">https://github.com/AEFeinstein/Super-2025-Swadge-HW</a>
 * - Alpha Pulse - <a
 * href="https://github.com/AEFeinstein/Super-2026-Swadge-HW">https://github.com/AEFeinstein/Super-2026-Swadge-HW</a>
 *
 * This is living documentation, so if you notice that something is incorrect or incomplete, please fix or complete it,
 * and <a href="https://github.com/AEFeinstein/Super-2024-Swadge-FW/pulls">submit a pull request</a>.
 *
 * Most discussions happen in the Magfest Slack, in the \#super-circuitboards channel. If you are interested in joining
 and
 * contributing to this project, email circuitboards@magfest.org.
 *
 * General Swadge design principles can be found in the \ref design_principles.
 *
 * \section start Where to Start
 *
 * If you're just starting Swadge development, you're already at the right place to start! Here's a quick recommended
 * order to exploring the repository:
 *
 * -# First, follow the guide to \ref setup. This will walk you through setting up the toolchain and compiling the
 * firmware and emulator.
 *     \note If you just want to run the Swadge emulator without setting up a development environment, see the \ref
 * emulator for an installation guide and usage instructions.
 * -# Next, read about the basics of a Swadge Mode at swadge.h.
 * -# Once you understand the basics of a Swadge Mode, check out the \ref swadge_mode_example to see a simple mode in
 * action.
 *     \note If you're new to developing code and want a guided experience, try the \ref tutorial tutorial! It will walk
 * you through creating a whole game with explanations on why certain options are picked.
 * -# After you grasp the example, you can go deeper and read the full \ref apis to understand the full capability of
 * the Swadge firmware.
 * -# If you have any crashes on real hardware, read and use \ref serial_out to help debug the issue.
 * -# When you're ready to make a contribution, read the \ref contribution_guide first to see how to do it in the most
 * productive way.
 * -# If you want to bring a mode forward from last year's Swadge, take a look at \ref porting.
 * -# Finally, if you want to do lower level or \c component programming, read the \ref espressif_doc to understand the
 * full capability of the ESP32-S2 or ESP32-S3 chips.
 *
 * If you want to learn about creating MIDI song files for the Swadge, see the \ref MIDI guide. See also the
 * \ref emulator which you can use to listen to MIDI files.
 *
 * \section swadge_mode_example Swadge Mode Example
 *
 * The <a
 * href="https://github.com/AEFeinstein/Super-2024-Swadge-FW/blob/fdce1624625a5888a1866c84c56ac994a58ae1cb/main/modes/pong/pong.c">Pong
 * mode</a> is written to be a relatively simple example of a Swadge mode. It is well commented, demonstrates a handful
 * of features, and uses good design patterns. Look out for things like:
 * - How the \c pong_t struct contains all variables the mode needs, is allocated when the mode is entered, and is freed
 * when the mode exits
 * - How immutable strings are declared <tt>static const</tt>
 * - How a \ref menu.h "menu" is initialized in \c pongEnterMode(), updated and drawn in \c pongMainLoop(), and
 * deinitialized in \c pongExitMode()
 * - How \ref font.h "fonts", \ref wsg.h "WSG", and \ref midiFileParser.h "MIDI" assets are loaded in \c pongEnterMode()
 * and freed in \c pongExitMode()
 *     - How fonts and WSGs are drawn in \c pongDrawField()
 *     - How background music is used in \c pongResetGame() and sound effects are used in \c pongUpdatePhysics()
 * - How a background is drawn in \c pongBackgroundDrawCallback()
 * - How LEDs are lit in \c pongDrawField()
 * - How the main loop runs depending on the screen currently being displayed in \c pongMainLoop() and \c pongGameLoop()
 * - How an accumulating timer pattern is used in \c pongFadeLeds()
 * - How user input is handled in \c pongControlPlayerPaddle()
 * - How the game state is updated in \c pongUpdatePhysics()
 *
 * \section apis API Reference
 *
 * What follows are all the APIs available to write Swadge modes. If something does not exist, and it would be
 * beneficial to multiple Swadge modes, please contribute both the firmware and API documentation. It's a team effort!
 *
 * \subsection swadge_mode_api Swadge Mode APIs
 *
 * - swadge.h: Write a mode. This is a good starting place
 * - modeIncludeList.h: A list of all modes, useful for building a top level menu or cross-mode interaction
 * - macros.h: Convenient macros like MIN() and MAX()
 * - coreutil.h: General utilities for system profiling
 *
 * \subsection input_api Input APIs
 *
 * - hdw-btn.h: Learn how to use push button input
 * - hdw-touch.h: Learn how to use touch pad input
 *     - touchUtils.h: Utilities to interpret touch button input as a virtual joystick, spin wheel, or cartesian plane
 *     - wheel_menu.h: Show a menu wheel which is navigable with a circular touch pad
 * - Text Entry
 *     - touchTextEntry.h: Edit an arbitrary single line of text by selecting each letter at a time with up & down keys
 *     - textEntry.h: Edit an arbitrary single line of text with a virtual QWERTY keyboard
 * - hdw-imu.h: Learn how to use the inertial measurement unit (motion controls)
 *     - imu_utils.h: Utilities to process IMU data
 * - hdw-battmon.h: Learn how to check the battery voltage
 * - hdw-temperature.h: Learn how to use the temperature sensor
 * - hdw-sleep-switch.h: Learn how the sleep switch controls deep sleep states
 *
 * \subsection led_api LED APIs
 *
 * - hdw-led.h: Learn how to use the LEDs
 * - Colorchord
 *     - embeddedNf.h: The core Colorchord algorithm
 *     - embeddedOut.h: Set LEDs by Colorchord Data
 *     - ccconfig.h: Colorchord configuration
 *     - DFT32.h: Discrete Fourier Transform used to analyze sound in the frequency domain
 *
 * \subsection gr_api Graphics APIs
 *
 * - hdw-tft.h: Learn how to use the TFT
 * - palette.h: Learn about available colors
 * - color_utils.h: Learn about color manipulation
 * - fill.h: Learn how to fill areas on the screen
 * - shapes.h: Learn how to draw shapes and curves on the screen
 * - wsg.h: Learn how to draw sprites on the screen
 *     - wsgCanvas.h: Tools for mixing WSGs into one file to save on memory space
 *     - wsgPalette.h: A layer on top of WSGs to allow the colors to be changed without new WSGs
 * - font.h: Learn how to draw text on the screen
 *
 * \subsection audio_api Audio APIs
 *
 * - hdw-mic.h: Learn how to use the microphone
 * - hdw-dac.h: Learn how to use the DAC (speaker)
 *     - midiPlayer.h: Learn how to play MIDI files on the DAC speaker
 *     - midiFileParser.h: Load MIDI files
 *     - midiNoteFreqs.h: A list of MIDI note frequencies
 *     - midiUtil.h: Utilities for bending MIDI pitch
 *     - swSynth.h: Learn how to generate oscillating output for the DAC speaker

 * \subsection pm_api Persistent Memory APIs
 *
 * - hdw-nvs.h: Learn how to save and load persistent runtime data
 * - cnfs.h: Learn how to load and use assets from the CNFS blob! These file types have their own loaders:
 *     - fs_font.h: Load font bitmaps
 *     - fs_wsg.h: Load WSG images
 *     - fs_json.h: Load JSON
 *     - fs_txt.h: Load plaintext
 * - heatshrink_helper.h: Helpers to use Heatshrink compression and decompression. The [Heatshrink encoder and
 decoder](https://github.com/atomicobject/heatshrink) are provided too.
 * - settingsManager.h: Set and get persistent settings for things like screen brightness
 *
 * \subsection nwk_api Network APIs
 *
 * - hdw-esp-now.h: Broadcast and receive messages. This is fast and unreliable, like UDP.
 * - p2pConnection.h: Connect to another Swadge and exchange messages. This is slower and more reliable, like TCP.
 * - swadgePass.h: Send and receive small amounts of data like avatars or high scores while the Swadge is idle.
 *
 * \subsection usb_api USB APIs
 *
 * - hdw-usb.h: Learn how to be a USB HID Gamepad
 * - advanced_usb_control.h: Use USB for application development
 *
 * \subsection gm_api Game Element APIs
 *
 * - cutscene.h Renders and makes sound effects for character dialogue. Generic enough to use for any game with any
 yearly theme.
 * - dialogBox.h: Show messages and prompt users for a response
 * - helpPages.h: Show multiple pages of multi-line text
 * - highScores.h: System to simplify keeping a high score table with SwadgePass support
 * - nameList.h: A method of generating nice strings for swadgepass data that are small.
 * - swadgesona.h: Data structures for using Swadgesonas, user created avatars.
 * - trophy.h: Add trophies to the swadge mode.
 *
 * \subsection menu_api Menu UI APIs
 *
 * - menu.h: A tree-like data structure to represent multi-level menus with static and dynamic entries
 *     - menu_utils.h: Utilities for working with a menu data structure
 * - Renderers
 *     - menuZorldoRenderer.h: Render a menu in the Zorldo style
 *     - menuSimpleRenderer.h: Render a menu in a simple style
 *
 * \subsection ds_api Data Structures
 *
 * - linked_list.h: A basic data structure
 * - hashMap.h: A data structure for storing data in key-value pairs
 *
 * \subsection math_api Math APIs
 *
 * - fp_math.h: Fixed point decimal math. This is faster an less precise than using floating point
 * - geometry.h: Basic math for 2D shapes, like collision checks
 *     - geometryFl.h: Floating point geometric functions
 * - quaternions.h: Quaternions useful for 3D calculations
 * - trigonometry.h: Fast math based on look up tables
 * - vector2d.h: Basic math for 2D vectors
 *     - vectorFl2d.h: Floating 2D vector math functions
 *
 * \section espressif_doc Espressif Documentation
 *
 * The Swadge uses an ESP32-S2 or ESP32-S3 micro-controller with firmware built on IDF 5.2.8. The goal of this project
 is to enable
 * developers to write modes and games for the Swadge without going too deep into Espressif's API. However, if you're
 * doing system development or writing a mode that requires a specific hardware peripheral, this Espressif documentation
 * is useful.
 * - ESP32-S2
 *   - <a href="https://docs.espressif.com/projects/esp-idf/en/v5.2.8/esp32s2/api-reference/index.html">ESP-IDF API
 Reference (S2)</a>
 *   - <a href="https://www.espressif.com/sites/default/files/documentation/esp32-s2_datasheet_en.pdf">ESP32-S2 Series
 Datasheet</a>
 *   - <a
 href="https://www.espressif.com/sites/default/files/documentation/esp32-s2_technical_reference_manual_en.pdf">ESP32-S2
 Technical Reference Manual</a>
 * - ESP32-S3
 *   - <a href="https://docs.espressif.com/projects/esp-idf/en/v5.2.8/esp32s3/api-reference/index.html">ESP-IDF API
 Reference (S3)</a>
 *   - <a href="https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf">ESP32-S3 Series
 Datasheet</a>
 *   - <a
 href="https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf">ESP32-S3
 Technical Reference Manual</a>
 */

//==============================================================================
// Includes
//==============================================================================

#include <esp_system.h>
#include <esp_timer.h>
#include <esp_log.h>
#include <esp_sleep.h>
#include <rom/usb/usb_persist.h>
#include <rom/usb/chip_usb_dw_wrapper.h>
#include <soc/rtc_cntl_reg.h>
#include <soc/gpio_num.h>
#include <driver/rtc_io.h>

#include "advanced_usb_control.h"
#include "shapes.h"
#include "swadge.h"
#include "swadge_gpio.h"

#include "factoryTest.h"
#include "mainMenu.h"
#include "quickSettings.h"
#include "midiPlayer.h"
#include "introMode.h"
#include "nameList.h"
#include "swadgeClock.h"

//==============================================================================
// Defines
//==============================================================================

// Define RTC_DATA_ATTR if it doesn't exist
#ifndef RTC_DATA_ATTR
    #define RTC_DATA_ATTR
#endif

//==============================================================================
// Variables
//==============================================================================

/// @brief The current Swadge mode
static const swadgeMode_t* cSwadgeMode = &mainMenuMode;

/// @brief Flag set when the swadge mode is started up
static bool cSwadgeModeInit = false;

/// @brief A pending Swadge mode to use after a deep sleep
static RTC_DATA_ATTR const swadgeMode_t* pendingSwadgeMode = NULL;

/// @brief Flag set if the quick settings should be shown synchronously
static bool shouldShowQuickSettings = false;
/// @brief Flag set if the quick settings should be hidden synchronously
static bool shouldHideQuickSettings = false;
/// @brief A pointer to the Swadge mode under the quick settings
static const swadgeMode_t* modeBehindQuickSettings = NULL;

/// 40 FPS by default
static uint32_t frameRateUs = DEFAULT_FRAME_RATE_US;

/// @brief Timer to return to the main menu
static int64_t timeExitPressed = 0;

/// @brief System font
static font_t sysFont;

/// @brief Infinite impulse response filter for mic samples
static uint32_t samp_iir = 0;

#if CONFIG_SOC_CPU_CORES_NUM > 1
/// @brief Flag to stop the i2s task on sleep
static bool i2sTaskRunning = false;
#endif

//==============================================================================
// Function declarations
//==============================================================================

static void swadgeModeEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len,
                                   int8_t rssi);
static void swadgeModeEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status);
static void setSwadgeMode(void* swadgeMode);
static void initOptionalPeripherals(void);
static void dacCallback(int16_t* samples, int16_t len);
#if CONFIG_SOC_CPU_CORES_NUM > 1
static void i2s_task(void* arg);
#endif

//==============================================================================
// Functions
//==============================================================================

/**
 * The main entry point for firmware. This initializes the system and runs the main loop
 */
void app_main(void)
{
#if defined(CONFIG_DEBUG_OUTPUT_UART_SAO)
    // Redirect UART if configured and able
    uart_set_pin(UART_NUM_0, GPIO_SAO_B, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
#endif

    // Set the default time if time hasn't been set
    setDefaultTime();

    // Init NVS. Do this first to get test mode status and crashwrap logs
    initNvs(true);

    // Read settings from NVS
    readAllSettings();

    // Mark the mode as not initialized yet
    cSwadgeModeInit = false;

#ifdef CONFIG_FACTORY_TEST_NORMAL
    // If test mode was passed
    if (getTutorialCompletedSetting())
    {
        // Show the main menu
        cSwadgeMode = &mainMenuMode;
    }
    else if (getTestModePassedSetting())
    {
        // Start the out-of-box experience / tutorial
        cSwadgeMode = &introMode;
    }
#else
    // If test mode was passed
    if (getTestModePassedSetting())
    {
        // Show the main menu
        cSwadgeMode = &mainMenuMode;
    }
#endif
    else
    {
        // Otherwise enter test mode
        cSwadgeMode = &factoryTestMode;
    }

    // If the ESP woke from sleep, and there is a pending Swadge Mode
    switch (esp_sleep_get_wakeup_cause())
    {
        case ESP_SLEEP_WAKEUP_TIMER:
        {
            if (NULL != pendingSwadgeMode)
            {
                // Use the pending mode
                cSwadgeMode       = pendingSwadgeMode;
                pendingSwadgeMode = NULL;
            }
            break;
        }
        case ESP_SLEEP_WAKEUP_EXT0:
        {
            for (gpio_num_t gpio = GPIO_NUM_0; gpio < SOC_RTCIO_PIN_COUNT; gpio++)
            {
                if ((gpio_num_t)GPIO_SLEEP != gpio)
                {
                    rtc_gpio_hold_dis(gpio);
                }
            }
            break;
        }
        default:
        {
            // Unknown wake reason...
            break;
        }
    }

    // Init USB if not overridden by the mode. This also sets up USB printf
    if (false == cSwadgeMode->overrideUsb)
    {
        initUsb(setSwadgeMode, cSwadgeMode->fnAdvancedUSB,
#ifdef CONFIG_DEBUG_OUTPUT_USB
                true
#else
                false
#endif
        );
    }

    // Check for prior crash info and install crash wrapper
    checkAndInstallCrashwrap();

    /* This function is called from startup code. Applications do not need to
     * call this function before using other esp_timer APIs. Before calling
     * this function, esp_timer_early_init() must be called by the startup code.
     */
    // esp_timer_init();

    // Init file system
    initCnfs();

    // Initialize sleep switch
    initSleepSwitch(GPIO_SLEEP);

    // Initialize CH32, if it exists
    if (GPIO_NUM_NC != (gpio_num_t)GPIO_CH32_PROG)
    {
        initCh32v003(GPIO_CH32_PROG);
    }

#ifndef CONFIG_HARDWARE_FAIRY
    // Init buttons and touch pads
    gpio_num_t pushButtons[] = {
        GPIO_BTN_UP,    // Up
        GPIO_BTN_DOWN,  // Down
        GPIO_BTN_LEFT,  // Left
        GPIO_BTN_RIGHT, // Right
        GPIO_BTN_A,     // A
        GPIO_BTN_B,     // B
        GPIO_BTN_MENU,  // Start
        GPIO_BTN_PAUSE, // Select
    };
    initButtons(pushButtons, ARRAY_SIZE(pushButtons));
#else
    // On the ch32v003, buttons are exported from the ch32v003 driver.
    #if defined(CONFIG_HARDWARE_FAIRY_PROTO)
    ch32v003RunBinaryAsset(FIRMWARE_PROTO_CFUN_BIN);
    #elif (defined(CONFIG_HARDWARE_FAIRY_SAMPLE) || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    ch32v003RunBinaryAsset(FIRMWARE_PROD_CFUN_BIN);
    #endif
    initButtons(NULL, 0);
#endif

#if defined(CONFIG_HARDWARE_WAVEBIRD)
    // Squarewavebird has one linear touch strip
    touch_pad_t touchPads[] = {
        GPIO_TOUCH_1, GPIO_TOUCH_2, GPIO_TOUCH_3, GPIO_TOUCH_4, GPIO_TOUCH_5,
    };
    initTouchPads(touchPads, ARRAY_SIZE(touchPads), 0.2f, true);

    static const uint8_t idxs[]               = {0, 1, 2, 3, 4};
    static const touchLinearCfg_t linearCfg[] = {
        {
            .numTouchPads = ARRAY_SIZE(idxs),
            .touchPadIdxs = idxs,
        },
    };
    initTouchLinear(linearCfg, ARRAY_SIZE(linearCfg));

#elif defined(CONFIG_HARDWARE_FAIRY)

    // Fairy has two linear touch strips

    #if defined(CONFIG_HARDWARE_FAIRY_PROTO)
    touch_pad_t touchPads[] = {
        GPIO_TOUCH_8, GPIO_TOUCH_4,  GPIO_TOUCH_5, GPIO_TOUCH_6, GPIO_TOUCH_7,
        GPIO_TOUCH_3, GPIO_TOUCH_14, GPIO_TOUCH_9, GPIO_TOUCH_2, GPIO_TOUCH_1,
    };
    #elif (defined(CONFIG_HARDWARE_FAIRY_SAMPLE) || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    touch_pad_t touchPads[] = {
        GPIO_TOUCH_8, GPIO_TOUCH_7,  GPIO_TOUCH_6, GPIO_TOUCH_5, GPIO_TOUCH_4,
        GPIO_TOUCH_3, GPIO_TOUCH_14, GPIO_TOUCH_9, GPIO_TOUCH_2, GPIO_TOUCH_1,
    };
    #endif
    initTouchPads(touchPads, ARRAY_SIZE(touchPads), 0.2f, true);

    static const uint8_t leftIdxs[]           = {0, 1, 2, 3, 4};
    static const uint8_t rightIdxs[]          = {5, 6, 7, 8, 9};
    static const touchLinearCfg_t linearCfg[] = {
        {
            .numTouchPads = ARRAY_SIZE(leftIdxs),
            .touchPadIdxs = leftIdxs,
        },
        {
            .numTouchPads = ARRAY_SIZE(rightIdxs),
            .touchPadIdxs = rightIdxs,
        },
    };
    initTouchLinear(linearCfg, ARRAY_SIZE(linearCfg));

#else

    // All others have a circular touchpad
    touch_pad_t touchPads[] = {
        GPIO_TOUCH_1, GPIO_TOUCH_2, GPIO_TOUCH_3, GPIO_TOUCH_4, GPIO_TOUCH_5, GPIO_TOUCH_6,
    };
    initTouchPads(touchPads, ARRAY_SIZE(touchPads), 0.2f, true);

    const uint8_t touchRingIdxs[] = {3, 0, 1, 4, 5};
    initTouchJoystick(2, touchRingIdxs);

#endif

    // Init TFT, use a different LEDC channel than buzzer
    initTFT(SPI2_HOST,
            GPIO_TFT_SCL,               // sclk
            GPIO_TFT_SDA,               // mosi
            GPIO_TFT_RS,                // dc
            GPIO_TFT_CS,                // cs
            GPIO_TFT_RESET,             // rst
            GPIO_TFT_ATP,               // backlight
            true,                       // PWM backlight
            LEDC_CHANNEL_2,             // Channel to use for PWM backlight
            LEDC_TIMER_2,               // Timer to use for PWM backlight
            getTftBrightnessSetting()); // TFT Brightness

    // Initialize speed optimizations for drawing shapes
    initShapes();

    // Initialize the RGB LEDs
    gpio_num_t ledMirrorGpio = GPIO_NUM_NC;
#if !defined(CONFIG_DEBUG_OUTPUT_UART_SAO)
    ledMirrorGpio = GPIO_SAO_B;
#endif
    initLeds(GPIO_LED, ledMirrorGpio, getLedBrightnessSetting());

#if CONFIG_SOC_CPU_CORES_NUM > 1
    // Create an I2S task on the second core when available
    // For single-core systems, DAC initialization happens in initOptionalPeripherals()
    TaskHandle_t i2sTaskHandle = NULL;
    i2sTaskRunning             = true;
    xTaskCreatePinnedToCore(i2s_task, "i2s_task", 4096, NULL, configMAX_PRIORITIES - 1, &i2sTaskHandle, 1);
#endif

    // Initialize optional peripherals, depending on the mode's requests
    initOptionalPeripherals();

    // Initialize the loop timer
    static int64_t tLastLoopUs = 0;
    tLastLoopUs                = esp_timer_get_time();

    // Initialize system font and trophy-get sound
    loadFont(IBM_VGA_8_FONT, &sysFont, false);

    // Initialize username settings, must be done before the swadge mode
    initUsernameSystem();

    // Initialize the swadge mode
    if (NULL != cSwadgeMode->fnEnterMode)
    {
        if (NULL != cSwadgeMode->trophyData)
        {
            trophySystemInit(cSwadgeMode->trophyData, cSwadgeMode->modeName);
        }
        cSwadgeMode->fnEnterMode();
    }
    cSwadgeModeInit = true;

    // Prune SwadgePasses down to size. This prevents running out of memory later
    pruneSwadgePasses();

    // Run the main loop, forever
    while (true)
    {
        // Track the elapsed time between loop calls
        int64_t tNowUs     = esp_timer_get_time();
        int64_t tElapsedUs = tNowUs - tLastLoopUs;
        tLastLoopUs        = tNowUs;

        // Process ADC samples
        if (cSwadgeModeInit && NULL != cSwadgeMode->fnAudioCallback)
        {
            // This must have the same number of elements as the bounds in mic_param
            const uint16_t micGains[] = {
                32, 45, 64, 90, 128, 181, 256, 362,
            };

            uint16_t micAmp = micGains[getMicGainSetting()];
            uint16_t adcSamples[ADC_READ_LEN / SOC_ADC_DIGI_RESULT_BYTES];
            uint32_t sampleCnt = 0;
            while (0 < (sampleCnt = loopMic(adcSamples, ARRAY_SIZE(adcSamples))))
            {
                // Run all samples through an IIR filter
                for (uint32_t i = 0; i < sampleCnt; i++)
                {
                    int32_t sample  = adcSamples[i];
                    samp_iir        = samp_iir - (samp_iir >> 9) + sample;
                    int32_t newSamp = (sample - (samp_iir >> 9));
                    newSamp         = newSamp * micAmp;
                    newSamp         = CLAMP(newSamp, -32768, 32767);
                    adcSamples[i]   = newSamp;
                }
                cSwadgeMode->fnAudioCallback(adcSamples, sampleCnt);
            }
        }

#if CONFIG_SOC_CPU_CORES_NUM == 1
        // For single-core ESPs, check if a DAC buffer needs to be filled
        // Otherwise this happens in i2s_task
        midiCallFlaggedFuncs();
        dacPoll();
#endif

        if (NO_WIFI != cSwadgeMode->wifiMode)
        {
            checkEspNowRxQueue();
        }

#ifdef CONFIG_HARDWARE_FAIRY
        // This pulls all data from the ch32v003, like button presses, touch, etc.
        // and, it provides printf if need be.
        ch32v003Tick();

        // Have the ESP poll the CH32 for button input
        checkCh32Buttons();
#endif

        // Only draw to the TFT every frameRateUs
        static uint64_t tAccumDraw = 0;
        tAccumDraw += tElapsedUs;
        if (tAccumDraw >= frameRateUs)
        {
            // Decrement the accumulation
            tAccumDraw -= frameRateUs;

            // Amount fo time between main loop calls
            uint64_t mainLoopCallDelay = 0;

            // Call the mode's main loop
            if (cSwadgeModeInit && NULL != cSwadgeMode->fnMainLoop)
            {
                // Keep track of the time between main loop calls
                static uint64_t tLastMainLoopCall = 0;
                if (0 == tLastMainLoopCall)
                {
                    tLastMainLoopCall = tNowUs;
                }
                mainLoopCallDelay = tNowUs - tLastMainLoopCall;

                cSwadgeMode->fnMainLoop(mainLoopCallDelay);
                tLastMainLoopCall = tNowUs;
            }

            // If the menu button is being held
            if (0 != timeExitPressed)
            {
                // Figure out for how long
                int64_t tHeldUs = esp_timer_get_time() - timeExitPressed;
                // If it has been held for more than the exit time
                if (tHeldUs > EXIT_TIME_US)
                {
                    // Reset the count
                    timeExitPressed = 0;
                    // Return to the main menu
                    switchToSwadgeMode(&mainMenuMode);
                }
                else
                {
                    // Draw 'progress' bar for exiting. This is done right before the TFT is drawn
                    int16_t numPx = (tHeldUs * TFT_WIDTH) / EXIT_TIME_US;
                    fillDisplayArea(0, TFT_HEIGHT - 10, numPx, TFT_HEIGHT - 6, c520);
                    fillDisplayArea(0, TFT_HEIGHT - 6, numPx, TFT_HEIGHT - 3, c555);
                    fillDisplayArea(0, TFT_HEIGHT - 3, numPx, TFT_HEIGHT, c520);
                }
            }

            // If quick settings should be shown or hidden, do that before drawing the TFT
            if (shouldShowQuickSettings)
            {
                // Lower the flag
                shouldShowQuickSettings = false;

                // Save the current mode
                modeBehindQuickSettings = cSwadgeMode;
                cSwadgeModeInit         = false;
                cSwadgeMode             = &quickSettingsMode;
                // Show the quick settings
                quickSettingsMode.fnEnterMode();
                cSwadgeModeInit = true;
            }
            else if (shouldHideQuickSettings)
            {
                // Lower the flag
                shouldHideQuickSettings = false;
                // Hide the quick settings
                quickSettingsMode.fnExitMode();
                // Restore the mode
                cSwadgeMode = modeBehindQuickSettings;
            }

            // If trophies are not null, draw
            if (NULL != cSwadgeMode->trophyData)
            {
                trophyDraw(&sysFont, mainLoopCallDelay);
            }

            // Draw to the TFT
            drawDisplayTft(cSwadgeMode->fnBackgroundDrawCallback);
        }

        // If the mode should be switched, do it now
        if (NULL != pendingSwadgeMode)
        {
            // We have to do this otherwise the backlight can glitch
            disableTFTBacklight();

            // Prevent bootloader on reboot if rebooting from originally bootloaded instance
            REG_WRITE(RTC_CNTL_OPTION1_REG, 0);

            // Only an issue if originally coming from bootloader. This is actually a ROM function.
            // It prevents the USB from glitching out on the reboot after the reboot after coming
            // out of bootloader
            chip_usb_set_persist_flags(USBDC_PERSIST_ENA);

            // Go to sleep. pendingSwadgeMode will be used after waking up
            esp_sleep_enable_timer_wakeup(1);
            esp_deep_sleep_start();
        }

        // If the switch says it's time to sleep
        if (sleepSwitchShouldSleep())
        {
#if CONFIG_SOC_CPU_CORES_NUM > 1
            i2sTaskRunning = false;
#endif

            // Sleep the ch32
            ch32v003RunBinaryAsset(DEEP_SLEEP_CFUN_BIN);
            // Don't start a specific mode when awoken
            pendingSwadgeMode = NULL;

            // Clear Screen and LEDs
            flushLeds();
            fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);

            // Deinitialize everything (including the swadge mode)
            deinitSystem();
            powerDownPeripherals();

            // Isolate all GPIO except for the sleep pin
            for (gpio_num_t gpio = GPIO_NUM_0; gpio < SOC_RTCIO_PIN_COUNT; gpio++)
            {
                if ((gpio_num_t)GPIO_SLEEP != gpio)
                {
                    rtc_gpio_isolate(gpio);
                }
            }
            // Sleep until the switch wakes the swadge
            esp_deep_sleep_start();
        }

        // Yield to let the rest of the RTOS run
        taskYIELD();
    }

    // Deinitialize the swadge mode
    if (cSwadgeModeInit && NULL != cSwadgeMode->fnExitMode)
    {
        cSwadgeModeInit = false;
        cSwadgeMode->fnExitMode();
    }

    deinitSystem();
}

#if CONFIG_SOC_CPU_CORES_NUM > 1
/**
 * @brief Initialize I2C output and poll it in a forever loop
 *
 * @param arg Unused
 */
static void i2s_task(void* arg __attribute__((unused)))
{
    // Initialize I2S (called DAC for legacy reasons) and MIDI
    initDac(GPIO_SPK, GPIO_SPK_SHDN, dacCallback);
    setDacShutdown(false);
    initGlobalMidiPlayer();

    // Loop almost forever
    while (i2sTaskRunning)
    {
        // Call MIDI functions on core 1
        midiCallFlaggedFuncs();

        // Poll for audio
        dacPoll();

        // let the task breathe to not starve core 1
        taskYIELD();
    }

    // Done looping, deinit what this task initialized
    deinitGlobalMidiPlayer();
    midiCallFlaggedFuncs();
    deinitDac();

    // Delete the task
    vTaskDelete(NULL);
}
#endif

/**
 * @brief Initialize optional hardware peripherals for this Swadge mode
 *
 * Note that single core ESPs use the DAC, while multi-core ESPs use I2S.
 * I2S has no DMA contention with the ADC (like the DAC does), so both can run.
 * I2S setup is handled in i2s_task()
 */
static void initOptionalPeripherals(void)
{
    // Init mic if it is used by the mode
    if (NULL != cSwadgeMode->fnAudioCallback)
    {
#if CONFIG_SOC_CPU_CORES_NUM == 1
        setDacShutdown(true);
#endif

        // Initialize and start the mic as a continuous ADC
        initMic(GPIO_MIC);
        startMic();
    }
    else
    {
        // Otherwise initialize the battery monitor as a oneshot ADC
        initBattmon(GPIO_VMON);

#if CONFIG_SOC_CPU_CORES_NUM == 1
        // Initialize sound output if there is no input
        // Initialize the speaker. The DAC uses the same DMA controller for continuous output,
        // so it can't be initialized at the same time as the microphone
        initDac(GPIO_SPK, GPIO_SPK_SHDN, dacCallback);
        setDacShutdown(false);
        initGlobalMidiPlayer();
        midiCallFlaggedFuncs();
#endif
    }

    // Init esp-now if requested by the mode
    if ((ESP_NOW == cSwadgeMode->wifiMode) || (ESP_NOW_IMMEDIATE == cSwadgeMode->wifiMode))
    {
        initEspNow(&swadgeModeEspNowRecvCb, &swadgeModeEspNowSendCb, GPIO_NUM_NC, GPIO_NUM_NC, UART_NUM_MAX,
                   cSwadgeMode->wifiMode);
    }

    // Init accelerometer
    initAccelerometer(GPIO_I2C_SDA, // SDA
                      GPIO_I2C_SCL, // SCL
                      GPIO_PULLUP_ENABLE);
    if (cSwadgeMode->usesAccelerometer)
    {
        accelIntegrate();
    }
    else
    {
        powerDownAccel();
    }

    // Init the temperature sensor
    if (cSwadgeMode->usesThermometer)
    {
        initTemperatureSensor();
    }

#if defined(CONFIG_HARDWARE_PULSE)
    // Load some default firmware that blinks eyes
    ch32v003RunBinaryAsset(MATRIX_BLINKS_CFUN_BIN);
#endif
}

/**
 * @brief Deinitialize all components in the system
 */
void deinitSystem(void)
{
    // Deinit font and sfx
    freeFont(&sysFont);

    // Deinit the swadge mode
    if (cSwadgeModeInit && NULL != cSwadgeMode->fnExitMode)
    {
        cSwadgeModeInit = false;
        cSwadgeMode->fnExitMode();
    }

    // Deinit software
#if CONFIG_SOC_CPU_CORES_NUM == 1
    deinitGlobalMidiPlayer();
    midiCallFlaggedFuncs();
#endif
    deinitCnfs();

    // Deinitialize hardware components
    deinitAccelerometer();
    deinitButtons();
    deinitTouchPads();
#if CONFIG_SOC_CPU_CORES_NUM == 1
    deinitDac();
#else
    i2sTaskRunning = false;
#endif
    deinitEspNow();
    deinitLeds();
    deinitMic();
    deinitNvs();
    deinitTemperatureSensor();
    deinitTFT();
    deinitUsb();
    deinitBattmon();
}

/**
 * Callback from ESP NOW to the current Swadge mode whenever a packet is
 * received. It routes through user_main.c, which knows what the current mode is
 *
 * @param esp_now_info Information about the transmission, including The MAC addresses
 * @param data     The data which was received
 * @param len      The length of the data which was received
 * @param rssi     The RSSI for this packet, from 1 (weak) to ~90 (touching)
 */
static void swadgeModeEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len,
                                   int8_t rssi)
{
    if (cSwadgeModeInit && NULL != cSwadgeMode->fnEspNowRecvCb)
    {
        cSwadgeMode->fnEspNowRecvCb(esp_now_info, data, len, rssi);
    }
}

/**
 * Callback from ESP NOW to the current Swadge mode whenever a packet is sent
 * It routes through user_main.c, which knows what the current mode is
 *
 * @param mac_addr The MAC address which was transmitted to
 * @param status   The transmission status, either ESP_NOW_SEND_SUCCESS or ESP_NOW_SEND_FAIL
 */
static void swadgeModeEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status)
{
    if (cSwadgeModeInit && NULL != cSwadgeMode->fnEspNowSendCb)
    {
        cSwadgeMode->fnEspNowSendCb(mac_addr, status);
    }
}

/**
 * @brief Set the current Swadge mode
 *
 * @param swadgeMode The new Swadge mode to execute. If NULL, the first mode is switched to
 */
static void setSwadgeMode(void* swadgeMode)
{
    // If no mode is given, switch to the first
    if (NULL == swadgeMode)
    {
        swadgeMode = &mainMenuMode;
    }

    // Stop the prior mode
    cSwadgeModeInit = false;
    if (cSwadgeMode->fnExitMode)
    {
        cSwadgeMode->fnExitMode();
    }

    // Set and start the new mode
    cSwadgeMode = swadgeMode;
    if (cSwadgeMode->fnEnterMode)
    {
        if (NULL != cSwadgeMode->trophyData)
        {
            trophySystemInit(cSwadgeMode->trophyData, cSwadgeMode->modeName);
        }
        cSwadgeMode->fnEnterMode();
    }
    cSwadgeModeInit = true;
}

/**
 * Set up variables to synchronously switch the swadge mode in the main loop
 *
 * @param mode A pointer to the mode to switch to
 */
void switchToSwadgeMode(const swadgeMode_t* mode)
{
    // Set the framerate back to default
    setFrameRateUs(DEFAULT_FRAME_RATE_US);

    pendingSwadgeMode = mode;
}

/**
 * @brief Switch to the pending Swadge mode without restarting the system
 */
void softSwitchToPendingSwadge(void)
{
    if (pendingSwadgeMode)
    {
        // Exit the current mode
        cSwadgeModeInit = false;
        if (NULL != cSwadgeMode->fnExitMode)
        {
            cSwadgeMode->fnExitMode();
        }

        // Stop the music
        globalMidiPlayerStop(true);

        // Switch the mode pointer
        cSwadgeMode       = pendingSwadgeMode;
        pendingSwadgeMode = NULL;

        // Initialize optional peripherals for this mode
        initOptionalPeripherals();

        // Enter the next mode
        if (NULL != cSwadgeMode->fnEnterMode)
        {
            if (NULL != cSwadgeMode->trophyData)
            {
                trophySystemInit(cSwadgeMode->trophyData, cSwadgeMode->modeName);
            }
            cSwadgeMode->fnEnterMode();
        }
        cSwadgeModeInit = true;

        // Reenable the TFT backlight
        enableTFTBacklight();
    }
}

/**
 * @brief Service the queue of button events that caused interrupts
 * This only returns a single event, even if there are multiple in the queue
 * This function may be called multiple times in a row to completely empty the queue
 *
 * This is a wrapper for checkButtonQueue() which also monitors the button to return to the main menu
 *
 * @param evt If an event occurred, return it through this argument
 * @return true if an event occurred, false if nothing happened
 */
bool checkButtonQueueWrapper(buttonEvt_t* evt)
{
    // Check the button queue
    bool retval = checkButtonQueue(evt);

    // Check for intercept
    if (retval &&                            // If there was a button press
        (!cSwadgeMode->overrideSelectBtn) && // And PB_SELECT isn't overridden
        (evt->button == PB_SELECT))          // And the button was PB_SELECT
    {
        if (evt->down)
        {
            // Button was pressed, start the timer
            timeExitPressed = esp_timer_get_time();
        }
        else
        {
            // Button was released, stop the timer
            timeExitPressed = 0;

            // If the mode hasn't exited yet, toggle quick settings
            if (cSwadgeMode != &quickSettingsMode)
            {
                shouldShowQuickSettings = true;
            }
            else
            {
                shouldHideQuickSettings = true;
            }
        }

        // Don't pass this button to the mode
        retval = false;
    }

    // Return if there was an event or not
    return retval;
}

void openQuickSettings(void)
{
    if (cSwadgeMode != &quickSettingsMode && !shouldHideQuickSettings)
    {
        shouldShowQuickSettings = true;
    }
}

/**
 * @brief Set the framerate, in microseconds
 *
 * @param newFrameRateUs The time between frame draws, in microseconds
 */
void setFrameRateUs(uint32_t newFrameRateUs)
{
    frameRateUs = newFrameRateUs;
}

/**
 * @brief Get the current framerate, in microseconds
 *
 * @return uint32_t The time between frame draws, in microseconds
 */
uint32_t getFrameRateUs(void)
{
    return frameRateUs;
}

/**
 * @brief
 *
 * @param samples
 * @param len
 */
void dacCallback(int16_t* samples, int16_t len)
{
    // If there is a DAC callback for the current mode
    if (cSwadgeModeInit && cSwadgeMode->fnDacCb)
    {
        // Call that
        cSwadgeMode->fnDacCb(samples, len);
    }
    else
    {
        // Otherwise use the song player
        globalMidiPlayerFillBuffer(samples, len);
    }
}

/**
 * @brief Enable the speaker (and battery monitor) and disable the microphone
 *
 * Note that this does not actually modify speaker behavior for multi-core systems.
 * This is because the ADC and I2S don't have DMA contention
 */
void switchToSpeaker(void)
{
    // Stop the microphone
    stopMic();
    deinitMic();

#if CONFIG_SOC_CPU_CORES_NUM == 1
    // Start the speaker
    initDac(GPIO_SPK, GPIO_SPK_SHDN, dacCallback);
    setDacShutdown(false);
    initGlobalMidiPlayer();
    midiCallFlaggedFuncs();
#endif

    // Start battery monitoring
    initBattmon(GPIO_VMON);
}

/**
 * @brief Enable the microphone and disable the speaker (and battery monitor)
 *
 * Note that this does not actually modify speaker behavior for multi-core systems.
 * This is because the ADC and I2S don't have DMA contention
 */
void switchToMicrophone(void)
{
    // Stop battery monitoring
    deinitBattmon();

#if CONFIG_SOC_CPU_CORES_NUM == 1
    // Stop the speaker
    globalMidiPlayerStop(true);
    deinitGlobalMidiPlayer();
    midiCallFlaggedFuncs();
    setDacShutdown(true);
    deinitDac();
#endif
    // Reset the IIR
    samp_iir = 0;

    // Initialize and start the mic as a continuous ADC
    initMic(GPIO_MIC);
    startMic();
}

/**
 * @brief Power down all hardware peripherals
 */
void powerDownPeripherals(void)
{
    powerDownBattmon();
    powerDownButtons();
    powerDownTouchPads();
    powerDownDac();
    powerDownEspNow();
    powerDownAccel();
    powerDownLed();
    powerDownMic();
    powerDownTemperatureSensor();
    powerDownTft();
    powerDownUsb();
}

/**
 * @brief Power up all hardware peripherals
 */
void powerUpPeripherals(void)
{
    // Always powered up
    powerUpButtons();
    powerUpTouchPads();
    powerUpLed();
    powerUpUsb();
    powerUpTft();

    // One or the other
    if (NULL != cSwadgeMode->fnAudioCallback)
    {
        powerUpMic();
    }
    else
    {
        powerUpDac();
        powerUpBattmon();
    }

    // Optional peripherals
    if (NO_WIFI != cSwadgeMode->wifiMode)
    {
        powerUpEspNow();
    }

    if (cSwadgeMode->usesAccelerometer)
    {
        powerUpAccel();
    }

    if (cSwadgeMode->usesThermometer)
    {
        powerUpTemperatureSensor();
    }
}

/**
 * @brief Get the Sys Ibm Font. Font is pre-loaded fto ensure a font is always available for devs to use.
 *
 */
font_t* getSysFont(void)
{
    return &sysFont;
}
