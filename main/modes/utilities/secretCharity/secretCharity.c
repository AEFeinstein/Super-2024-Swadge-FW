#include "secretCharity.h"

#define FPS 16
#define MAX_DOLLAHS \
    1000 // this is just for max dollahs on screen, you can give as much as you want, you know. its for the kids

const char charityModeName[] = "Charity Mode";

static const cnfsFileIdx_t secretCharityDudes[] = {
    SCM_ADAM_1_WSG, SCM_ADAM_2_WSG, SCM_DAC_1_WSG,  SCM_DAC_2_WSG,   SCM_HUEY_1_WSG,
    SCM_HUEY_2_WSG, SCM_HUEY_3_WSG, SCM_HUEY_4_WSG, SCM_HUEY_5_WSG,  SCM_HUEY_6_WSG,
    SCM_HUEY_7_WSG, SCM_HUEY_8_WSG, SCM_HUEY_9_WSG, SCM_HUEY_10_WSG, SCM_HUEY_11_WSG,
};

// Adam is dudes 0-1, Dac is 1-2, Huey is 3-14

static const cnfsFileIdx_t secretCharityText[] = {
    SCM_HU_WSG,
    SCM_EY_WSG,
    SCM_BIG_HUEY_WSG,
    SCM_AUCTION_WSG,
};

static const cnfsFileIdx_t miscImgs[]
    = {SCM_DOLLAH_WSG, SCM_REDDOLLAH_WSG, SCM_GOLDDOLLAH_WSG, SCM_COOKIE_WSG, SCM_DONUT_WSG};

// display frames for each text option
static const int secretCharityTextFrames[] = {
    FPS / 2, // SCM_HU_WSG
    FPS / 2, // SCM_EY_WSG
    FPS * 2, // SCM_BIG_HUEY_WSG
    FPS * 3, // SCM_AUCTION_WSG
};

const trophyData_t scmTrophies[] = {
    {
        .title       = "Donate to the cause",
        .description = "Give a dollar",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "5 dollar mystery prize",
        .description = "Give 5 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "10 dollar mystery prize",
        .description = "Give 10 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "Aaaand... Nice.",
        .description = "Give 69 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "One badge, please",
        .description = "Give 145 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "John MAGFest",
        .description = "Give 500 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "Big Cheese",
        .description = "Give 750 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "Do it like Dolly",
        .description = "Give 925 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "Okay, Moneybags",
        .description = "Give 1000 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "One year of donations",
        .description = "It's for the kids, man!",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_PROGRESS,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = 123000,
    },
};

const trophySettings_t scmTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 4,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = charityModeName,
};

const trophyDataList_t scmTrophyData = {
    .settings = &scmTrophySettings,
    .list     = scmTrophies,
    .length   = ARRAY_SIZE(scmTrophies),
};

typedef enum
{
    ADAM,
    DAC,
    HUEY,
} dude_t;

typedef struct
{
    wsg_t* dudeWsgs;
    wsg_t* textWsgs;
    wsg_t* miscWsgs;
    dude_t dude;
    int animIndex;
    int animFrames;
    int animFrame;
    int duder;
    int repeat;
    int wordFrame;
    int dollahY[MAX_DOLLAHS];
    int dollahX[MAX_DOLLAHS];
    int dollahCookie[MAX_DOLLAHS];
    int numDollahs;
    bool clearDollahs;
    int drawDollahs;

    int dudeTick;
    int mode_toggle;

    font_t font;
    char dollahText[32];

    led_t leds[CONFIG_NUM_LEDS];
    int ledChaser;

    midiFile_t bgm;
    midiFile_t sfx;

} secretCharityData_t;
secretCharityData_t* scd;

static void secretCharityEnterMode(void);
static void secretCharityExitMode(void);
static void secretCharityMainLoop(int64_t elapsedUs);
void dudeWave(int dude);
void hueyDance(void);
void hueyGlasses(void);
void hueyThumbs(void);
void hueyDac(void);
void hueyWords(void);
void drawDollah(void);
void scmTrophyUpdate(void);
void updateLeds(void);

swadgeMode_t secretCharityMode = {
    .modeName = charityModeName, // Assign the name we created here
    .wifiMode = NO_WIFI,         // If we want WiFi. WiFi is expensive computationally/battery-wise, so disable
                                 // it if you're not going to use it.
    .overrideUsb = false,        // Overrides the default USB behavior. This is helpful for the game controller
                                 // mode but unlikely to be useful for your game.
    .usesAccelerometer = false,  // If we're using motion controls
    .usesThermometer   = false,  // If we're using the internal thermometer
    .overrideSelectBtn = false,  // The select/Menu button has a default behavior. If you want to override it,
                                 // you can set this to true but you'll need to re-implement the
                                 // 'return to main menu' behavior.
    .fnEnterMode              = secretCharityEnterMode, // The enter mode function
    .fnExitMode               = secretCharityExitMode,  // The exit mode function
    .fnMainLoop               = secretCharityMainLoop,  // The loop function
    .fnAudioCallback          = NULL,                   // If the mode uses the microphone
    .fnBackgroundDrawCallback = NULL,                   // Draws a section of the display
    .fnEspNowRecvCb           = NULL,                   // If using Wifi, add the receive function here
    .fnEspNowSendCb           = NULL,                   // If using Wifi, add the send function here
    .fnAdvancedUSB            = NULL,                   // If using advanced USB things.
    .trophyData               = &scmTrophyData,
};

static void secretCharityEnterMode(void)
{
    setFrameRateUs(1000000 / FPS);
    scd = (secretCharityData_t*)heap_caps_calloc(1, sizeof(secretCharityData_t), MALLOC_CAP_8BIT);

    scd->dudeWsgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(secretCharityDudes), sizeof(wsg_t), MALLOC_CAP_8BIT);
    scd->textWsgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(secretCharityText), sizeof(wsg_t), MALLOC_CAP_8BIT);
    scd->miscWsgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(miscImgs), sizeof(wsg_t), MALLOC_CAP_8BIT);

    for (int i = 0; i < ARRAY_SIZE(secretCharityDudes); i++)
    {
        loadWsg(secretCharityDudes[i], &scd->dudeWsgs[i], true);
    }
    for (int i = 0; i < ARRAY_SIZE(secretCharityText); i++)
    {
        loadWsg(secretCharityText[i], &scd->textWsgs[i], true);
    }
    for (int i = 0; i < ARRAY_SIZE(miscImgs); i++)
    {
        loadWsg(miscImgs[i], &scd->miscWsgs[i], true);
    }

    // BGM
    loadMidiFile(LEGACY_PLATFORMER_SOUNDS_BGM_GRIND_PANGOLIN_MID, &scd->bgm, true);
    midiPlayer_t* player = globalMidiPlayerGet(MIDI_BGM);
    player->loop         = true;
    midiGmOn(player);
    globalMidiPlayerPlaySong(&scd->bgm, MIDI_BGM);

    // SFX
    loadMidiFile(LEGACY_PLATFORMER_SOUNDS_SND_COIN_MID, &scd->sfx, true);
    midiPlayer_t* sfxPlayer = globalMidiPlayerGet(MIDI_SFX);
    sfxPlayer->loop         = false;
    midiGmOn(sfxPlayer);

    scd->mode_toggle = 0; // normal mode
    loadFont(MINISHCAP_FONT, &scd->font, true);

    trophyUpdate(&scmTrophies[9], scd->numDollahs, true); // calling this now to just show the user their progress
}

static void secretCharityExitMode(void)
{
    trophyUpdate(&scmTrophies[9], scd->numDollahs, true);
    for (int i = 0; i < ARRAY_SIZE(secretCharityDudes); i++)
    {
        freeWsg(&scd->dudeWsgs[i]);
    }
    for (int i = 0; i < ARRAY_SIZE(secretCharityText); i++)
    {
        freeWsg(&scd->textWsgs[i]);
    }
    for (int i = 0; i < ARRAY_SIZE(miscImgs); i++)
    {
        freeWsg(&scd->miscWsgs[i]);
    }
    globalMidiPlayerStop(MIDI_BGM);
    unloadMidiFile(&scd->bgm);
    unloadMidiFile(&scd->sfx);

    freeFont(&scd->font);
    heap_caps_free(scd->dudeWsgs);
    heap_caps_free(scd->textWsgs);
    heap_caps_free(scd->miscWsgs);
    heap_caps_free(scd);
}

static void secretCharityMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (evt.button & PB_A)
            {
                if (scd->numDollahs < MAX_DOLLAHS)
                {
                    // kick off another dollah
                    scd->dollahX[scd->numDollahs]      = -20 + (esp_random() % 300);
                    scd->dollahY[scd->numDollahs]      = -(esp_random() % 30);
                    scd->dollahCookie[scd->numDollahs] = esp_random() % 100;
                }
                scd->numDollahs++;
                scd->drawDollahs++;
                scmTrophyUpdate();
                globalMidiPlayerPlaySong(&scd->sfx, MIDI_SFX);
            }
            if (evt.button & PB_B)
            {
                scd->clearDollahs = true;
            }
        }
    }

    // Only advance the dude animation state every 4th tick
    scd->dudeTick++;
    if (scd->dudeTick >= (FPS / 4))
    {
        scd->dudeTick = 0;

        // if last animation has completed, animFrame will be 0
        if (scd->animFrame == 0)
        {
            // check to see if we're supposed to repeat the last animation
            if (scd->repeat > 0)
            {
                scd->repeat--;
            }
            else
            {
                scd->duder = esp_random() % 100;

                dude_t prevDude = scd->dude;

                // Select which Charity dude to draw
                if (scd->duder < 5)
                {
                    scd->dude = ADAM;
                }
                else if (scd->duder > 94)
                {
                    scd->dude = DAC;
                }
                else
                {
                    scd->dude = HUEY;
                }

                // reset words when cycling into Huey
                if (scd->dude == HUEY && prevDude != HUEY)
                {
                    scd->wordFrame = 0;
                }

                switch (scd->dude)
                {
                    case HUEY:
                    {
                        int picker = esp_random() % 100;
                        // ESP_LOGI("Secret Charity", "Picker: %d", picker);
                        if (picker >= 0 && picker < 10) // 10% chance to dance
                        {
                            hueyDance();
                        }
                        if (picker >= 10 && picker < 20) // 10% chance to put on glasses
                        {
                            hueyGlasses();
                        }
                        if (picker >= 20 && picker < 25) // 5% chance to be DAC
                        {
                            hueyDac();
                        }
                        if (picker >= 25 && picker < 40) // 15% chance to do thumbs up
                        {
                            hueyThumbs();
                        }
                        if (picker >= 40) // 60% chance to wave
                        {
                            dudeWave(HUEY);
                        }
                    }
                    break;
                    case ADAM:
                    {
                        dudeWave(ADAM);
                        break;
                    }
                    case DAC:
                    {
                        dudeWave(DAC);
                        break;
                    }
                }
            }
        }

        scd->animFrame++;
        if (scd->animFrame > scd->animFrames)
        {
            scd->animFrame = 0;
        }
    }

    drawDollah();
    drawWsgSimple(&scd->dudeWsgs[scd->animIndex + scd->animFrame], 0, 0);
    // ESP_LOGI("SCM", "Dude: %d", scd->dude);
    if (scd->dude == HUEY)
    {
        hueyWords();
    }
    else
    {
        drawWsgSimple(&scd->textWsgs[3], 0, 0);
    }

    snprintf(scd->dollahText, sizeof(scd->dollahText) - 1, "Amount: $%d", scd->drawDollahs);
    drawRectFilled(15, 15, 100, 40, c555);
    drawRect(14, 14, 101, 41, c000);
    drawRect(13, 13, 102, 42, c000);
    drawText(&scd->font, c000, scd->dollahText, 20, 20);
    updateLeds();
    // ESP_LOGI("SCM", "Mode %d", scd->mode_toggle);
    // DRAW_FPS_COUNTER(scd->font);
}

void dudeWave(int dude)
{
    scd->animIndex  = 0 + dude * 2;
    scd->animFrames = 1;
    if (dude == HUEY)
    {
        scd->repeat = 0;
    }
    else
    {
        scd->repeat
            = esp_random() % 10 + 4; // 4-13 extra repeats of the wave, kinda arbitrary but tuned til it looked right
    }
}

void hueyThumbs(void)
{
    scd->animIndex  = 4;
    scd->animFrames = 1;
    scd->repeat     = esp_random() % 4;
}

void hueyDance(void)
{
    scd->animIndex  = 8;
    scd->animFrames = 2;
    scd->repeat
        = esp_random() % 10 + 4; // 4-13 extra repeats of the dance, kinda arbitrary but tuned til it looked right
}

void hueyGlasses(void)
{
    scd->animIndex  = 11;
    scd->animFrames = 1;
    scd->repeat     = esp_random() % 4;
}

void hueyDac(void)
{
    scd->animIndex  = 13;
    scd->animFrames = 1;
    scd->repeat     = 0;
}

void hueyWords(void)
{
    int wordIdx     = 0;
    int framesSoFar = 0;
    int totalFrames = 0;

    for (int i = 0; i < ARRAY_SIZE(secretCharityTextFrames); i++)
    {
        totalFrames += secretCharityTextFrames[i];
    }

    for (int i = 0; i < ARRAY_SIZE(secretCharityTextFrames); i++)
    {
        framesSoFar += secretCharityTextFrames[i];
        if (scd->wordFrame < framesSoFar)
        {
            wordIdx = i;
            break;
        }
    }

    drawWsgSimple(&scd->textWsgs[wordIdx], 0, 0);

    scd->wordFrame++;
    if (scd->wordFrame >= totalFrames)
    {
        scd->wordFrame = 0;
    }
}

void drawDollah(void)
{
    int dollahs = 0;

    if (scd->clearDollahs)
    {
        for (int j = 0; j < MAX_DOLLAHS; j++)
        {
            scd->dollahY[j]      = 0;
            scd->dollahX[j]      = 0;
            scd->dollahCookie[j] = 0;
        }
        scd->mode_toggle  = 0; // reset back to normal mode
        scd->numDollahs   = 0; // redefine dollahs if we want to clear the screen
        scd->clearDollahs = false;
    }

    if (scd->numDollahs < MAX_DOLLAHS)
    {
        dollahs = scd->numDollahs;
    }
    else
    {
        dollahs = MAX_DOLLAHS;
    }

    if (dollahs > 500 && dollahs < 800)
    {
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c200); // sport mode
        scd->mode_toggle = 1;
    }
    else if (dollahs >= 800)
    {
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c500); // ludicrous mode
        scd->mode_toggle = 2;
    }
    else
    {
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c100);
    }

    for (int i = 0; i < dollahs; i++)
    {
        scd->dollahY[i] += (4 + scd->mode_toggle * 2); // move the dollah down by 4 pixels each frame in normal mode, 6
                                                       // in sport mode, and 8 in ludicrous mode

        if (scd->dollahY[i] >= TFT_HEIGHT) // reset the dollah position

        {
            scd->dollahX[i]      = -25 + (esp_random() % 300);
            scd->dollahY[i]      = -(esp_random() % 30);
            scd->dollahCookie[i] = esp_random() % 100; // 0-99, 69 is the cookie, 42 is the donut
        }
        if (scd->dollahCookie[i] == 69) // occasionally draw a cookie instead of a dollar
        {
            drawWsgSimple(&scd->miscWsgs[3], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
        }
        else if (scd->dollahCookie[i] == 42)
        {
            drawWsgSimple(&scd->miscWsgs[4], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
        }
        else
        {
            drawWsgSimple(&scd->miscWsgs[scd->mode_toggle], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
        }
    }
}

void scmTrophyUpdate(void)
{
    switch (scd->numDollahs)
    {
        case 1:
            trophyUpdate(&scmTrophies[0], 1, true);
            break;
        case 5:
            trophyUpdate(&scmTrophies[1], 1, true);
            break;
        case 10:
            trophyUpdate(&scmTrophies[2], 1, true);
            break;
        case 69:
            trophyUpdate(&scmTrophies[3], 1, true);
            break;
        case 145:
            trophyUpdate(&scmTrophies[4], 1, true);
            break;
        case 500:
            trophyUpdate(&scmTrophies[5], 1, true);
            break;
        case 750:
            trophyUpdate(&scmTrophies[6], 1, true);
            break;
        case 925:
            trophyUpdate(&scmTrophies[7], 1, true);
            break;
        case 1000:
            trophyUpdate(&scmTrophies[8], 1, true);
            break;
    }
}

void updateLeds(void)
{
    for (uint8_t i = 0; i < CONFIG_NUM_LEDS; i++)
    {
        scd->leds[i].r = (255 * ((i + 0) % CONFIG_NUM_LEDS)) / (CONFIG_NUM_LEDS - 1);
        scd->leds[i].g = (255 * ((i + 3) % CONFIG_NUM_LEDS)) / (CONFIG_NUM_LEDS - 1);
        scd->leds[i].b = (255 * ((i + 6) % CONFIG_NUM_LEDS)) / (CONFIG_NUM_LEDS - 1);
    }
    scd->leds[scd->ledChaser].r = 255;
    scd->leds[scd->ledChaser].g = 255;
    scd->leds[scd->ledChaser].b = 255;

    scd->ledChaser++;

    if (scd->ledChaser >= CONFIG_NUM_LEDS)
    {
        scd->ledChaser = 0;
    }
    setLeds(scd->leds, CONFIG_NUM_LEDS);
}