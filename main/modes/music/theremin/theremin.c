#include "theremin.h"

#include "swadge.h"
#include "waveTables.h"
#include "thereminWaveforms.h"

static const char thereminName[] = "Ftheremin";

static const char thereminShowNotesMsg[] = "Show Notes";
static const char thereminHideNotesMsg[] = "Hide Notes";
static const char* thereminOctaveMsg[]   = {
    "Octave: Low",
    "Octave: Mid",
    "Octave: High",
};

static const char thereminNvsNamespace[]        = "theremin";
static const char thereminNvsKeyTutorialShown[] = "tutorial_shown";
static const char thereminNvsKeyShowNote[]      = "show_note";
static const char thereminNvsKeyTotalPlaytime[] = "total_playtime";

static const trophyData_t thereminTrophies[] = {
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
static const trophySettings_t thereminTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 2,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = thereminName,
};
static const trophyDataList_t thereminTrophyData = {
    .settings = &thereminTrophySettings,
    .list     = thereminTrophies,
    .length   = ARRAY_SIZE(thereminTrophies),
};

typedef enum
{
    /// Help page. Shown on first launch or when pressing "Start"
    THEREMIN_TUTORIAL,
    /// X-ray machine animation
    THEREMIN_INTRO,
    /// Normal usage
    THEREMIN_RUNNING,
} thereminState;

typedef struct
{
    thereminState state;

    int32_t tutorialShown;
    int64_t introElapsedUs;
    int64_t postIntroFadeInRemainingUs;

    linearTouch_t previousVolumeTouch;
    linearTouch_t previousPitchTouch;
    linearTouch_t volumeTouch;
    linearTouch_t pitchTouch;

    int8_t octave;
    int8_t waveform;
    int32_t showNote;

    const char* message;
    int64_t messageTimeUs;

    /// Last left touch strip value, 0-1023
    int32_t volume;
    /// Last right touch strip value, 0-1023
    int32_t pitch;
    /// Time since the left touch strip was touched or released
    int64_t playingStateElapsedUs;

    int64_t shakeTimeUs;

    int64_t dripTimeUs;
    float dripX;
    float dripY;
    float dripYSpeed;

    int32_t totalTimePlayedMs;

    synthOscillator_t* oscillators[1];
    synthOscillator_t thereminOsc;

    struct
    {
        wsg_t fadeBottomLeft;
        wsg_t fadeBottomRight;
        wsg_t fadeTopLeft;
        wsg_t fadeTopRight;
        wsg_t veins;
        wsg_t volumeOrgan;
        wsg_t volumeFlap;
        wsg_t volumeChorus;
        wsg_t slimeDrip;
        wsg_t pitchOrgan;
    } wsg;

    font_t font;
    font_t largeFont;
    font_t xrayFont;

    led_t leds[CONFIG_NUM_LEDS];
} theremin_t;
static theremin_t* theremin = NULL;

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
#define THEREMIN_MIN_HZ     noteFreqs[0]
#define THEREMIN_MAX_HZ     noteFreqs[ARRAY_SIZE(noteFreqs) - 1]
#define THEREMIN_MAX_VOLUME 255

/// Time required for 1 volume step change (0-1023)
#define VOLUME_CHANGE_US_PER_STEP 150
/// Time required for 1 pitch step change (0-1023)
#define PITCH_CHANGE_US_PER_STEP 100

#define VOLUME_ORGAN_Y_OFFSET  74
#define VOLUME_FLAP_X_OFFSET   -12
#define VOLUME_FLAP_MIN_DEG    -2
#define VOLUME_FLAP_MAX_DEG    110
#define VOLUME_CHORUS_Y_OFFSET 91

/// Y distance the pitch organ can slide
#define PITCH_ORGAN_Y_SPAN          106
#define PITCH_ORGAN_X_OFFSET        180
#define PITCH_ORGAN_MASK_WIDTH_MIN  10
#define PITCH_ORGAN_MASK_WIDTH_MAX  24
#define PITCH_ORGAN_MASK_HEIGHT_MIN 80
#define PITCH_ORGAN_MASK_HEIGHT_MAX 218

#define DRIP_MIN_DELAY_US 8000000
#define DRIP_MAX_DELAY_US 12000000
/// Time before the drip drips that the drip is visible
#define DRIP_PEEK_THRESHOLD_US 8000000
/// Number of pixels the drip will progressively peek out before falling
#define DRIP_PEEK_STEPS           3
#define DRIP_Y_ACCEL_PX_PER_US_SQ (500.f / 1000000 / 1000000)

#define INTRO_ANIM_FADE_START_TIME_US 3500000
#define INTRO_ANIM_FADE_LENGTH_US     350000
#define INTRO_ANIM_LENGTH_US          5300000

/// Time it takes for one screen shake cycle
#define SHAKE_PERIOD_US 160000
/// Pixels the foreground will shake in one direction
#define SHAKE_RANGE_FG 10

/// How long to display settings change messages
#define MESSAGE_DISP_TIME 1000000

/// Number of LEDs on the inner fairy ring. First n LEDs are in the ring.
#define INNER_RING_LEDS 6

static void thereminEnterMode(void)
{
    setFrameRateUs(1000000 / 60);

    theremin = heap_caps_calloc(1, sizeof(theremin_t), MALLOC_CAP_8BIT);

    readNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTutorialShown, &theremin->tutorialShown);
    if (!theremin->tutorialShown)
    {
        theremin->state = THEREMIN_TUTORIAL;
    }
    else
    {
        theremin->state = THEREMIN_INTRO;
    }

    for (int i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        theremin->leds[i].r = 0;
        theremin->leds[i].g = 0;
        theremin->leds[i].b = 0;
    }

    theremin->octave = 1;
    readNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyShowNote, &theremin->showNote);

    readNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalPlaytime, &theremin->totalTimePlayedMs);

    // Initial freq/volume values don't matter since they'll get overwritten by touchpad data
    swSynthInitOscillatorWave(&theremin->thereminOsc, thereminGenerateWaveform, 0, 0, 0);
    theremin->oscillators[0] = &theremin->thereminOsc;

    loadWsg(THEREMIN_FADE_BOTTOM_LEFT_WSG, &theremin->wsg.fadeBottomLeft, false);
    loadWsg(THEREMIN_FADE_BOTTOM_RIGHT_WSG, &theremin->wsg.fadeBottomRight, false);
    loadWsg(THEREMIN_FADE_TOP_LEFT_WSG, &theremin->wsg.fadeTopLeft, false);
    loadWsg(THEREMIN_FADE_TOP_RIGHT_WSG, &theremin->wsg.fadeTopRight, false);
    loadWsg(THEREMIN_VEINS_WSG, &theremin->wsg.veins, false);

    loadWsg(THEREMIN_VOLUME_ORGAN_WSG, &theremin->wsg.volumeOrgan, false);
    loadWsg(THEREMIN_VOLUME_FLAP_WSG, &theremin->wsg.volumeFlap, false);
    loadWsg(THEREMIN_VOLUME_CHORUS_WSG, &theremin->wsg.volumeChorus, false);
    loadWsg(THEREMIN_SLIME_DRIP_WSG, &theremin->wsg.slimeDrip, false);
    loadWsg(THEREMIN_PITCH_ORGAN_WSG, &theremin->wsg.pitchOrgan, false);

    loadFont(MINISHCAP_FONT, &theremin->font, false);
    loadFont(PIX_ROMANA_FONT, &theremin->largeFont, false);
    loadFont(LOGBOOK_FONT, &theremin->xrayFont, false);
}

static void thereminExitMode(void)
{
    writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalPlaytime, theremin->totalTimePlayedMs);

    freeWsg(&theremin->wsg.fadeBottomLeft);
    freeWsg(&theremin->wsg.fadeBottomRight);
    freeWsg(&theremin->wsg.fadeTopLeft);
    freeWsg(&theremin->wsg.fadeTopRight);
    freeWsg(&theremin->wsg.veins);

    freeWsg(&theremin->wsg.volumeOrgan);
    freeWsg(&theremin->wsg.volumeFlap);
    freeWsg(&theremin->wsg.volumeChorus);
    freeWsg(&theremin->wsg.slimeDrip);
    freeWsg(&theremin->wsg.pitchOrgan);
    freeFont(&theremin->font);
    freeFont(&theremin->largeFont);
    freeFont(&theremin->xrayFont);
    heap_caps_free(theremin);
}

static void thereminMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            switch (theremin->state)
            {
                case THEREMIN_TUTORIAL:
                {
                    if (evt.button == PB_A || evt.button == PB_START)
                    {
                        if (theremin->tutorialShown)
                        {
                            // Not our first launch, so the user got here by pressing "Start"
                            theremin->state = THEREMIN_RUNNING;
                        }
                        else
                        {
                            theremin->state         = THEREMIN_INTRO;
                            theremin->tutorialShown = true;
                            writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTutorialShown, true);
                        }
                    }
                    break;
                }

                case THEREMIN_INTRO:
                {
                    // Do nothing
                    break;
                }

                case THEREMIN_RUNNING:
                {
                    if (evt.button == PB_A)
                    {
                        theremin->showNote = !theremin->showNote;
                        if (theremin->showNote)
                        {
                            theremin->message = thereminShowNotesMsg;
                        }
                        else
                        {
                            theremin->message = thereminHideNotesMsg;
                        }
                        theremin->messageTimeUs = MESSAGE_DISP_TIME;
                        writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyShowNote, theremin->showNote);
                    }

                    int8_t octaveChange = 0;
                    if (evt.button == PB_UP)
                    {
                        octaveChange = 1;
                    }
                    else if (evt.button == PB_DOWN)
                    {
                        octaveChange = -1;
                    }
                    if (octaveChange != 0)
                    {
                        int8_t octaves          = ARRAY_SIZE(thereminOctaveMsg);
                        theremin->octave        = (theremin->octave + octaveChange + octaves) % octaves;
                        theremin->message       = thereminOctaveMsg[theremin->octave];
                        theremin->messageTimeUs = MESSAGE_DISP_TIME;
                    }

                    int8_t waveformChange = 0;
                    if (evt.button == PB_RIGHT)
                    {
                        waveformChange = 1;
                    }
                    else if (evt.button == PB_LEFT)
                    {
                        waveformChange = -1;
                    }
                    if (waveformChange != 0)
                    {
                        int8_t waveforms        = ARRAY_SIZE(thereminWaveforms);
                        theremin->waveform      = (theremin->waveform + waveformChange + waveforms) % waveforms;
                        theremin->message       = thereminWaveforms[theremin->waveform].name;
                        theremin->messageTimeUs = MESSAGE_DISP_TIME;
                    }

                    if (evt.button == PB_START)
                    {
                        theremin->state = THEREMIN_TUTORIAL;
                    }
                }
                break;
            }
        }
    }

    switch (theremin->state)
    {
        case THEREMIN_TUTORIAL:
        {
            int16_t xOff = 30;
            int16_t yOff = 20;
            drawText(&theremin->largeFont, c555, "Controls", xOff, yOff);
            yOff += theremin->largeFont.height + 12;
            drawTextWordWrap(&theremin->font, c555,
                             "Left Touch Strip: Volume\n"
                             "Right Touch Strip: Note\n"
                             "D-Pad L/R: Select waveform\n"
                             "D-Pad U/D: Select octave\n"
                             "A: Toggle note display\n"
                             "Start: View this help\n",
                             &xOff, &yOff, TFT_WIDTH - xOff, TFT_HEIGHT);
            break;
        }

        case THEREMIN_INTRO:
        {
            theremin->introElapsedUs += elapsedUs;

            const char* xrayText      = "X-RAY";
            const int16_t border      = 32;
            const int32_t charSpacing = 6;

            int16_t xrayY = -MAX(TFT_HEIGHT - theremin->introElapsedUs / 9000, 0);
            // Top/bottom
            drawRectFilled(0, xrayY, TFT_WIDTH, xrayY + border, c444);
            drawRectFilled(0, xrayY + TFT_HEIGHT, TFT_WIDTH, xrayY + TFT_HEIGHT - border, c444);
            // Left/right
            drawRectFilled(0, xrayY + border, border, xrayY + TFT_HEIGHT - border, c444);
            drawRectFilled(TFT_WIDTH - border, xrayY + border, TFT_WIDTH, xrayY + TFT_HEIGHT - border, c444);
            // Center
            drawRectFilled(border, xrayY + border, TFT_WIDTH - border, xrayY + TFT_HEIGHT - border, c111);

            setGlobalCharSpacing(charSpacing);
            int16_t tw    = textWidth(&theremin->xrayFont, xrayText);
            int16_t textX = TFT_WIDTH / 2 - tw / 2;
            int16_t textY = xrayY + TFT_HEIGHT - border + (border / 2 - theremin->xrayFont.height / 2);
            drawText(&theremin->xrayFont, c555, xrayText, textX + 1, textY + 1);
            drawText(&theremin->xrayFont, c333, xrayText, textX - 1, textY - 1);
            drawText(&theremin->xrayFont, c444, xrayText, textX, textY);
            setGlobalCharSpacing(1);

            const int8_t lines = 3;
            for (int i = 0; i < lines; i++)
            {
                int16_t lineY = textY + theremin->xrayFont.height * i / (lines - 1);
                drawLine(border, lineY + 1, textX - charSpacing, lineY + 1, c555, 0);
                drawLine(border, lineY - 1, textX - charSpacing, lineY - 1, c333, 0);

                drawLine(textX + tw, lineY + 1, TFT_WIDTH - border - 1, lineY + 1, c555, 0);
                drawLine(textX + tw, lineY - 1, TFT_WIDTH - border - 1, lineY - 1, c333, 0);

                int16_t topLineY = lineY - TFT_HEIGHT + border + 1;
                drawLine(border, topLineY + 1, TFT_WIDTH - border - 1, topLineY + 1, c555, 0);
                drawLine(border, topLineY - 1, TFT_WIDTH - border - 1, topLineY - 1, c333, 0);
            }

            if (theremin->introElapsedUs >= INTRO_ANIM_FADE_START_TIME_US)
            {
                uint8_t shadeLevel
                    = (theremin->introElapsedUs - INTRO_ANIM_FADE_START_TIME_US) / (INTRO_ANIM_FADE_LENGTH_US / 5);
                if (shadeLevel <= 4)
                {
                    shadeDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, shadeLevel, c555);

                    uint8_t ledLevel = (theremin->introElapsedUs - INTRO_ANIM_FADE_START_TIME_US)
                                       / (INTRO_ANIM_FADE_LENGTH_US / 255);
                    for (int i = 0; i < INNER_RING_LEDS; i++)
                    {
                        theremin->leds[i].r = ledLevel;
                        theremin->leds[i].g = ledLevel;
                        theremin->leds[i].b = ledLevel;
                    }
                }
                else
                {
                    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c555);
                }
            }

            if (theremin->introElapsedUs >= INTRO_ANIM_LENGTH_US)
            {
                theremin->postIntroFadeInRemainingUs = INTRO_ANIM_FADE_LENGTH_US;
                theremin->state                      = THEREMIN_RUNNING;
            }

            break;
        }

        case THEREMIN_RUNNING:
        {
            memcpy(&theremin->previousVolumeTouch, &theremin->volumeTouch, sizeof(linearTouch_t));
            memcpy(&theremin->previousPitchTouch, &theremin->pitchTouch, sizeof(linearTouch_t));
            linearTouch_t touches[2] = {0};
            getTouchLinear(touches, 2);
            memcpy(&theremin->volumeTouch, &touches[0], sizeof(linearTouch_t));
            memcpy(&theremin->pitchTouch, &touches[1], sizeof(linearTouch_t));

            if (theremin->volumeTouch.touched != theremin->previousVolumeTouch.touched)
            {
                if (theremin->volumeTouch.touched)
                {
                    trophyUpdate(&thereminTrophies[0], 1, true);
                }
                else
                {
                    int32_t previousTotalTimePlayedMs = theremin->totalTimePlayedMs;
                    theremin->totalTimePlayedMs += theremin->playingStateElapsedUs / 1000;

                    int32_t minutesPlayed = theremin->totalTimePlayedMs / (60 * 1000);
                    // Only update trophy progress once per minute of play time, since the milestone calls write to NVS
                    if (previousTotalTimePlayedMs / (60 * 1000) < minutesPlayed)
                    {
                        writeNamespaceNvs32(thereminNvsNamespace, thereminNvsKeyTotalPlaytime,
                                            theremin->totalTimePlayedMs);
                        trophyUpdateMilestone(&thereminTrophies[1], minutesPlayed, 100);
                        trophyUpdateMilestone(&thereminTrophies[2], minutesPlayed, 20);
                        trophyUpdateMilestone(&thereminTrophies[3], minutesPlayed, 25);
                    }
                }

                theremin->playingStateElapsedUs = 0;
            }
            else
            {
                theremin->playingStateElapsedUs += elapsedUs;
            }

            int32_t volumeTarget;
            if (theremin->volumeTouch.touched)
            {
                volumeTarget = CLAMP(1023 - theremin->volumeTouch.position, 0, 1023);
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
                pitchTarget = CLAMP(1023 - theremin->pitchTouch.position, 0, 1023);
            }
            else
            {
                pitchTarget = 0;
            }
            theremin->pitch += CLAMP(pitchTarget - theremin->pitch, -elapsedUs / PITCH_CHANGE_US_PER_STEP,
                                     elapsedUs / PITCH_CHANGE_US_PER_STEP);

            int32_t noteHz   = theremin->pitch * (THEREMIN_MAX_HZ - THEREMIN_MIN_HZ) / 1023 + THEREMIN_MIN_HZ;
            const char* note = NULL;
            if (theremin->pitchTouch.touched)
            {
                int32_t closestFreq = 0;
                for (int i = 0; i < ARRAY_SIZE(noteFreqs); i++)
                {
                    if (ABS(noteHz - noteFreqs[i]) < ABS(noteHz - closestFreq))
                    {
                        closestFreq = noteFreqs[i];
                        note        = noteNames[i];
                    }
                }
            }
            noteHz = noteHz << theremin->octave;
            swSynthSetFreq(&theremin->thereminOsc, noteHz);

            swSynthSetVolume(&theremin->thereminOsc, theremin->volume * THEREMIN_MAX_VOLUME / 1023);

            int32_t shakeForeX = 0;
            int16_t shakeMidX  = 0;
            int16_t shakeBackX = 0;
            if (theremin->volume > 0)
            {
                theremin->shakeTimeUs = (theremin->shakeTimeUs + elapsedUs) % SHAKE_PERIOD_US;
                int16_t angle         = theremin->shakeTimeUs * 359 / SHAKE_PERIOD_US;
                shakeForeX            = getSin1024(angle) * theremin->volume * SHAKE_RANGE_FG / 1023 / 1023;
                shakeMidX             = shakeForeX * 67 / 100 * -1;
                shakeBackX            = shakeForeX * 33 / 100;
            }
            else
            {
                theremin->shakeTimeUs = 0;
            }

            drawWsgSimple(&theremin->wsg.veins, shakeBackX, 0);

            int16_t volumeOrganX = -SHAKE_RANGE_FG + shakeForeX;
            int16_t volumeOrganY = VOLUME_ORGAN_Y_OFFSET;
            int16_t volumeFlapY  = volumeOrganY - 1;
            int32_t volumeFlapRot
                = -theremin->volume * (VOLUME_FLAP_MAX_DEG - VOLUME_FLAP_MIN_DEG) / 1023 - VOLUME_FLAP_MIN_DEG;
            int16_t volumeChorusX = -SHAKE_RANGE_FG + shakeMidX;
            int16_t volumeChorusY = VOLUME_CHORUS_Y_OFFSET;

            if (theremin->dripY == 0 || theremin->dripY > TFT_HEIGHT + theremin->wsg.slimeDrip.h)
            {
                theremin->dripTimeUs = esp_random() % (DRIP_MAX_DELAY_US - DRIP_MIN_DELAY_US) + DRIP_MIN_DELAY_US;
                theremin->dripY      = -theremin->wsg.slimeDrip.h; // Hide offscreen for now
            }

            int16_t dripY = 0;
            if (theremin->dripTimeUs > 0)
            {
                theremin->dripX = volumeOrganX + 86;
                if (theremin->dripTimeUs > elapsedUs)
                {
                    theremin->dripTimeUs -= elapsedUs;
                    if (theremin->dripTimeUs < DRIP_PEEK_THRESHOLD_US)
                    {
                        theremin->dripY = 87 - theremin->dripTimeUs * DRIP_PEEK_STEPS / DRIP_PEEK_THRESHOLD_US;
                    }
                }
                else
                {
                    theremin->dripTimeUs = 0;
                    theremin->dripYSpeed = 0;
                }
            }
            else
            {
                theremin->dripYSpeed += DRIP_Y_ACCEL_PX_PER_US_SQ * elapsedUs;
                theremin->dripY = theremin->dripY + theremin->dripYSpeed * elapsedUs;
            }
            if (dripY == 0)
            {
                dripY = theremin->dripY;
            }

            drawWsgSimple(&theremin->wsg.volumeChorus, volumeChorusX, volumeChorusY);
            drawWsgSimple(&theremin->wsg.slimeDrip, theremin->dripX, dripY);
            drawWsgSimple(&theremin->wsg.volumeOrgan, volumeOrganX, volumeOrganY);
            drawWsg(&theremin->wsg.volumeFlap, volumeOrganX + VOLUME_FLAP_X_OFFSET, volumeFlapY, false, false,
                    (volumeFlapRot + 360) % 360);

            int16_t pitchOrganX = PITCH_ORGAN_X_OFFSET + shakeForeX;
            int16_t pitchOrganY = 0;
            if (theremin->pitch != 0)
            {
                pitchOrganY = -theremin->pitch * PITCH_ORGAN_Y_SPAN / 1023;
            }
            drawWsgSimple(&theremin->wsg.pitchOrgan, pitchOrganX, pitchOrganY);
            int16_t maskWidth = theremin->pitch * (PITCH_ORGAN_MASK_WIDTH_MAX - PITCH_ORGAN_MASK_WIDTH_MIN) / 1023
                                + PITCH_ORGAN_MASK_WIDTH_MIN;
            int16_t maskHeight = theremin->pitch * (PITCH_ORGAN_MASK_HEIGHT_MAX - PITCH_ORGAN_MASK_HEIGHT_MIN) / 1023
                                 + PITCH_ORGAN_MASK_HEIGHT_MIN;
            drawEllipseFilled(pitchOrganX + 8, pitchOrganY + 196 + maskHeight / 2, maskWidth / 2, maskHeight / 2, c100);
            drawEllipseFilled(pitchOrganX + 37, pitchOrganY + 192 + maskHeight / 2, maskWidth / 2, maskHeight / 2,
                              c100);

            drawWsgSimple(&theremin->wsg.fadeBottomLeft, 0, TFT_HEIGHT - theremin->wsg.fadeBottomLeft.h);
            drawWsgSimple(&theremin->wsg.fadeBottomRight, TFT_WIDTH - theremin->wsg.fadeBottomRight.w,
                          TFT_HEIGHT - theremin->wsg.fadeBottomRight.h);
            drawWsgSimple(&theremin->wsg.fadeTopLeft, 0, 0);
            drawWsgSimple(&theremin->wsg.fadeTopRight, TFT_WIDTH - theremin->wsg.fadeTopRight.w, 0);

            const char* msg = NULL;
            if (theremin->messageTimeUs > 0)
            {
                msg = theremin->message;
                theremin->messageTimeUs -= elapsedUs;
            }
            else if (theremin->showNote)
            {
                msg = note;
            }
            if (msg != NULL)
            {
                uint16_t tw = MAX(textWidth(&theremin->largeFont, msg), 48);
                drawText(&theremin->largeFont, c555, msg, TFT_WIDTH - tw - 14, TFT_HEIGHT - theremin->largeFont.height);
            }

            theremin->postIntroFadeInRemainingUs = MAX(theremin->postIntroFadeInRemainingUs - elapsedUs, 0);
            if (theremin->postIntroFadeInRemainingUs > 0)
            {
                uint8_t shadeLevel = theremin->postIntroFadeInRemainingUs / (INTRO_ANIM_FADE_LENGTH_US / 5);
                if (shadeLevel <= 4)
                {
                    shadeDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, shadeLevel, c555);

                    uint8_t ledLevel = theremin->postIntroFadeInRemainingUs / (INTRO_ANIM_FADE_LENGTH_US / 255);
                    for (int i = 0; i < INNER_RING_LEDS; i++)
                    {
                        theremin->leds[i].r = ledLevel;
                        theremin->leds[i].g = ledLevel;
                        theremin->leds[i].b = ledLevel;
                    }
                }
            }
            else
            {
                for (int i = 0; i < CONFIG_NUM_LEDS; i++)
                {
                    theremin->leds[i].r = theremin->volume * 255 / 1023;
                    theremin->leds[i].g = theremin->volume * 128 / 1023;
                    theremin->leds[i].b = theremin->volume * 128 / 1023;
                }
            }

            break;
        }
    }

    setLeds(theremin->leds, CONFIG_NUM_LEDS);
}

static void thereminBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    paletteColor_t color;
    switch (theremin->state)
    {
        case THEREMIN_INTRO:
        case THEREMIN_TUTORIAL:
            color = c000;
            break;

        case THEREMIN_RUNNING:
        default:
            color = c100;
            break;
    }

    fillDisplayArea(x, y, x + w, y + h, color);
}

static void thereminDacCallback(int16_t* samples, int16_t len)
{
    for (int16_t i = 0; i < len; i++)
    {
        samples[i] = swSynthMixOscillators(theremin->oscillators, ARRAY_SIZE(theremin->oscillators));
    }
}

static int16_t thereminGenerateWaveform(uint16_t idx, void* data)
{
    int8_t multiplier = 1;
    if (theremin->waveform == 3)
    {
        multiplier = 4;
    }
    return thereminWaveforms[theremin->waveform].table[idx] * multiplier;
}
