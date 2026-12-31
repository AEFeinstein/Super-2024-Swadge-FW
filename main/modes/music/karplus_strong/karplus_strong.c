//==============================================================================
// Includes
//==============================================================================

#include "karplus_strong.h"
#include "fp_math.h"

//==============================================================================
// Defines
//==============================================================================

#define NUM_STRINGS    6
#define CHORDS_PER_SET 5

//==============================================================================
// Enums
//==============================================================================

// In q24_8
typedef enum
{
    E2  = 21096,
    F2  = 22351,
    Fs2 = 23680,
    G2  = 25088,
    Gs2 = 26579,
    A2  = 28160,
    As2 = 29834,
    B2  = 31609,
    C3  = 33488,
    Cs3 = 35479,
    D3  = 37589,
    Ds3 = 39824,
    E3  = 42192,
    F3  = 44701,
    Fs3 = 47359,
    G3  = 50175,
    Gs3 = 53159,
    A3  = 56320,
    As3 = 59669,
    B3  = 63217,
    C4  = 66976,
    Cs4 = 70959,
    D4  = 75178,
    Ds4 = 79649,
    E4  = 84385,
    F4  = 89402,
    Fs4 = 94718,
    G4  = 100351,
    Gs4 = 106318,
    A4  = 112640,
    As4 = 119338,
    B4  = 126434,
    C5  = 133952,
    Cs5 = 141917,
    D5  = 150356,
    Ds5 = 159297,
    E5  = 168769,
    F5  = 178805,
    Fs5 = 189437,
    G5  = 200702,
    Gs5 = 212636,
    A5  = 225280,
    As5 = 238676,
    B5  = 252868,
    C6  = 267905,
    Cs6 = 283835,
    D6  = 300713,
    Ds6 = 318594,
    E6  = 337539,
} q24_8_freq;

#define LONGEST_DELAY_LINE ((TO_FX(DAC_SAMPLE_RATE_HZ) + (E2 / 2)) / E2)

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    // Delay line for synthesis
    int32_t delayLine[LONGEST_DELAY_LINE];
    uint32_t delayLineLen;
    uint32_t delayLineIdx;

    // For touchpad input
    int16_t yCrossing;

    // For TFT drawing
    paletteColor_t color;
    int16_t vibrationAngle;
    int16_t vibrationMagnitude;
} ks_string;

typedef struct
{
    q24_8 notes[NUM_STRINGS];
    const char* name;
} guitarChord_t;

typedef struct
{
    const char* name;
    guitarChord_t chords[CHORDS_PER_SET];
} guitarChordSet_t;

typedef struct
{
    int32_t tutorialSeen;
    bool tutorialShowing;

    ks_string strings[NUM_STRINGS];
    linearTouch_t chordTouch;
    linearTouch_t strumTouch;
    bool strummedSinceTouchStart;
    int32_t stringVibrationTimer;
    int32_t stringColorTimer;

    const guitarChordSet_t* chordSet;
    uint8_t chordSetIdx;
    uint8_t chordIdx;
    const char* chordStr;

    led_t leds[CONFIG_NUM_LEDS];
    int32_t ledTimer;

    wsg_t background;
    font_t font;

    uint8_t chordsPlayed; ///< Bitfield of chords (1-5) played since changing the chord set
    int32_t totalStrums;
    int32_t totalPlucks;
} karplusStrong_t;

//==============================================================================
// Const data
//==============================================================================

static const char karplusStrongName[] = "Loot's Lute";

static const char* ksTutorialText[] = {"Loot's Lute",
                                       "",
                                       "D-pad L/R: Select chord set",
                                       "Left touch strip: Change chord",
                                       "Right touch strip: Strum or pluck strings",
                                       "",
                                       "Strum to begin!"};

static const char ksNvsNamespace[]       = "karplus_strong";
static const char ksNvsKeyTutorialSeen[] = "tutorial_seen";

typedef enum
{
    KST_PLAY_EVERY_CHORD,
    KST_STRUM_100,
    KST_PLUCK_100,
} ksTrophyNames_t;
static const trophyData_t ksTrophies[] = {
    {
        .title       = "Want to hear that again?",
        .description = "Play every chord in a chord set",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = false,
        .identifier  = NULL,
    },
    {
        .title       = "Rock Out",
        .description = "Strum 100 times",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 100,
        .hidden      = false,
        .identifier  = NULL,
    },
    {
        .title       = "Precision Player",
        .description = "Pluck individual strings 100 times",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 100,
        .hidden      = false,
        .identifier  = NULL,
    },
};

static const trophySettings_t ksTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 2,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = karplusStrongName,
};

static const trophyDataList_t ksTrophyData = {
    .settings = &ksTrophySettings,
    .list     = ksTrophies,
    .length   = ARRAY_SIZE(ksTrophies),
};

/// Single open chord for the tutorial
static const guitarChordSet_t tutorialChordSet
    = {.name = "", .chords = {{.name = "", .notes = {E2, A2, D3, G3, B3, E4}}}};

static const guitarChordSet_t gChordSets[]
    = {{.name   = "Chords Of Awesome",
        .chords = {{.name = "E Major", .notes = {E2, B2, E3, Gs3, B3, E4}},
                   {.name = "B Major", .notes = {0, B2, Fs3, B3, Ds4, Fs4}},
                   {.name = "C Sharp Minor", .notes = {0, Cs3, Gs3, Cs4, E4, Gs4}},
                   {.name = "A Major", .notes = {0, A2, E3, A3, Cs4, E4}},
                   {.name = "F Sharp Minor", .notes = {Fs2, Cs3, Fs3, A3, Cs4, Fs4}}}},

       {.name   = "Today Is Gonna Be The Day",
        .chords = {{.name = "E Major", .notes = {E2, B2, E3, Gs3, B3, E4}},
                   {.name = "G Major", .notes = {G2, B2, D3, G3, D4, G4}},
                   {.name = "D Major", .notes = {0, 0, D3, A3, D4, Fs4}},
                   {.name = "C Major", .notes = {0, C3, E3, G3, C4, E4}},
                   {.name = "A Major", .notes = {0, A2, E3, A3, Cs4, E4}}}},

       {.name   = "Twelve Bar Blues",
        .chords = {{.name = "G Major", .notes = {G2, B2, D3, G3, D4, G4}},
                   {.name = "G7", .notes = {G2, B2, D3, G3, B3, F4}},
                   {.name = "C over G", .notes = {G2, C3, E3, G3, C4, E4}},
                   {.name = "D Major", .notes = {0, 0, D3, A3, D4, Fs4}},
                   {.name = "D7", .notes = {Fs2, A2, D3, A3, C4, Fs4}}}},

       {.name   = "Jazz Standards",
        .chords = {{.name = "C6", .notes = {C3, 0, A3, E4, G4, 0}},
                   {.name = "D7 Sharp 11", .notes = {D3, 0, C4, Fs4, Gs4, 0}},
                   {.name = "D Minor 7", .notes = {D3, 0, C4, F4, A4, 0}},
                   {.name = "G9", .notes = {0, G3, B3, F4, A4, 0}},
                   {.name = "F Major 7", .notes = {0, F3, C4, E4, A4, 0}}}},

       {.name   = "Andalusian",
        .chords = {{.name = "A Minor", .notes = {0, A2, E3, A3, C4, E4}},
                   {.name = "G Major", .notes = {G2, B2, D3, G3, B3, G4}},
                   {.name = "F Major", .notes = {F2, C3, F3, A3, C4, F4}},
                   {.name = "E Major", .notes = {E2, B2, E3, Gs3, B3, E4}},
                   {.name = "C Major", .notes = {0, C3, E3, G3, C4, E4}}}},

       {.name   = "Country Folk",
        .chords = {{.name = "G Major", .notes = {G2, B2, D3, G3, D4, G4}},
                   {.name = "E Minor 7", .notes = {E2, B2, D3, G3, D4, G4}},
                   {.name = "D Major", .notes = {0, A2, D3, A3, D4, Fs4}},
                   {.name = "Cadd9", .notes = {0, C3, E3, G3, D4, G4}},
                   {.name = "F Major 7", .notes = {F2, C3, F3, A3, C4, E4}}}},

       {.name   = "Lilith Fair",
        .chords = {{.name = "C over G", .notes = {G2, C3, E3, G3, C4, E4}},
                   {.name = "G Major", .notes = {G2, B2, D3, G3, D4, G4}},
                   {.name = "A Minor", .notes = {0, A2, E3, A3, C4, E4}},
                   {.name = "F Major 7", .notes = {F2, C3, F3, A3, C4, E4}},
                   {.name = "D7", .notes = {Fs2, A2, D3, A3, C4, Fs4}}}}};

static const led_t chordColors[CHORDS_PER_SET] = {{.r = 0xFF, .g = 0xFF, .b = 0xFF},
                                                  {.r = 0xFF, .g = 0x00, .b = 0x00},
                                                  {.r = 0xFF, .g = 0x00, .b = 0xFF},
                                                  {.r = 0x00, .g = 0xFF, .b = 0x00},
                                                  {.r = 0x00, .g = 0x00, .b = 0xFF}};

static const uint8_t stringLedIndices[NUM_STRINGS] = {4, 3, 5, 2, 0, 1};

//==============================================================================
// Function Prototypes
//==============================================================================

static void ksEnterMode(void);
static void ksExitMode(void);
static void ksMainLoop(int64_t elapsedUs);
static void ksBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void ksDacCallback(int16_t* samples, int16_t len);

static void ksShowTutorial(void);
static void playStringInChord(uint8_t stringIdx);
static void initKsString(ks_string* string, q24_8 frequency);
static void deinitKsString(ks_string* string);
static void genSumKsStringSamples(ks_string* string, int32_t* samples, uint32_t numSamples);

//==============================================================================
// Variables
//==============================================================================

karplusStrong_t* ks = NULL;

swadgeMode_t karplusStrongMode = {
    .modeName                 = karplusStrongName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = ksEnterMode,
    .fnExitMode               = ksExitMode,
    .fnMainLoop               = ksMainLoop,
    .fnBackgroundDrawCallback = ksBackgroundDrawCallback,
    .fnDacCb                  = ksDacCallback,
    .trophyData               = &ksTrophyData,
};

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Enter KS mode and initialize variables
 */
static void ksEnterMode(void)
{
    // 45 FPS
    setFrameRateUs(1000000 / 45);

    // Initialize mode
    ks = heap_caps_calloc(1, sizeof(karplusStrong_t), MALLOC_CAP_8BIT);

    ks->chordSet = &gChordSets[ks->chordSetIdx];
    ks->chordStr = ks->chordSet->name;

    loadWsg(KS_BACKGROUND_WSG, &ks->background, false);
    loadFont(MINISHCAP_FONT, &ks->font, false);
    setGlobalCharSpacing(2);

    // Set pluck crossings (touchpad is 0->1024)
    int16_t gap = 1024 / (1 + ARRAY_SIZE(ks->strings));
    int16_t yc  = 1024 - gap;
    for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
    {
        ks->strings[sIdx].yCrossing = yc;
        yc -= gap;
    }

    // Blank LEDs
    setLeds(ks->leds, CONFIG_NUM_LEDS);

    // Trophy stuff
    ks->totalStrums = trophyGetSavedValue(&ksTrophies[KST_STRUM_100]);
    ks->totalPlucks = trophyGetSavedValue(&ksTrophies[KST_PLUCK_100]);

    // First-launch newbie help
    readNamespaceNvs32(ksNvsNamespace, ksNvsKeyTutorialSeen, &ks->tutorialSeen);
    if (!ks->tutorialSeen)
    {
        ksShowTutorial();
    }
}

/**
 * @brief Exit KS mode and deinitialize variables
 */
static void ksExitMode(void)
{
    // Deinit all strings
    for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
    {
        deinitKsString(&ks->strings[sIdx]);
    }

    freeWsg(&ks->background);
    freeFont(&ks->font);
    setGlobalCharSpacing(1);

    // Free memory
    heap_caps_free(ks);
}

/**
 * @brief Run the KS main loop. This handles button input and screen drawing.
 * Synthesis happens in ksDacCallback()
 *
 * @param elapsedUs The time since this was last called
 */
static void ksMainLoop(int64_t elapsedUs)
{
    // Check button events
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        if (!ks->tutorialShowing)
        {
            if (evt.down && evt.button == PB_START)
            {
                ksShowTutorial();
            }

            int8_t change = 0;
            if (evt.down && evt.button == PB_LEFT)
            {
                change = -1;
            }
            else if (evt.down && evt.button == PB_RIGHT)
            {
                change = 1;
            }
            if (change != 0)
            {
                ks->chordSetIdx  = (ks->chordSetIdx + change + ARRAY_SIZE(gChordSets)) % ARRAY_SIZE(gChordSets);
                ks->chordSet     = &gChordSets[ks->chordSetIdx];
                ks->chordStr     = ks->chordSet->name;
                ks->chordsPlayed = 0;
            }
        }
    }

    linearTouch_t touches[2] = {0};
    getTouchLinear(touches, ARRAY_SIZE(touches));

    ks->chordTouch = touches[0];
    if (!ks->chordTouch.touched)
    {
        ks->chordIdx = 0;
    }
    else if (ks->chordTouch.position < 256)
    {
        ks->chordIdx = 1;
    }
    else if (ks->chordTouch.position < 512)
    {
        ks->chordIdx = 2;
    }
    else if (ks->chordTouch.position < 768)
    {
        ks->chordIdx = 3;
    }
    else
    {
        ks->chordIdx = 4;
    }

    // Save last touchpad location
    linearTouch_t lastStrumTouch = ks->strumTouch;
    int32_t lastPosition         = CLAMP(1023 - lastStrumTouch.position, 0, 1023);
    ks->strumTouch               = touches[1];
    int32_t position             = CLAMP(1023 - ks->strumTouch.position, 0, 1023);

    // For each string
    for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
    {
        if (lastStrumTouch.touched && ks->strumTouch.touched)
        {
            // Check if a vertical crossing occurred
            int16_t yc = ks->strings[sIdx].yCrossing;
            if ((position > yc && lastPosition <= yc) || (position < yc && lastPosition >= yc))
            {
                playStringInChord(sIdx);
                ks->strummedSinceTouchStart = true;
            }
        }
    }

    if (lastStrumTouch.touched && !ks->strumTouch.touched && !ks->strummedSinceTouchStart)
    {
        // Press and release: find the closest string and pluck it
        int closestIdx      = -1;
        int16_t closestDist = INT16_MAX;
        for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
        {
            int16_t dist = ABS(ks->strings[sIdx].yCrossing - lastPosition);
            if (dist < closestDist)
            {
                closestIdx  = sIdx;
                closestDist = dist;
            }
        }
        if (closestIdx != -1)
        {
            playStringInChord(closestIdx);

            ks->totalPlucks++;
            trophyUpdateMilestone(&ksTrophies[KST_PLUCK_100], ks->totalPlucks, 20);
        }
    }

    if (!ks->strumTouch.touched)
    {
        if (ks->strummedSinceTouchStart)
        {
            ks->totalStrums++;
            trophyUpdateMilestone(&ksTrophies[KST_STRUM_100], ks->totalStrums, 20);

            if (ks->tutorialShowing)
            {
                if (!ks->tutorialSeen)
                {
                    ks->tutorialSeen = true;
                    writeNamespaceNvs32(ksNvsNamespace, ksNvsKeyTutorialSeen, true);
                }

                ks->chordSet        = &gChordSets[ks->chordSetIdx];
                ks->chordStr        = ks->chordSet->name;
                ks->tutorialShowing = false;
            }
        }
        ks->strummedSinceTouchStart = false;
    }

    if (!ks->tutorialShowing)
    {
        // Don't overwrite the chord set name until the user starts poking at things
        if (ks->chordTouch.touched || ks->strumTouch.touched)
        {
            ks->chordStr = ks->chordSet->chords[ks->chordIdx].name;
        }

        // Draw chord name
        if (ks->chordStr)
        {
            int16_t x = (TFT_WIDTH - textWidth(&ks->font, ks->chordStr)) / 2;
            int16_t y = (TFT_HEIGHT - ks->font.height) / 2;
            drawText(&ks->font, c100, ks->chordStr, x - 1, y);
            drawText(&ks->font, c100, ks->chordStr, x + 1, y);
            drawText(&ks->font, c100, ks->chordStr, x, y - 1);
            drawText(&ks->font, c100, ks->chordStr, x, y + 1);
            drawText(&ks->font, c555, ks->chordStr, x, y);
        }
    }
    else
    {
        int16_t yOffset = (TFT_HEIGHT / (NUM_STRINGS + 1)) / 2 - ks->font.height / 2;
        for (int i = 0; i < NUM_STRINGS + 1; i++)
        {
            const char* textLine = ksTutorialText[i];
            int16_t x            = (TFT_WIDTH - textWidth(&ks->font, textLine)) / 2;
            int16_t y            = TFT_HEIGHT / (NUM_STRINGS + 1) * i + yOffset;
            drawText(&ks->font, c100, textLine, x - 1, y);
            drawText(&ks->font, c100, textLine, x + 1, y);
            drawText(&ks->font, c100, textLine, x, y - 1);
            drawText(&ks->font, c100, textLine, x, y + 1);
            drawText(&ks->font, c555, textLine, x, y);
        }
    }

    // Draw Strings
    int16_t gap  = TFT_HEIGHT / (1 + ARRAY_SIZE(ks->strings));
    int16_t yIdx = gap;
    for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
    {
        int16_t vibrationY = getSin1024(ks->strings[sIdx].vibrationAngle) * ks->strings[sIdx].vibrationMagnitude / 1024;
        drawQuadBezier(0, yIdx, TFT_WIDTH / 2, yIdx + vibrationY, TFT_WIDTH, yIdx, ks->strings[sIdx].color);
        yIdx += gap;
    }

    // Run a timer to animate string vibration
    RUN_TIMER_EVERY(ks->stringVibrationTimer, 1000000 / 100000, elapsedUs, {
        for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
        {
            if (ks->strings[sIdx].vibrationMagnitude > 0)
            {
                ks->strings[sIdx].vibrationAngle = (ks->strings[sIdx].vibrationAngle + 1) % 360;
            }
        }
    });

    // Run a timer to decay string color and vibration magnitude
    RUN_TIMER_EVERY(ks->stringColorTimer, 1000000 / 6, elapsedUs, {
        for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
        {
            if (ks->strings[sIdx].color)
            {
                // Math to go c555 -> c444, etc.
                ks->strings[sIdx].color -= (1 + 6 + 36);
            }
            if (ks->strings[sIdx].vibrationMagnitude > 0)
            {
                ks->strings[sIdx].vibrationMagnitude--;
            }
        }
    });

    // Run a timer to decay LEDs
    RUN_TIMER_EVERY(ks->ledTimer, 1000000 / 256, elapsedUs, {
        for (int lIdx = 0; lIdx < CONFIG_NUM_LEDS; lIdx++)
        {
            if (ks->leds[lIdx].r)
            {
                ks->leds[lIdx].r--;
            }
            if (ks->leds[lIdx].g)
            {
                ks->leds[lIdx].g--;
            }
            if (ks->leds[lIdx].b)
            {
                ks->leds[lIdx].b--;
            }
        }
    });

    setLeds(ks->leds, CONFIG_NUM_LEDS);
}

/**
 * @brief Fill a background color
 *
 * @param x the x coordinate that should be updated
 * @param y the x coordinate that should be updated
 * @param w the width of the rectangle to be updated
 * @param h the height of the rectangle to be updated
 * @param up update number
 * @param upNum update number denominator
 */
static void ksBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    // Fill background from wsg
    paletteColor_t* tftFb = getPxTftFramebuffer();
    memcpy(&tftFb[y * TFT_WIDTH + x], &ks->background.px[y * TFT_WIDTH + x], w * h);
}

/**
 * @brief Callback from the DAC to generate Karplus Strong samples
 *
 * @param samples The samples to write to
 * @param len The length of the samples to write
 */
static void ksDacCallback(int16_t* samples, int16_t len)
{
    // Buffer to sum all string output
    int32_t sumBuf[len];
    memset(sumBuf, 0, sizeof(sumBuf));

    // For each string
    for (int sIdx = 0; sIdx < ARRAY_SIZE(ks->strings); sIdx++)
    {
        if (ks->strings[sIdx].delayLineLen)
        {
            // Generate and sum samples
            genSumKsStringSamples(&ks->strings[sIdx], sumBuf, len);
        }
    }

    // Write to output buffer
    for (int i = 0; i < len; i++)
    {
        samples[i] = sumBuf[i] / NUM_STRINGS;
    }
}

/**
 * @brief Display the tutorial shown on first launch
 */
static void ksShowTutorial()
{
    ks->tutorialShowing = true;
    ks->chordSet        = &tutorialChordSet;
    ks->chordIdx        = 0;
    ks->chordStr        = NULL;
}

/**
 * @brief Play and animate a string in the currently selected chord. If there is no string at that index in the chord,
 * this will do nothing.
 *
 * @param stringIdx The string to play
 */
static void playStringInChord(uint8_t stringIdx)
{
    if (!ks->chordSet->chords[ks->chordIdx].notes[stringIdx])
    {
        return;
    }
    deinitKsString(&ks->strings[stringIdx]);
    initKsString(&ks->strings[stringIdx], ks->chordSet->chords[ks->chordIdx].notes[stringIdx]);
    ks->strings[stringIdx].color          = c555;
    ks->strings[stringIdx].vibrationAngle = 0;
    // Vibrate longer for lower strings
    ks->strings[stringIdx].vibrationMagnitude = 17 - stringIdx * 2;

    ks->leds[stringLedIndices[stringIdx]] = chordColors[ks->chordIdx];

    ks->chordsPlayed |= 1 << ks->chordIdx;
    if (ks->chordsPlayed == 0b00011111) // 1 bit per chord in a set
    {
        trophyUpdate(&ksTrophies[0], 1, true);
    }
}

/**
 * @brief Initialize a Karplus Strong string to play a given frequency
 *
 * @param string The string to initialize
 * @param frequency The frequency of the string
 */
static void initKsString(ks_string* string, q24_8 frequency)
{
    if (!string->delayLineLen)
    {
        // Calculate the delay line length, then allocate it and fill it with random numbers
        // With the division the q24_8 math comes out to a normal integer
        string->delayLineLen = (TO_FX(DAC_SAMPLE_RATE_HZ) + (frequency / 2)) / frequency;
        esp_fill_random(string->delayLine, string->delayLineLen * sizeof(int32_t));

        for (int i = 0; i < string->delayLineLen; i++)
        {
            string->delayLine[i] /= 32768;
        }

        // Reset the index
        string->delayLineIdx = 0;
    }
}

/**
 * @brief Deinitialize a Karplus Strong string
 *
 * @param string The string to deinitialize
 */
static void deinitKsString(ks_string* string)
{
    if (string->delayLineLen)
    {
        // Clear delay line len
        string->delayLineLen = 0;

        // Clear everything else, but preserve yCrossing
        int16_t yc = string->yCrossing;
        memset(string, 0, sizeof(ks_string));
        string->yCrossing = yc;
    }
}

/**
 * @brief Generate samples from a Karplus Strong string
 *
 * @param string The string to generate samples from
 * @param samples Where to write the samples
 * @param numSamples The number of samples to write
 */
static void genSumKsStringSamples(ks_string* string, int32_t* samples, uint32_t numSamples)
{
    for (uint32_t sIdx = 0; sIdx < numSamples; sIdx++)
    {
        // Find next index in the circular delay line (faster than mod!)
        uint32_t nextIdx = string->delayLineIdx + 1;
        if (nextIdx >= string->delayLineLen)
        {
            nextIdx = 0;
        }

        // Get average of current and next delay line values
        int32_t current  = string->delayLine[string->delayLineIdx];
        int32_t averaged = (current + string->delayLine[nextIdx]) / 2;

        // Update the value in the delay line (decayed average of adjacent samples)
        string->delayLine[string->delayLineIdx] = (averaged * 32637) / 32768; // 0.99600219726

        // Iterate delay line index
        string->delayLineIdx = nextIdx;

        // Get the 16 bit output sample
        int32_t decayed = (current * 31130) / 32768; // 0.95001220703
        samples[sIdx] += CLAMP(decayed, -32768, 32767);
    }
}
