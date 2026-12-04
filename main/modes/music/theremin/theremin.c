#include "theremin.h"

#include "mainMenu.h"
#include "swadge.h"
#include "waveTables.h"

static const char thereminName[]        = "Ftheremin";
static const char thereminShowNoteOn[]  = "Show Notes";
static const char thereminShowNoteOff[] = "Hide Notes";

static const char thereminNvsNamespace[]          = "theremin";
static const char thereminNvsKeyTotalTimePlayed[] = "total_time_played";
static const char thereminNvsKeyShowNote[]        = "show_note";

const trophyData_t thereminTrophies[] = {
    {
        .title       = "You Can't Be Serious",
        .description = "Play your first note",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = false,
        .identifier  = NULL,
    },
    {
        .title       = "Warmup Stretches",
        .description = "Play for 1 minute total",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
        .hidden      = false,
        .identifier  = NULL,
    },
    {
        .title       = "Second Most Annoying Fairy",
        .description = "Play for 10 minutes total",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 10,
        .hidden      = false,
        .identifier  = NULL,
    },
    {
        .title       = "Organista",
        .description = "Play for 60 minutes total",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = 60,
        .hidden      = false,
        .identifier  = NULL,
    },
};
const trophySettings_t thereminTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 2,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = thereminName,
};
const trophyDataList_t thereminTrophyData = {
    .settings = &thereminTrophySettings,
    .list     = thereminTrophies,
    .length   = ARRAY_SIZE(thereminTrophies),
};

typedef struct
{
    linearTouch_t previousVolumeTouch;
    linearTouch_t previousPitchTouch;
    linearTouch_t volumeTouch;
    linearTouch_t pitchTouch;
    uint16_t buttonState;

    int32_t showNote;
    int64_t noteMessageTimeUs;

    /// Last left touch strip value, 0-1023
    int32_t volume;
    /// Last right touch strip value, 0-1023
    int32_t pitch;
    /// Time since the left touch strip was touched or released
    int64_t volumeStateElapsedUs;

    int64_t dripTimeUs;
    float dripY;

    int32_t totalTimePlayedMs;

    synthOscillator_t* oscillators[1];
    synthOscillator_t thereminOsc;

    struct
    {
        wsg_t volumeOrgan;
        wsg_t volumeFlap;
        wsg_t slimeDrip;
        wsg_t pitchOrgan;
    } wsg;

    font_t font;

    led_t leds[CONFIG_NUM_LEDS];
} theremin_t;
theremin_t* theremin = NULL;

static void thereminEnterMode(void);
static void thereminExitMode(void);
static void thereminMainLoop(int64_t elapsedUs);
static void thereminBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void thereminDacCallback(int16_t* samples, int16_t len);
static int16_t thereminGenerateWaveform(uint16_t idx, void* data);

swadgeMode_t thereminMode = {
    .modeName                 = thereminName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = thereminEnterMode,
    .fnExitMode               = thereminExitMode,
    .fnMainLoop               = thereminMainLoop,
    .fnBackgroundDrawCallback = thereminBackgroundDrawCallback,
    .fnDacCb                  = thereminDacCallback,
    .trophyData               = &thereminTrophyData,
};

static const char* noteNames[]   = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C"};
static const int32_t noteFreqs[] = {131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247, 262};
#define THEREMIN_MIN_HZ noteFreqs[0]
#define THEREMIN_MAX_HZ noteFreqs[ARRAY_SIZE(noteFreqs) - 1]

#define THEREMIN_MAX_VOLUME 255

/// Time required for 1 volume step change (0-1023)
#define VOLUME_CHANGE_US_PER_STEP 200
/// Time required for 1 pitch step change (0-1023)
#define PITCH_CHANGE_US_PER_STEP 100

#define VOLUME_ORGAN_Y_OFFSET 74
#define VOLUME_FLAP_X_OFFSET  -22
#define VOLUME_FLAP_MIN_DEG   -2
#define VOLUME_FLAP_MAX_DEG   110

/// Y distance the pitch organ can slide
#define PITCH_ORGAN_Y_SPAN          106
#define PITCH_ORGAN_X_OFFSET        180
#define PITCH_ORGAN_MASK_WIDTH_MIN  10
#define PITCH_ORGAN_MASK_WIDTH_MAX  24
#define PITCH_ORGAN_MASK_HEIGHT_MIN 80
#define PITCH_ORGAN_MASK_HEIGHT_MAX 218

static void thereminEnterMode(void)
{
    setFrameRateUs(1000000 / 60);

    theremin = heap_caps_calloc(1, sizeof(theremin_t), MALLOC_CAP_8BIT);

    readNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalTimePlayed, &theremin->totalTimePlayedMs);
    readNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyShowNote, &theremin->showNote);

    // Initial freq/volume values don't matter since they'll get overwritten by touchpad data
    swSynthInitOscillatorWave(&theremin->thereminOsc, thereminGenerateWaveform, 0, 0, 0);
    theremin->oscillators[0] = &theremin->thereminOsc;

    loadWsg(THEREMIN_VOLUME_ORGAN_WSG, &theremin->wsg.volumeOrgan, false);
    loadWsg(THEREMIN_VOLUME_FLAP_WSG, &theremin->wsg.volumeFlap, false);
    loadWsg(THEREMIN_SLIME_DRIP_WSG, &theremin->wsg.slimeDrip, false);
    loadWsg(THEREMIN_PITCH_ORGAN_WSG, &theremin->wsg.pitchOrgan, false);

    loadFont(PIX_ROMANA_FONT, &theremin->font, false);
}

static void thereminExitMode(void)
{
    writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalTimePlayed, theremin->totalTimePlayedMs);

    freeWsg(&theremin->wsg.volumeOrgan);
    freeWsg(&theremin->wsg.volumeFlap);
    freeWsg(&theremin->wsg.slimeDrip);
    freeWsg(&theremin->wsg.pitchOrgan);
    freeFont(&theremin->font);
    heap_caps_free(theremin);
}

static void thereminMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        theremin->buttonState = evt.state;

        if (evt.button == PB_A && evt.down)
        {
            theremin->showNote          = !theremin->showNote;
            theremin->noteMessageTimeUs = 1000000;
            writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyShowNote, theremin->showNote);
        }

        if (evt.button == PB_START && evt.down)
        {
            switchToSwadgeMode(&mainMenuMode);
        }
    }

    memcpy(&theremin->previousVolumeTouch, &theremin->volumeTouch, sizeof(linearTouch_t));
    memcpy(&theremin->previousPitchTouch, &theremin->pitchTouch, sizeof(linearTouch_t));
    linearTouch_t touches[2] = {0};
    getTouchLinear(touches, 2);
    memcpy(&theremin->volumeTouch, &touches[0], sizeof(linearTouch_t));
    memcpy(&theremin->pitchTouch, &touches[1], sizeof(linearTouch_t));

    if (theremin->volumeTouch.touched != theremin->previousVolumeTouch.touched)
    {
        theremin->volumeStateElapsedUs = 0;

        /*if (!theremin->volumeTouch.touched)
        {
            trophyUpdate(&thereminTrophies[0], 1, true);
        }
        else
        {
            int32_t previousTotalTimePlayedMs = theremin->totalTimePlayedMs;
            theremin->totalTimePlayedMs += theremin->pitchStateElapsedUs / 1000;

            int32_t minutesPlayed = theremin->totalTimePlayedMs / (60 * 1000);
            // Only update trophy progress once per minute of play time, since the milestone calls write to NVS
            if (previousTotalTimePlayedMs / (60 * 1000) < minutesPlayed)
            {
                writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalTimePlayed, theremin->totalTimePlayedMs);
                trophyUpdateMilestone(&thereminTrophies[1], minutesPlayed, 100);
                trophyUpdateMilestone(&thereminTrophies[2], minutesPlayed, 20);
                trophyUpdateMilestone(&thereminTrophies[3], minutesPlayed, 25);
            }
        }*/
    }
    else
    {
        theremin->volumeStateElapsedUs += elapsedUs;
    }

    int32_t volumeTarget;
    if (theremin->volumeTouch.touched)
    {
        volumeTarget = 1023 - theremin->volumeTouch.position;
    }
    else
    {
        volumeTarget = 0;
    }
    theremin->volume += CLAMP(volumeTarget - theremin->volume, -elapsedUs / VOLUME_CHANGE_US_PER_STEP,
                              elapsedUs / VOLUME_CHANGE_US_PER_STEP);

    int32_t pitchTarget;
    if (theremin->pitchTouch.touched)
    {
        pitchTarget = 1023 - theremin->pitchTouch.position;
    }
    else
    {
        pitchTarget = 0;
    }
    theremin->pitch += CLAMP(pitchTarget - theremin->pitch, -elapsedUs / PITCH_CHANGE_US_PER_STEP,
                             elapsedUs / PITCH_CHANGE_US_PER_STEP);

    const char* note = NULL;
    if (theremin->pitchTouch.touched)
    {
        int32_t noteHz = theremin->pitch * (THEREMIN_MAX_HZ - THEREMIN_MIN_HZ) / 1023 + THEREMIN_MIN_HZ;

        int32_t closestFreq = 0;
        for (int i = 0; i < ARRAY_SIZE(noteFreqs); i++)
        {
            if (ABS(noteHz - noteFreqs[i]) < ABS(noteHz - closestFreq))
            {
                closestFreq = noteFreqs[i];
                note        = noteNames[i];
            }
        }

        // TODO: Multiple octaves?
        // noteHz = noteHz << (theremin->octave - 1);
        swSynthSetFreq(&theremin->thereminOsc, noteHz);
    }

    swSynthSetVolume(&theremin->thereminOsc, theremin->volume * THEREMIN_MAX_VOLUME / 1023);

    for (int i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        // TODO: LEDs
        /*theremin->leds[i].r = volume;
        theremin->leds[i].g = volume;
        theremin->leds[i].b = volume;*/
    }
    setLeds(theremin->leds, CONFIG_NUM_LEDS);

    int16_t volumeOrganX = 0;
    int16_t volumeOrganY = VOLUME_ORGAN_Y_OFFSET;
    int16_t volumeFlapY  = volumeOrganY - 1;
    int32_t volumeFlapRot
        = -theremin->volume * (VOLUME_FLAP_MAX_DEG - VOLUME_FLAP_MIN_DEG) / 1023 - VOLUME_FLAP_MIN_DEG;
    if (theremin->volume > 0)
    {
        // TODO: Screen shake
    }
    drawWsgSimple(&theremin->wsg.volumeOrgan, volumeOrganX, volumeOrganY);
    drawWsg(&theremin->wsg.volumeFlap, volumeOrganX + VOLUME_FLAP_X_OFFSET, volumeFlapY, false, false,
            (volumeFlapRot + 360) % 360);

    int16_t pitchOrganX = PITCH_ORGAN_X_OFFSET;
    int16_t pitchOrganY = 0;
    if (theremin->pitch != 0)
    {
        pitchOrganY = -theremin->pitch * (PITCH_ORGAN_Y_SPAN) / 1023;
    }
    drawWsgSimple(&theremin->wsg.pitchOrgan, pitchOrganX, pitchOrganY);
    int16_t maskWidth = theremin->pitch * (PITCH_ORGAN_MASK_WIDTH_MAX - PITCH_ORGAN_MASK_WIDTH_MIN) / 1023
                        + PITCH_ORGAN_MASK_WIDTH_MIN;
    int16_t maskHeight = theremin->pitch * (PITCH_ORGAN_MASK_HEIGHT_MAX - PITCH_ORGAN_MASK_HEIGHT_MIN) / 1023
                         + PITCH_ORGAN_MASK_HEIGHT_MIN;
    drawEllipseFilled(pitchOrganX + 8, pitchOrganY + 196 + maskHeight / 2, maskWidth / 2, maskHeight / 2, c100);
    drawEllipseFilled(pitchOrganX + 37, pitchOrganY + 192 + maskHeight / 2, maskWidth / 2, maskHeight / 2, c100);

    const char* msg = NULL;
    if (theremin->noteMessageTimeUs > 0)
    {
        if (theremin->showNote)
        {
            msg = thereminShowNoteOn;
        }
        else
        {
            msg = thereminShowNoteOff;
        }

        theremin->noteMessageTimeUs -= elapsedUs;
    }
    else if (theremin->showNote)
    {
        msg = note;
    }
    if (msg != NULL)
    {
        uint16_t tw = MAX(textWidth(&theremin->font, msg), 48);
        drawText(&theremin->font, c555, msg, TFT_WIDTH - tw - 14, TFT_HEIGHT - theremin->font.height);
    }
}

static void thereminBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    fillDisplayArea(x, y, x + w, y + h, c100);
}

static void thereminDacCallback(int16_t* samples, int16_t len)
{
    for (int16_t i = 0; i < len; i++)
    {
        samples[i] = swSynthMixOscillators(theremin->oscillators, ARRAY_SIZE(theremin->oscillators));
    }
}

/// Precomputed table of a fourier series with terms:
/// a: [0, 0, -0.37, -0.75, -1, -1, -1, -1]
/// b: [0, 1, 0.58, -0.1, -0.7, -1, -1, -1]
static const int8_t thereminWaveTable[]
    = {108, 115, 121, 125, 127, 127, 126, 122, 117, 111, 103, 93,  83,  71,  59,  46,  34,  21,  8,   -4,  -16, -27,
       -37, -45, -52, -58, -62, -65, -67, -67, -66, -63, -60, -56, -50, -45, -38, -32, -25, -19, -13, -7,  -2,  3,
       7,   10,  13,  15,  16,  16,  16,  15,  14,  13,  11,  9,   7,   5,   3,   2,   1,   0,   0,   0,   0,   2,
       3,   5,   7,   10,  13,  16,  19,  22,  24,  27,  29,  31,  32,  33,  34,  34,  34,  33,  32,  30,  28,  26,
       24,  22,  19,  17,  15,  13,  11,  10,  9,   9,   9,   9,   10,  11,  13,  15,  17,  19,  21,  24,  26,  29,
       31,  33,  34,  35,  36,  37,  37,  37,  36,  35,  33,  32,  30,  28,  26,  24,  22,  20,  18,  17,  16,  15,
       15,  15,  16,  16,  18,  19,  21,  23,  25,  27,  30,  32,  34,  35,  37,  38,  39,  40,  40,  39,  39,  38,
       36,  35,  33,  31,  29,  27,  25,  23,  21,  20,  18,  18,  17,  18,  18,  19,  21,  22,  24,  27,  29,  32,
       35,  37,  40,  42,  44,  46,  47,  48,  48,  48,  48,  47,  45,  43,  41,  39,  36,  34,  31,  29,  27,  25,
       24,  23,  23,  24,  25,  26,  29,  31,  35,  39,  43,  47,  52,  56,  61,  65,  68,  72,  74,  75,  76,  76,
       75,  72,  69,  64,  59,  53,  46,  38,  30,  22,  14,  5,   -3,  -10, -17, -22, -27, -30, -33, -33, -32, -30,
       -26, -21, -14, -6,  3,   13,  24,  35,  46,  58,  69,  80,  91,  100};

static int16_t thereminGenerateWaveform(uint16_t idx, void* data)
{
    return thereminWaveTable[idx] * 256;
}
