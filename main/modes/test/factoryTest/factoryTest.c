//==============================================================================
// Includes
//==============================================================================

#include <stdlib.h>

#include <esp_log.h>
#include <esp_timer.h>

#include "embeddedOut.h"
#include "hdw-led.h"
#include "settingsManager.h"
#include "touchTest.h"

#include "factoryTest.h"
#include "mainMenu.h"
#include "esp_sleep.h"

//==============================================================================
// Defines
//==============================================================================

#define BTN_RADIUS 10
#define BTN_DIA    (BTN_RADIUS * 2)
#define AB_SEP     6
#define DPAD_SEP   15

#define ACCEL_BAR_WIDTH    8
#define ACCEL_BAR_CENT     150
#define MAX_ACCEL_BAR_SIZE 40

#define ON_OFF_TEST 0

#if (defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
     || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    #define NUM_TOUCH_STRIPS 2
    #define NUM_TOUCH_ZONES  10

    #define LT_X     200
    #define LT_Y     34
    #define LT_W     20
    #define LT_Z     10
    #define LT_H     (NUM_TOUCH_ZONES * LT_Z)
    #define LT_SPACE 8
#else
    #define TOUCHBAR_WIDTH  60
    #define TOUCHBAR_HEIGHT 60
    #define TOUCHBAR_Y_OFF  32
#endif

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    BTN_NOT_PRESSED,
    BTN_PRESSED,
    BTN_RELEASED
} testButtonState_t;

typedef enum
{
    R_RISING,
    R_FALLING,
    G_RISING,
    G_FALLING,
    B_RISING,
    B_FALLING
} testLedState_t;

//==============================================================================
// Functions Prototypes
//==============================================================================

void testEnterMode(void);
void testExitMode(void);
void testMainLoop(int64_t elapsedUs);
void testAudioCb(uint16_t* samples, uint32_t sampleCnt);
void testProcessButtons(buttonEvt_t* evt);
uint8_t touchJoystickToTouchIdx(touchJoystick_t touchJoystick);
touchJoystick_t touchIdxToTouchJoystick(uint8_t touchIdx);
void testReadAndValidateTouch(void);
void testReadAndValidateAccelerometer(void);

void plotButtonState(int16_t x, int16_t y, testButtonState_t state);
#if !(defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
      || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
static void touchFillCircleSegments(int16_t x, int16_t y, int16_t r, int16_t segs, bool center);
#endif

static void testEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len, int8_t rssi);
static void testEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status);

//==============================================================================
// Variables
//==============================================================================

typedef struct
{
    font_t ibm_vga8;
    wsg_t kd_idle0;
    wsg_t kd_idle1;
    uint64_t tSpriteElapsedUs;
    uint8_t spriteFrame;
    // Microphone test
    dft32_data dd;
    embeddedNf_data end;
    embeddedOut_data eod;
    uint8_t samplesProcessed;
    uint16_t maxValue;
    // Buzzers
    midiFile_t song;
    bool spkActive;
    // Button
    testButtonState_t buttonStates[8];
#if (defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
     || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    // Touch is two linear 5-segment strips
    bool touched[NUM_TOUCH_STRIPS];
    int32_t touchPositions[NUM_TOUCH_STRIPS];
    testButtonState_t touchStates[NUM_TOUCH_STRIPS * NUM_TOUCH_ZONES];
#else
    // Touch, as an 8-way joystick with center deadzone
    testButtonState_t touchStates[9];
    uint8_t lastTouchStateIdx;
    touchJoystick_t touchJoystick;
    bool touched;
    int32_t touchAngle;
    int32_t touchRadius;
#endif
    // Accelerometer
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t ox;
    int16_t oy;
    int16_t oz;
    int32_t stability;
    int32_t accelFlags;
    // LED
    led_t cLed;
    testLedState_t ledState;
    uint64_t tLedElapsedUs;
    // Test results
    bool buttonsPassed;
    bool touchPassed;
    bool accelPassed;
    bool micPassed;
    // ESPNOW timer
    int32_t broadcastTimer;
} factoryTest_t;

factoryTest_t* test;

const char factoryTestName[] = "Factory Test";

swadgeMode_t factoryTestMode = {
    .modeName                 = factoryTestName,
    .wifiMode                 = ESP_NOW,
    .overrideUsb              = false,
    .usesAccelerometer        = true,
    .usesThermometer          = true,
    .overrideSelectBtn        = true,
    .fnEnterMode              = testEnterMode,
    .fnExitMode               = testExitMode,
    .fnMainLoop               = testMainLoop,
    .fnAudioCallback          = testAudioCb,
    .fnBackgroundDrawCallback = NULL,
    .fnEspNowRecvCb           = testEspNowRecvCb,
    .fnEspNowSendCb           = testEspNowSendCb,
    .fnAdvancedUSB            = NULL,
};

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Enter test mode, allocate memory, initialize code
 */
void testEnterMode(void)
{
#if ON_OFF_TEST
    // Test power down and up
    powerDownPeripherals();
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    powerUpPeripherals();
    vTaskDelay(1000 / portTICK_PERIOD_MS);
#endif

    // Allocate memory for this mode
    test = (factoryTest_t*)heap_caps_calloc(1, sizeof(factoryTest_t), MALLOC_CAP_8BIT);

    // Load a font
    loadFont(IBM_VGA_8_FONT, &test->ibm_vga8, true);

    // Load a sprite
    loadWsg(KID_0_WSG, &test->kd_idle0, true);
    loadWsg(KID_1_WSG, &test->kd_idle1, true);

#if !(defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
      || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    // Init last touchState index to indicate no previous state
    test->lastTouchStateIdx = UINT8_MAX;
#endif

    // Init CC
    InitColorChord(&test->end, &test->dd);
    test->maxValue = 1;

    // Temporarily set the buzzer to full volume
    globalMidiPlayerSetVolume(MIDI_BGM, MAX_VOLUME);
    globalMidiPlayerSetVolume(MIDI_SFX, MAX_VOLUME);

    // Set the mic to listen
    setMicGainSetting(MAX_MIC_GAIN);

    // Play a song
    loadMidiFile(ADVENTURE_AWAITS_MID, &test->song, true);
    switchToSpeaker();
    midiPlayer_t* player = globalMidiPlayerGet(MIDI_BGM);
    midiGmOn(player);
    midiSetFile(player, &test->song);
    player->loop = true;
    midiPause(player, false);
    test->spkActive = true;

    // Clear out accel setting.
    accelSetRegistersAndReset();
    accelPerformCal();

    // Load firmware that turns all LEDs on, then sweeps horizontal and vertical test patterns
#if defined(CONFIG_HARDWARE_PULSE)
    ch32v003RunBinaryAsset(MATRIX_FACTORY_CFUN_BIN);
#endif

    // Set NVM to indicate test not passed yet
    // setTestModePassedSetting(false);
}

/**
 * @brief Exit test mode, free memory
 */
void testExitMode(void)
{
    freeFont(&test->ibm_vga8);
    freeWsg(&test->kd_idle0);
    freeWsg(&test->kd_idle1);
    unloadMidiFile(&test->song);
    heap_caps_free(test);
}

/**
 * @brief This is the main loop, and it draws to the TFT
 *
 * @param elapsedUs unused
 */
void testMainLoop(int64_t elapsedUs __attribute__((unused)))
{
    // Process button events
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        testProcessButtons(&evt);
    }

    testReadAndValidateTouch();
    testReadAndValidateAccelerometer();

    // If everything but the mic passed, and the mic isn't active
    if (test->spkActive && test->buttonsPassed && test->touchPassed && test->accelPassed)
    {
        // Switch to microphone mode
        test->spkActive = false;
        switchToMicrophone();
    }

    // Check for a test pass
    if (test->buttonsPassed && test->touchPassed && test->accelPassed && test->micPassed)
    {
        // Set NVM to indicate the test passed
        setTestModePassedSetting(true);

        if (getTestModePassedSetting())
        {
            switchToSwadgeMode(&mainMenuMode);
        }
    }

    // Clear everything
    clearPxTft();

    // Draw the spectrum as a bar graph. Figure out bar and margin size
    int16_t binWidth  = (TFT_WIDTH / FIX_BINS);
    int16_t binMargin = (TFT_WIDTH - (binWidth * FIX_BINS)) / 2;

    // Find the max value
    for (uint16_t i = 0; i < FIX_BINS; i++)
    {
        if (test->end.fuzzed_bins[i] > test->maxValue)
        {
            test->maxValue = test->end.fuzzed_bins[i];
        }
    }

    // Plot the bars
    int32_t energy = 0;
    for (uint16_t i = 0; i < FIX_BINS; i++)
    {
        energy += test->end.fuzzed_bins[i];
        uint8_t height       = ((TFT_HEIGHT / 2) * test->end.fuzzed_bins[i]) / test->maxValue;
        paletteColor_t color = test->micPassed ? c050 : c500; // paletteHsvToHex((i * 256) / FIX_BINS, 255, 255);
        int16_t x0           = binMargin + (i * binWidth);
        int16_t x1           = binMargin + ((i + 1) * binWidth);
        // Big enough, fill an area
        fillDisplayArea(x0, TFT_HEIGHT - height, x1, TFT_HEIGHT, color);
    }

    // Only count energy toward a pass once we've actually switched to mic input
    if (!test->spkActive && energy > 100000)
    {
        test->micPassed = true;
    }

    // Draw button states
    int16_t centerLine = TFT_HEIGHT / 4;
    int16_t btnX       = BTN_DIA;

    // PB_LEFT
    plotButtonState(btnX, centerLine, test->buttonStates[2]);
    btnX += DPAD_SEP;
    // PB_UP
    plotButtonState(btnX, centerLine - DPAD_SEP, test->buttonStates[0]);
    // PB_DOWN
    plotButtonState(btnX, centerLine + DPAD_SEP, test->buttonStates[1]);
    btnX += DPAD_SEP;
    // PB_RIGHT
    plotButtonState(btnX, centerLine, test->buttonStates[3]);
    btnX += BTN_DIA + 4;

    // PB_SELECT
    plotButtonState(btnX, centerLine, test->buttonStates[7]);
    btnX += BTN_DIA + 2;
    // PB_START
    plotButtonState(btnX, centerLine, test->buttonStates[6]);
    btnX += BTN_DIA + 4;

    // PB_B
    plotButtonState(btnX, centerLine + AB_SEP, test->buttonStates[5]);
    btnX += BTN_DIA + 2;
    // PB_A
    plotButtonState(btnX, centerLine - AB_SEP, test->buttonStates[4]);

    paletteColor_t accelColor = c500;
    if (test->accelPassed)
    {
        accelColor = c050;
    }

    // Plot X accel
    int16_t barDelta    = ((test->x) * MAX_ACCEL_BAR_SIZE) / 256;
    int16_t barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b1001) == 0b1001) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 2, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot Y accel
    barDelta    = ((test->y) * MAX_ACCEL_BAR_SIZE) / 256;
    barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b10010) == 0b10010) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 3, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 4, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot Z accel
    barDelta    = ((test->z) * MAX_ACCEL_BAR_SIZE) / 256;
    barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b100100) == 0b100100) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 5, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 6, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot orient X
    barDelta    = ((test->ox) * MAX_ACCEL_BAR_SIZE) / 256;
    barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b1001000000) == 0b1001000000) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 7, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 8, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot orient Y accel
    barDelta    = ((test->oy) * MAX_ACCEL_BAR_SIZE) / 256;
    barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b10010000000) == 0b10010000000) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 9, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 10, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot orientZ accel
    barDelta    = ((test->oz) * MAX_ACCEL_BAR_SIZE) / 256;
    barDeltaInv = -barDelta;
    if (barDelta < 0)
        barDelta = 0;
    if (barDeltaInv < 0)
        barDeltaInv = 0;
    accelColor = ((test->accelFlags & 0b100100000000) == 0b100100000000) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 11, ACCEL_BAR_CENT - barDeltaInv, ACCEL_BAR_WIDTH * 12, ACCEL_BAR_CENT + barDelta,
                    accelColor);

    // Plot stability accel
    barDelta = MAX_ACCEL_BAR_SIZE - (test->stability);
    if (barDelta < -MAX_ACCEL_BAR_SIZE)
        barDelta = -MAX_ACCEL_BAR_SIZE;
    accelColor = ((test->accelFlags & 0b1000000000000) == 0b1000000000000) ? c050 : c500;
    fillDisplayArea(ACCEL_BAR_WIDTH * 13, ACCEL_BAR_CENT + barDelta, ACCEL_BAR_WIDTH * 14,
                    ACCEL_BAR_CENT + MAX_ACCEL_BAR_SIZE, accelColor);

#if (defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
     || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
    // Draw linear touch strips. For each strip
    for (int32_t sIdx = 0; sIdx < NUM_TOUCH_STRIPS; sIdx++)
    {
        // Get that strip's X offset
        int32_t xOff = LT_X + (sIdx * (LT_W + LT_SPACE));

        // Draw an outline
        drawRect(xOff, LT_Y, xOff + LT_W, LT_Y + LT_H, c500);

        // For each zone in that strip
        for (int32_t zIdx = 0; zIdx < NUM_TOUCH_ZONES; zIdx++)
        {
            // Pick a color based on the touch state
            testButtonState_t state = test->touchStates[(sIdx * NUM_TOUCH_ZONES) + zIdx];
            paletteColor_t c        = cTransparent;
            if (BTN_PRESSED == state)
            {
                c = c005;
            }
            else if (BTN_RELEASED == state)
            {
                c = c050;
            }

            // Fill the zone if not transparent
            if (cTransparent != c)
            {
                fillDisplayArea(xOff,                 //
                                LT_Y + (LT_Z * zIdx), //
                                xOff + LT_W,          //
                                LT_Y + (LT_Z * (zIdx + 1)), c);
            }
        }

        // If there is a current touch
        if (test->touched[sIdx])
        {
            // Draw a line where the touch is
            int32_t touchY = LT_Y + ((LT_H * test->touchPositions[sIdx]) / 1024);
            fillDisplayArea(xOff, touchY - 1, xOff + LT_W, touchY + 2, c044);
        }
    }
#else
    // Draw the 8-direction touchpad with center circle
    int16_t barY  = TOUCHBAR_Y_OFF;
    int16_t tBarX = TFT_WIDTH - TOUCHBAR_WIDTH;
    int16_t tBarY = barY + 4 + TOUCHBAR_HEIGHT / 2 + test->ibm_vga8.height + 15;
    int16_t rSize = 35;
    touchDrawCircle(&test->ibm_vga8, "Touch Pad", tBarX, tBarY, rSize, 8, true, test->touched, test->touchJoystick);
    touchFillCircleSegments(tBarX, tBarY, rSize, 8, true);

    // Draw a dot indicating the analog touch spot
    drawCircleFilled(tBarX + getCos1024(test->touchAngle) * test->touchRadius / 1024 * rSize / 1024,
                     tBarY - getSin1024(test->touchAngle) * test->touchRadius / 1024 * rSize / 1024, 3,
                     test->touched ? c500 : c333);
#endif

    // Plot some text depending on test status
    char dbgStr[32] = {0};
    if (false == test->buttonsPassed)
    {
        sprintf(dbgStr, "Test Buttons");
    }
    else if (false == test->touchPassed)
    {
        sprintf(dbgStr, "Test Touch Pad");
    }
    else if (false == test->accelPassed)
    {
        sprintf(dbgStr, "Test Accelerometer");
    }
    else if (false == test->micPassed)
    {
        sprintf(dbgStr, "Test Microphone");
    }
    else if (getTestModePassedSetting())
    {
        sprintf(dbgStr, "All Tests Passed");
    }

    int16_t tWidth = textWidth(&test->ibm_vga8, dbgStr);
    drawText(&test->ibm_vga8, c555, dbgStr, (TFT_WIDTH - tWidth) / 2, 0);

    sprintf(dbgStr, "Verify LEDs");
    if (test->spkActive)
    {
        strcat(dbgStr, " and Speaker");
    }
    tWidth = textWidth(&test->ibm_vga8, dbgStr);
    drawText(&test->ibm_vga8, c555, dbgStr, (TFT_WIDTH - tWidth) / 2, test->ibm_vga8.height + 8);

    // Animate a sprite
    test->tSpriteElapsedUs += elapsedUs;
    while (test->tSpriteElapsedUs >= 500000)
    {
        test->tSpriteElapsedUs -= 500000;
        test->spriteFrame = (test->spriteFrame + 1) % 2;
    }

    // Draw the sprite
    drawWsg(0 == test->spriteFrame ? &test->kd_idle0 : &test->kd_idle1, //
            125, 90, false, false, 0);

    // Pulse LEDs, each color for 1s
    test->tLedElapsedUs += elapsedUs;
    while (test->tLedElapsedUs >= (1000000 / 512))
    {
        test->tLedElapsedUs -= (1000000 / 512);
        switch (test->ledState)
        {
            case R_RISING:
            {
                test->cLed.r++;
                if (255 == test->cLed.r)
                {
                    test->ledState = R_FALLING;
                }
                break;
            }
            case R_FALLING:
            {
                test->cLed.r--;
                if (0 == test->cLed.r)
                {
                    test->ledState = G_RISING;
                }
                break;
            }
            case G_RISING:
            {
                test->cLed.g++;
                if (255 == test->cLed.g)
                {
                    test->ledState = G_FALLING;
                }
                break;
            }
            case G_FALLING:
            {
                test->cLed.g--;
                if (0 == test->cLed.g)
                {
                    test->ledState = B_RISING;
                }
                break;
            }
            case B_RISING:
            {
                test->cLed.b++;
                if (255 == test->cLed.b)
                {
                    test->ledState = B_FALLING;
                }
                break;
            }
            case B_FALLING:
            {
                test->cLed.b--;
                if (0 == test->cLed.b)
                {
                    test->ledState = R_RISING;
                }
                break;
            }
        }
    }

    // Display LEDs
    led_t leds[CONFIG_NUM_LEDS] = {0};
    for (uint8_t i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        leds[i].r = test->cLed.r;
        leds[i].g = test->cLed.g;
        leds[i].b = test->cLed.b;
    }
    setLeds(leds, CONFIG_NUM_LEDS);

    // Display core temperature
    char temperatureStr[32] = {0};
    snprintf(temperatureStr, sizeof(temperatureStr) - 1, "%.1fC", readTemperatureSensor());
    drawText(&test->ibm_vga8, c555, temperatureStr, 221 - textWidth(&test->ibm_vga8, temperatureStr) / 2, 140);

    // Send an ESP NOW packet every 1s
    RUN_TIMER_EVERY(test->broadcastTimer, 1000000, elapsedUs, {
        const char bcastStr[] = "BROADCAST";
        espNowSend(bcastStr, sizeof(bcastStr));
    });
}

/**
 * @brief Helper function to draw button statuses to the TFT
 *
 * @param x
 * @param y
 * @param state
 */
void plotButtonState(int16_t x, int16_t y, testButtonState_t state)
{
    switch (state)
    {
        case BTN_NOT_PRESSED:
        {
            drawCircle(x, y, BTN_RADIUS, c500);
            break;
        }
        case BTN_PRESSED:
        {
            drawCircleFilled(x, y, BTN_RADIUS, c005);
            break;
        }
        case BTN_RELEASED:
        {
            drawCircleFilled(x, y, BTN_RADIUS, c050);
            break;
        }
    }
}

/**
 * @brief Button callback, used to change settings
 *
 * @param evt The button event
 */
void testProcessButtons(buttonEvt_t* evt)
{
    // Find the button index based on bit
    uint8_t btnIdx = 0;
    switch (evt->button)
    {
        case PB_UP:
        {
            btnIdx = 0;
            break;
        }
        case PB_DOWN:
        {
            btnIdx = 1;
            break;
        }
        case PB_LEFT:
        {
            btnIdx = 2;
            break;
        }
        case PB_RIGHT:
        {
            btnIdx = 3;
            break;
        }
        case PB_A:
        {
            btnIdx = 4;
            break;
        }
        case PB_B:
        {
            btnIdx = 5;
            break;
        }
        case PB_START:
        {
            btnIdx = 6;
            break;
        }
        case PB_SELECT:
        {
            btnIdx = 7;
            break;
        }
        default:
        {
            return;
        }
    }

    // Transition states
    if (evt->down)
    {
        if (BTN_NOT_PRESSED == test->buttonStates[btnIdx])
        {
            test->buttonStates[btnIdx] = BTN_PRESSED;
        }
    }
    else
    {
        if (BTN_PRESSED == test->buttonStates[btnIdx])
        {
            test->buttonStates[btnIdx] = BTN_RELEASED;
        }
    }

    // Check if all buttons have passed
    test->buttonsPassed = true;
    for (uint8_t i = 0; i < 8; i++)
    {
        if (BTN_RELEASED != test->buttonStates[i])
        {
            test->buttonsPassed = false;
        }
    }
}

uint8_t touchJoystickToTouchIdx(touchJoystick_t touchJoystick)
{
    switch (touchJoystick)
    {
        case TB_CENTER:
            return 0;
        case TB_RIGHT:
            return 1;
        case TB_UP:
            return 2;
        case TB_LEFT:
            return 3;
        case TB_DOWN:
            return 4;
        case TB_UP_RIGHT:
            return 5;
        case TB_UP_LEFT:
            return 6;
        case TB_DOWN_LEFT:
            return 7;
        case TB_DOWN_RIGHT:
            return 8;
        default:
            return UINT8_MAX;
    }
}

touchJoystick_t touchIdxToTouchJoystick(uint8_t touchIdx)
{
    switch (touchIdx)
    {
        case 0:
            return TB_CENTER;
        case 1:
            return TB_RIGHT;
        case 2:
            return TB_UP;
        case 3:
            return TB_LEFT;
        case 4:
            return TB_DOWN;
        case 5:
            return TB_UP_RIGHT;
        case 6:
            return TB_UP_LEFT;
        case 7:
            return TB_DOWN_LEFT;
        case 8:
            return TB_DOWN_RIGHT;
        default:
            return UINT8_MAX;
    }
}

/**
 * @brief Read, save, and validate touch
 *
 */
void testReadAndValidateTouch(void)
{
#if (defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
     || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))

    // Read the touch strips
    linearTouch_t touches[NUM_TOUCH_STRIPS] = {0};
    if (NUM_TOUCH_STRIPS == getTouchLinear(touches, NUM_TOUCH_STRIPS))
    {
        // For each strip
        for (int32_t sIdx = 0; sIdx < NUM_TOUCH_STRIPS; sIdx++)
        {
            linearTouch_t* strip = &touches[sIdx];

            // If there is a touch
            if (strip->touched)
            {
                test->touched[sIdx]        = true;
                test->touchPositions[sIdx] = strip->position;

                // Find the touched zone
                int32_t touchedZone = (strip->position * NUM_TOUCH_ZONES) / 1024;

                // For each zone
                for (int32_t zIdx = 0; zIdx < NUM_TOUCH_ZONES; zIdx++)
                {
                    testButtonState_t* state = &test->touchStates[(NUM_TOUCH_ZONES * sIdx) + zIdx];

                    // Mark the touched zone as touched
                    if (touchedZone == zIdx)
                    {
                        // Mark the zone as touched
                        if (BTN_NOT_PRESSED == *state)
                        {
                            *state = BTN_PRESSED;
                        }
                    }
                    // And other zones as released
                    else if (BTN_PRESSED == *state)
                    {
                        *state = BTN_RELEASED;
                    }
                }
            }
            else
            {
                test->touched[sIdx]        = false;
                test->touchPositions[sIdx] = 0;

                // No touches, so for each zone
                for (int32_t zIdx = 0; zIdx < NUM_TOUCH_ZONES; zIdx++)
                {
                    // Release all zones
                    testButtonState_t* state = &test->touchStates[(NUM_TOUCH_ZONES * sIdx) + zIdx];
                    if (BTN_PRESSED == *state)
                    {
                        *state = BTN_RELEASED;
                    }
                }
            }
        }

        // Check if all buttons have passed
        test->touchPassed = true;
        for (uint8_t i = 0; i < NUM_TOUCH_STRIPS * NUM_TOUCH_ZONES; i++)
        {
            if (BTN_RELEASED != test->touchStates[i])
            {
                test->touchPassed = false;
            }
        }
    }
#else
    int32_t intensity;
    test->touched = getTouchJoystick(&test->touchAngle, &test->touchRadius, &intensity);

    // Transition states
    if (test->touched)
    {
        test->touchJoystick = getTouchJoystickZones(test->touchAngle, test->touchRadius, true, true);
        uint8_t pad         = touchJoystickToTouchIdx(test->touchJoystick);
        if (pad == UINT8_MAX)
        {
            return;
        }

        if (BTN_NOT_PRESSED == test->touchStates[pad])
        {
            test->touchStates[pad] = BTN_PRESSED;
        }

        if (test->lastTouchStateIdx != UINT8_MAX && pad != test->lastTouchStateIdx)
        {
            if (BTN_PRESSED == test->touchStates[test->lastTouchStateIdx])
            {
                test->touchStates[test->lastTouchStateIdx] = BTN_RELEASED;
            }
        }

        test->lastTouchStateIdx = pad;
    }
    else if (test->lastTouchStateIdx != UINT8_MAX)
    {
        if (BTN_PRESSED == test->touchStates[test->lastTouchStateIdx])
        {
            test->touchStates[test->lastTouchStateIdx] = BTN_RELEASED;
        }
    }

    // Check if all buttons have passed
    test->touchPassed = true;
    for (uint8_t i = 0; i < 9; i++)
    {
        if (BTN_RELEASED != test->touchStates[i])
        {
            test->touchPassed = false;
        }
    }
#endif
}

/**
 * @brief Audio callback. Take the samples and pass them to test
 *
 * @param samples The samples to process
 * @param sampleCnt The number of samples to process
 */
void testAudioCb(uint16_t* samples, uint32_t sampleCnt)
{
    // For each sample
    for (uint32_t idx = 0; idx < sampleCnt; idx++)
    {
        // Push to test
        PushSample32(&test->dd, samples[idx]);

        // If 128 samples have been pushed
        test->samplesProcessed++;
        if (test->samplesProcessed >= 128)
        {
            // Update LEDs
            test->samplesProcessed = 0;
            HandleFrameInfo(&test->end, &test->dd);

            // Keep track of max value for the spectrogram
            int16_t maxVal = 0;
            for (uint16_t i = 0; i < FIX_BINS; i++)
            {
                if (test->end.fuzzed_bins[i] > maxVal)
                {
                    maxVal = test->end.fuzzed_bins[i];
                }
            }

            // If already passed, just return
            if (true == test->micPassed)
            {
                return;
            }
        }
    }
}

/**
 * @brief Read, save, and validate accelerometer data
 *
 */
void testReadAndValidateAccelerometer(void)
{
    // Read accel
    int16_t x, y, z;
    int16_t ox, oy, oz;

    if (accelIntegrate() < 0)
        return;

    accelGetAccelVecRaw(&x, &y, &z);
    accelGetOrientVec(&ox, &oy, &oz);

    // Save accel values
    test->x         = x;
    test->y         = y;
    test->z         = z;
    test->ox        = ox;
    test->oy        = oy;
    test->oz        = oz;
    float fStab     = accelGetStdDevInCal();
    test->stability = fStab * 200.0f;

    if (x > 150)
        test->accelFlags |= 1;
    if (y > 150)
        test->accelFlags |= 2;
    if (z > 150)
        test->accelFlags |= 4;
    if (x < -150)
        test->accelFlags |= 8;
    if (y < -150)
        test->accelFlags |= 16;
    if (z < -150)
        test->accelFlags |= 32;

    if (ox > 150)
        test->accelFlags |= 64;
    if (oy > 150)
        test->accelFlags |= 128;
    if (oz > 150)
        test->accelFlags |= 256;
    if (ox < -150)
        test->accelFlags |= 512;
    if (oy < -150)
        test->accelFlags |= 1024;
    if (oz < -150)
        test->accelFlags |= 2048;
    if (fStab < 0.00001f)
        test->accelFlags |= 4096;

    // Make sure all values are nonzero
    if (test->accelFlags == 0b1111111111111)
    {
        test->accelPassed = true;
    }
}

#if !(defined(CONFIG_HARDWARE_FAIRY_PROTO) || defined(CONFIG_HARDWARE_FAIRY_SAMPLE) \
      || defined(CONFIG_HARDWARE_FAIRY_PRODUCTION))
static void touchFillCircleSegments(int16_t x, int16_t y, int16_t r, int16_t segs, bool center)
{
    uint8_t numTouchElem = (ARRAY_SIZE(test->touchStates));
    for (uint8_t touchIdx = 0; touchIdx < numTouchElem; touchIdx++)
    {
        paletteColor_t color;
        switch (test->touchStates[touchIdx])
        {
            case BTN_PRESSED:
            {
                color = c005;
                break;
            }
            case BTN_RELEASED:
            {
                color = c050;
                break;
            }
            case BTN_NOT_PRESSED:
            default:
            {
                color = cTransparent;
            }
        }

        int16_t angle = 0;
        int16_t fillR = r / 2;
        switch (touchIdxToTouchJoystick(touchIdx))
        {
            case TB_CENTER:
                angle = 0;
                fillR = 0;
                break;

            case TB_RIGHT:
                angle = 0;
                break;

            case TB_UP | TB_RIGHT:
                angle = 45;
                break;

            case TB_UP:
                angle = 90;
                break;

            case TB_UP | TB_LEFT:
                angle = 135;
                break;

            case TB_LEFT:
                angle = 180;
                break;

            case TB_DOWN | TB_LEFT:
                angle = 225;
                break;

            case TB_DOWN:
                angle = 270;
                break;

            case TB_DOWN | TB_RIGHT:
                angle = 315;
                break;
        }

        if (color != cTransparent)
        {
            // Fill in the segment
            floodFill(x + getCos1024(angle) * fillR / 1024, y - getSin1024(angle) * fillR / 1024, color, x - r - 1,
                      y - r - 1, x + r + 1, y + r + 1);
        }
    }
}
#endif

static void testEspNowRecvCb(const esp_now_recv_info_t* esp_now_info, const uint8_t* data, uint8_t len, int8_t rssi)
{
    ESP_LOGI("NOW", "RX");
}

static void testEspNowSendCb(const uint8_t* mac_addr, esp_now_send_status_t status)
{
    ESP_LOGI("NOW", "TX %s", (ESP_NOW_SEND_SUCCESS == status) ? "Success" : "Fail");
}
