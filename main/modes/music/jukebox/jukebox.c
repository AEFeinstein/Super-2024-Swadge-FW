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

/*==============================================================================
 * Defines
 *============================================================================*/

#define CORNER_OFFSET           14
#define JUKEBOX_SPRITE_Y_OFFSET 3
#define LINE_BREAK_LONG_Y       8
#define LINE_BREAK_SHORT_Y      3
#define ARROW_OFFSET_FROM_TEXT  8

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
    const bool generalMidi;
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
    // Fonts
    font_t radiostars;

    // WSGs
    wsg_t arrow;
    wsg_t jukeboxSprite;

    // Touch
    int32_t touchAngle;
    int32_t touchRadius;
    int32_t touchIntensity;

    // Light Dances
    portableDance_t* portableDances;

    // Jukebox Stuff
    uint8_t UI_Idx;
    uint8_t UI_playbackIdx;
    uint8_t UI_categoryIdx;
    uint8_t UI_modeIdx;
    uint8_t UI_trackIdx;
    bool isPlaying;

    // Loaded MIDIs
    midiFile_t** bgmMidis;
    midiFile_t** sfxMidis;

    // Screen Decorations
    jukeboxDecoration_t decorations[MAX_DECORATIONS_ON_SCREEN];
    int64_t usSinceLastDecoration;
    uint32_t usBetweenDecorations;
    wsg_t noteGraphics[ARRAY_SIZE(noteGraphics)];
} jukebox_t;

/*==============================================================================
 * Prototypes
 *============================================================================*/

void jukeboxEnterMode(void);
void jukeboxExitMode(void);
void jukeboxButtonCallback(buttonEvt_t* evt);
void jukeboxMainLoop(int64_t elapsedUs);
void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);

void jukeboxBzrDoneCb(void);
midiFile_t** jukeboxLoadModes(const jukeboxMode_t* modeArray, uint8_t numModes);
void jukeboxFreeModes(const jukeboxMode_t* modeArray, uint8_t numModes, midiFile_t** midis);

bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i);

/*==============================================================================
 * Const Variables
 *============================================================================*/

static const char jukeboxName[] = "Jukebox";

// Text
#ifdef SW_VOL_CONTROL
static const char str_bgm_muted[] = "Swadge music is muted!";
static const char str_sfx_muted[] = "Swadge SFX are muted!";
#endif
static const char str_mode[]       = "Mode";
static const char str_bgm[]        = "Music";
static const char str_sfx[]        = "SFX";
static const char str_playback[]       = "Playback:";
static const char* playbacks[] = {"Autoplay", "Shuffle", "Play Once", "Loop"};
static const char str_category[]  = "Category:";
static const char* Categories[] = {"Music", "Sound Effects"};
static const char str_mode[]  = "Mode:";
static const char str_track[]  = "Track:";

static const char str_start[]       = "Start";
static const char str_stop[]       = "Stop";
static const char str_skip[] = "Skip";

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

static const jukeboxTrack_t tutorial[] = {
    {
        .fIdx = MAXIMUM_HYPE_CREDITS_TEASER_MID,
        .name = "Maximum Hype Teaser",
    },
    {
        .fIdx = INTROJINGLE_MID,
        .name = "Intro Jingle",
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
        .mode    = &tomisQuestMode,
        .tracks       = tomisQuest,
        .numTracks    = ARRAY_SIZE(tomisQuest),
        .hasMusic = true,
        .hasSfx = true,
        .generalMidi = true,
    },
    {
        .mode    = &roboRunnerMode,
        .tracks       = roboRunner,
        .numTracks    = ARRAY_SIZE(roboRunner),
        .hasMusic = true,
        .hasSfx = true,
        .generalMidi = true,
    },
    {
        .mode    = &roboRunnerMode,
        .tracks       = bgm_roboRunner,
        .numSongs    = ARRAY_SIZE(bgm_roboRunner),
        .generalMidi = true,
    },
    {
        .mode    = &introMode,
        .tracks       = bgm_tutorial,
        .numSongs    = ARRAY_SIZE(bgm_tutorial),
        .generalMidi = true,
    },
    {
        .mode    = &modeCredits,
        .tracks       = bgm_credits,
        .numSongs    = ARRAY_SIZE(bgm_credits),
        .generalMidi = true,
    },
};

static const jukeboxMode_t sfxModes[] = {
    {
        .mode    = &introMode,
        .tracks       = sfx_tutorial,
        .numSongs    = ARRAY_SIZE(sfx_tutorial),
        .generalMidi = true,
    },
    {
        .category    = &mainMenuMode,
        .tracks       = sfx_mainMenu,
        .numSongs    = ARRAY_SIZE(sfx_mainMenu),
        .generalMidi = true,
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

jukebox_t* jukebox;

/*============================================================================
 * Functions
 *==========================================================================*/

/**
 * Initializer for jukebox
 */
void jukeboxEnterMode(void)
{
    // Allocate zero'd memory for the mode
    jukebox = heap_caps_calloc(1, sizeof(jukebox_t), MALLOC_CAP_8BIT);

    // Enter music submode
    jukebox->inMusicSubmode = true;

    // Load fonts
    loadFont(RADIOSTARS_FONT, &jukebox->radiostars, false);

    // Load images
    loadWsg(ARROW_10_WSG, &jukebox->arrow, false);
    loadWsg(JUKEBOX_WSG, &jukebox->jukeboxSprite, false);

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        loadWsg(noteGraphics[i], &jukebox->noteGraphics[i], false);
    }

    // Load midis
    jukebox->bgmMidis = jukeboxLoadModes(bgmModes, ARRAY_SIZE(bgmModes));
    jukebox->sfxMidis = jukeboxLoadModes(sfxModes, ARRAY_SIZE(sfxModes));

    // Initialize portable dances

    jukebox->portableDances = initPortableDance(NULL);

    // Disable Comet {R,G,B}, Rise {R,G,B}, Pulse {R,G,B}, and Fire {G,B}
    portableDanceDisableDance(jukebox->portableDances, "Comet R");
    portableDanceDisableDance(jukebox->portableDances, "Comet G");
    portableDanceDisableDance(jukebox->portableDances, "Comet B");
    portableDanceDisableDance(jukebox->portableDances, "Rise R");
    portableDanceDisableDance(jukebox->portableDances, "Rise G");
    portableDanceDisableDance(jukebox->portableDances, "Rise B");
    portableDanceDisableDance(jukebox->portableDances, "Pulse R");
    portableDanceDisableDance(jukebox->portableDances, "Pulse G");
    portableDanceDisableDance(jukebox->portableDances, "Pulse B");
    portableDanceDisableDance(jukebox->portableDances, "Fire G");
    portableDanceDisableDance(jukebox->portableDances, "Fire B");
    portableDanceDisableDance(jukebox->portableDances, "Flashlight");

    globalMidiPlayerStop(true);
}

/**
 * Called when jukebox is exited
 */
void jukeboxExitMode(void)
{
    globalMidiPlayerStop(true);

    // Free fonts
    freeFont(&jukebox->radiostars);

    // Free images
    freeWsg(&jukebox->arrow);
    freeWsg(&jukebox->jukeboxSprite);

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        freeWsg(&jukebox->noteGraphics[i]);
    }

    // Free allocated midis
    jukeboxFreeModes(bgmModes, ARRAY_SIZE(bgmModes), jukebox->bgmMidis);
    jukeboxFreeModes(sfxModes, ARRAY_SIZE(sfxModes), jukebox->sfxMidis);

    // Free dances
    freePortableDance(jukebox->portableDances);

    heap_caps_free(jukebox);
}

/**
 * @brief Button callback function
 *
 * @param evt The button event that occurred
 */
void jukeboxButtonCallback(buttonEvt_t* evt)
{
    if (!evt->down)
    {
        return;
    }

    switch (evt->button)
    {
        case PB_A:
        {
            if (jukebox->isPlaying)
            {
                globalMidiPlayerStop(true);
                jukebox->isPlaying = false;
            }
            else
            {
                if (jukebox->inMusicSubmode)
                {
                    if (globalMidiPlayerGet(MIDI_BGM) != NULL)
                    {
                        globalMidiPlayerGet(MIDI_BGM)->loop = bgmModes[jukebox->categoryIdx].shouldLoop;
                    }

                    if (bgmModes[jukebox->categoryIdx].generalMidi)
                    {
                        midiGmOn(globalMidiPlayerGet(MIDI_BGM));
                    }
                    else
                    {
                        midiGmOff(globalMidiPlayerGet(MIDI_BGM));
                    }

                    globalMidiPlayerPlaySongCb(&jukebox->bgmMidis[jukebox->categoryIdx][jukebox->songIdx], MIDI_BGM,
                                               jukeboxBzrDoneCb);
                }
                else
                {
                    if (globalMidiPlayerGet(MIDI_SFX) != NULL)
                    {
                        globalMidiPlayerGet(MIDI_SFX)->loop = sfxModes[jukebox->categoryIdx].shouldLoop;
                    }

                    if (sfxModes[jukebox->categoryIdx].generalMidi)
                    {
                        midiGmOn(globalMidiPlayerGet(MIDI_SFX));
                    }
                    else
                    {
                        midiGmOff(globalMidiPlayerGet(MIDI_SFX));
                    }

                    globalMidiPlayerPlaySongCb(&jukebox->sfxMidis[jukebox->categoryIdx][jukebox->songIdx], MIDI_SFX,
                                               jukeboxBzrDoneCb);
                }
                jukebox->isPlaying            = true;
                jukebox->usBetweenDecorations = 0;
            }
            break;
        }
        case PB_B:
        {
            portableDanceNext(jukebox->portableDances);
            break;
        }
        case PB_SELECT:
        {
            break;
        }
        case PB_START:
        {
            globalMidiPlayerStop(true);
            jukebox->isPlaying      = false;
            jukebox->categoryIdx    = 0;
            jukebox->songIdx        = 0;
            jukebox->inMusicSubmode = !jukebox->inMusicSubmode;
            break;
        }
        case PB_UP:
        {
            uint8_t length;
            if (jukebox->inMusicSubmode)
            {
                length = ARRAY_SIZE(bgmModes);
            }
            else
            {
                length = ARRAY_SIZE(sfxModes);
            }

            uint8_t before = jukebox->categoryIdx;
            if (jukebox->categoryIdx == 0)
            {
                jukebox->categoryIdx = length;
            }
            jukebox->categoryIdx = jukebox->categoryIdx - 1;
            if (jukebox->categoryIdx != before)
            {
                globalMidiPlayerStop(true);
                jukebox->isPlaying = false;
                jukebox->songIdx   = 0;
            }
            break;
        }
        case PB_DOWN:
        {
            uint8_t length;
            if (jukebox->inMusicSubmode)
            {
                length = ARRAY_SIZE(bgmModes);
            }
            else
            {
                length = ARRAY_SIZE(sfxModes);
            }

            uint8_t before       = jukebox->categoryIdx;
            jukebox->categoryIdx = (jukebox->categoryIdx + 1) % length;
            if (jukebox->categoryIdx != before)
            {
                globalMidiPlayerStop(true);
                jukebox->isPlaying = false;
                jukebox->songIdx   = 0;
            }
            break;
        }
        case PB_LEFT:
        {
            uint8_t length;
            if (jukebox->inMusicSubmode)
            {
                length = bgmModes[jukebox->categoryIdx].numSongs;
            }
            else
            {
                length = sfxModes[jukebox->categoryIdx].numSongs;
            }

            uint8_t before = jukebox->songIdx;
            if (jukebox->songIdx == 0)
            {
                jukebox->songIdx = length;
            }
            jukebox->songIdx = jukebox->songIdx - 1;
            if (jukebox->songIdx != before)
            {
                globalMidiPlayerStop(true);
                jukebox->isPlaying = false;
            }
            break;
        }
        case PB_RIGHT:
        {
            uint8_t length;
            if (jukebox->inMusicSubmode)
            {
                length = bgmModes[jukebox->categoryIdx].numSongs;
            }
            else
            {
                length = sfxModes[jukebox->categoryIdx].numSongs;
            }

            uint8_t before   = jukebox->songIdx;
            jukebox->songIdx = (jukebox->songIdx + 1) % length;
            if (jukebox->songIdx != before)
            {
                globalMidiPlayerStop(true);
                jukebox->isPlaying = false;
            }
            break;
        }
        default:
        {
            break;
        }
    }
}

/**
 * @brief Update the display by drawing the current state of affairs
 *
 * @param elapsedUs The time since this was last called
 */
void jukeboxMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        jukeboxButtonCallback(&evt);
    }

    if (getTouchJoystick(&jukebox->touchAngle, &jukebox->touchRadius, &jukebox->touchIntensity))
    {
        setLedBrightnessSetting((jukebox->touchAngle * (MAX_LED_BRIGHTNESS + 1)) / 360);
    }

    portableDanceMainLoop(jukebox->portableDances, elapsedUs);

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
            uint8_t index         = esp_random() % ARRAY_SIZE(noteGraphics);
            decoration->graphic   = &jukebox->noteGraphics[index];
            decoration->x         = (esp_random() % TFT_WIDTH) - (decoration->graphic->w / 2);
            decoration->y         = TFT_HEIGHT - 1;
            decoration->rotateDeg = (esp_random() % (MAX_DECORATION_ROTATE_DEG * 2 + 1)) - MAX_DECORATION_ROTATE_DEG;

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

    // Plot the button funcs
    // LEDs
    drawText(&jukebox->radiostars, c555, str_playback, CORNER_OFFSET, CORNER_OFFSET);
    // Light dance name
    // drawText(&(jukebox->radiostars), c444, portableDanceGetName(jukebox->portableDances),
    //          TFT_WIDTH - CORNER_OFFSET - textWidth(&jukebox->radiostars, portableDanceGetName(jukebox->portableDances)),
    //          CORNER_OFFSET);

    // Music/SFX
    drawText(&jukebox->radiostars, c555, str_music_sfx, CORNER_OFFSET,
             CORNER_OFFSET + LINE_BREAK_LONG_Y + jukebox->radiostars.height);
    // "Music" or "SFX"
    const char* curMusicSfxStr = jukebox->inMusicSubmode ? str_bgm : str_sfx;
    drawText(&(jukebox->radiostars), c444, curMusicSfxStr,
             TFT_WIDTH - CORNER_OFFSET - textWidth(&jukebox->radiostars, curMusicSfxStr),
             CORNER_OFFSET + LINE_BREAK_LONG_Y + jukebox->radiostars.height);

    // LED Brightness
    drawText(&jukebox->radiostars, c555, str_brightness, CORNER_OFFSET,
             CORNER_OFFSET + (LINE_BREAK_LONG_Y + jukebox->radiostars.height) * 2);
    char text[32];
    snprintf(text, sizeof(text), "%d", getLedBrightnessSetting());
    drawText(&jukebox->radiostars, c444, text, TFT_WIDTH - textWidth(&jukebox->radiostars, text) - CORNER_OFFSET,
             CORNER_OFFSET + (LINE_BREAK_LONG_Y + jukebox->radiostars.height) * 2);

    // Assume not playing
    paletteColor_t color = c252;
    const char* btnText  = str_play;
    if (jukebox->isPlaying)
    {
        color   = c533;
        btnText = str_stop;
    }

    // Draw A text (play or stop)
    int16_t afterText = drawText(&jukebox->radiostars, color, "A",
                                 TFT_WIDTH - textWidth(&jukebox->radiostars, btnText)
                                     - textWidth(&jukebox->radiostars, "A") - CORNER_OFFSET,
                                 TFT_HEIGHT - jukebox->radiostars.height - CORNER_OFFSET);
    drawText(&jukebox->radiostars, c555, btnText, afterText, TFT_HEIGHT - jukebox->radiostars.height - CORNER_OFFSET);

    const char* categoryName;
    const char* songName;
    const char* songTypeName;
    uint8_t numSongs;
    bool drawNames = false;
    if (jukebox->inMusicSubmode)
    {
#ifdef SW_VOL_CONTROL
        // Warn the user that the swadge is muted, if that's the case
        if (getBgmVolumeSetting() == getBgmVolumeSettingBounds()->min)
        {
            drawText(&jukebox->radiostars, c551, str_bgm_muted,
                     (TFT_WIDTH - textWidth(&jukebox->radiostars, str_bgm_muted)) / 2, TFT_HEIGHT / 2);
        }
        else
#endif
        {
            categoryName = bgmModes[jukebox->categoryIdx].category->modeName;
            songName     = bgmModes[jukebox->categoryIdx].tracks[jukebox->songIdx].name;
            songTypeName = str_bgm;
            numSongs     = bgmModes[jukebox->categoryIdx].numSongs;
            drawNames    = true;
        }
    }
    else
    {
#ifdef SW_VOL_CONTROL
        // Warn the user that the swadge is muted, if that's the case
        if (getSfxVolumeSetting() == getSfxVolumeSettingBounds()->min)
        {
            drawText(&jukebox->radiostars, c551, str_sfx_muted,
                     (TFT_WIDTH - textWidth(&jukebox->radiostars, str_sfx_muted)) / 2, TFT_HEIGHT / 2);
        }
        else
#endif
        {
            categoryName = sfxModes[jukebox->categoryIdx].category->modeName;
            songName     = sfxModes[jukebox->categoryIdx].tracks[jukebox->songIdx].name;
            songTypeName = str_sfx;
            numSongs     = sfxModes[jukebox->categoryIdx].numSongs;
            drawNames    = true;
        }
    }

    if (drawNames)
    {
        // Draw the word "Mode"
        const font_t* nameFont = &(jukebox->radiostars);
        int16_t width          = textWidth(nameFont, str_mode);
        int16_t yOff           = (TFT_HEIGHT - nameFont->height) / 2 - (nameFont->height + 2) * 2;
        drawText(nameFont, c533, str_mode, (TFT_WIDTH - width) / 2, yOff);
        // Draw category arrows if this submode has more than 1 category
        if ((jukebox->inMusicSubmode && ARRAY_SIZE(bgmModes) > 1) || ARRAY_SIZE(sfxModes) > 1)
        {
            drawWsg(&jukebox->arrow, ((TFT_WIDTH - width) / 2) - ARROW_OFFSET_FROM_TEXT - jukebox->arrow.w, yOff, false,
                    false, 0);
            drawWsg(&jukebox->arrow, ((TFT_WIDTH - width) / 2) + width + ARROW_OFFSET_FROM_TEXT, yOff, false, false,
                    180);
        }

        // Draw the mode name
        yOff += nameFont->height + LINE_BREAK_SHORT_Y;
        drawText(nameFont, c533, categoryName, (TFT_WIDTH - textWidth(nameFont, categoryName)) / 2, yOff);

        // Draw either the word "Music" or "SFX"
        yOff += (nameFont->height + LINE_BREAK_SHORT_Y) * 2;
        width = textWidth(nameFont, songTypeName);
        drawText(nameFont, c335, songTypeName, (TFT_WIDTH - width) / 2, yOff);
        // Draw song arrows if this category has more than 1 song
        if (numSongs > 1)
        {
            drawWsg(&jukebox->arrow, ((TFT_WIDTH - width) / 2) - 8 - jukebox->arrow.w, yOff, false, false, 270);
            drawWsg(&jukebox->arrow, ((TFT_WIDTH - width) / 2) + width + 8, yOff, false, false, 90);
        }

        // Draw the song name
        yOff += nameFont->height + LINE_BREAK_SHORT_Y;
        drawText(nameFont, c335, songName, (TFT_WIDTH - textWidth(nameFont, songName)) / 2, yOff);
    }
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
void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    fillDisplayArea(x, y, x + w, y + h, c303);
}

/**
 * @brief Callback after a song is done playing. Handles looping
 */
void jukeboxBzrDoneCb(void)
{
    // printf("bzr done\n");
    const jukeboxCategory_t* category;
    if (jukebox->inMusicSubmode)
    {
        category = bgmModes;
    }
    else
    {
        category = sfxModes;
    }

    if (!category[jukebox->categoryIdx].shouldLoop)
    {
        jukebox->isPlaying = false;
    }
}

/**
 * @brief Load all MIDIs referenced by the Modes
 *
 * @param categoryArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @return A 2D array of loaded MIDIs aligned to the Modes and their songs
 */
midiFile_t** jukeboxLoadModes(const jukeboxCategory_t* categoryArray, uint8_t numModes)
{
    // Allocate an array of pointers, one for each category
    midiFile_t** loadedMidis = heap_caps_calloc(numModes, sizeof(midiFile_t*), MALLOC_CAP_SPIRAM);
    // For each category
    for (int categoryIdx = 0; categoryIdx < numModes; categoryIdx++)
    {
        // Convenience
        const jukeboxCategory_t* category = &categoryArray[categoryIdx];

        // Allocate an array of midiFile_t
        loadedMidis[categoryIdx] = heap_caps_calloc(category->numSongs, sizeof(midiFile_t), MALLOC_CAP_SPIRAM);

        // For each song
        for (int songIdx = 0; songIdx < category->numSongs; songIdx++)
        {
            // Load it
            loadMidiFile(category->songs[songIdx].fIdx, &loadedMidis[categoryIdx][songIdx], true);
        }
    }
    return loadedMidis;
}

/**
 * @brief Free all loaded MIDIs
 *
 * @param categoryArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @param midis A 2D array of MIDIs to free
 */
void jukeboxFreeModes(const jukeboxCategory_t* categoryArray, uint8_t numModes, midiFile_t** midis)
{
    for (uint8_t categoryIdx = 0; categoryIdx < numModes; categoryIdx++)
    {
        for (uint8_t songIdx = 0; songIdx < categoryArray[categoryIdx].numSongs; songIdx++)
        {
            unloadMidiFile(&midis[categoryIdx][songIdx]);
        }
        heap_caps_free(midis[categoryIdx]);
    }
    heap_caps_free(midis);
    midis = NULL;
}

/**
 * @brief Return if a graphic can be rotated 180 degrees
 *
 * @param i The index of the graphic
 * @return true if it can be flipped, false if it can't
 */
bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i)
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
