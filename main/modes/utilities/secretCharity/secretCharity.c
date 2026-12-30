#include "secretCharity.h"

#define FPS         16
#define MAX_DOLLAHS 1000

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

static const cnfsFileIdx_t miscImgs[] = {SCM_DOLLAH_WSG, SCM_COOKIE_WSG, SCM_DONUT_WSG};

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
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "Do it like Dolly",
        .description = "Give 925 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "Okay, Moneybags",
        .description = "Give 1000 dollars",
        .image       = NO_IMAGE_SET,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
};

const trophySettings_t scmTrophySettings = {
    .drawFromBottom   = true,
    .staticDurationUs = DRAW_STATIC_US * 2,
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
    int dudeIndex;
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
    int dudeTick;

} secretCharityData_t;
secretCharityData_t* scd;

static void secretCharityEnterMode();
static void secretCharityExitMode();
static void secretCharityMainLoop();
void dudeWave(int dude);
void hueyDance(void);
void hueyGlasses(void);
void hueyThumbs(void);
void hueyDac(void);
void hueyWords(void);
void drawDollah(void);
void scmTrophyUpdate(void);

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

static void secretCharityEnterMode()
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
}

static void secretCharityExitMode()
{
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
                    scd->dollahX[scd->numDollahs]      = -280 + (esp_random() % (540 - (-280) + 1));
                    scd->dollahY[scd->numDollahs]      = -(esp_random() % (TFT_HEIGHT));
                    scd->dollahCookie[scd->numDollahs] = esp_random() % 100;
                    scd->numDollahs++;
                    ESP_LOGI("SCM", "Dollahs %d", scd->numDollahs);
                    scmTrophyUpdate();
                }
            }
        }
    }

    // Only advance the dude animation state every 4th tick, so it plays at the
    // same speed as it did when FPS was 4 (16 / 4 == 4)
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
                ESP_LOGI("Secret Charity", "Duder: %d", scd->duder);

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
                        ESP_LOGI("Secret Charity", "Picker: %d", picker);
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
                        if (picker >= 40) // 40% chance to wave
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
        ESP_LOGI("SCM", "Secret Charity Anim Frame: %d", scd->animFrame);
        ESP_LOGI("SCM", "Repeat? %d", (int)scd->repeat);
        if (scd->animFrame > scd->animFrames)
        {
            scd->animFrame = 0;
        }
    }

    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c200);
    drawDollah();
    drawWsgSimple(&scd->dudeWsgs[scd->animIndex + scd->animFrame], 0, 0);
    ESP_LOGI("SCM", "Dude: %d", scd->dude);
    if (scd->dude == HUEY)
    {
        hueyWords();
    }
    else
    {
        drawWsgSimple(&scd->textWsgs[3], 0, 0);
    }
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
    if (scd->numDollahs < 150)
    {
        dollahs = scd->numDollahs;
    }
    else
    {
        dollahs = 150; // hardware got really mad at me after 150 dollahs on the screen
    }

    for (int i = 0; i < dollahs; i++)
    {
        scd->dollahY[i] += 4; // move the dollah down by 4 pixels each frame

        if (scd->dollahY[i] >= TFT_HEIGHT)
        {
            scd->dollahX[i]
                = -20 + (esp_random() % (300)); // i want the dollahs to be off screen sometimes to be a bit more random
            scd->dollahY[i]      = -(esp_random() % (TFT_HEIGHT));
            scd->dollahCookie[i] = esp_random() % 100; // 0-99, 69 is the cookie, 42 is the donut
        }
        if (scd->dollahCookie[i] == 69) // occasionally draw a cookie instead of a dollar
        {
            drawWsgSimple(&scd->miscWsgs[1], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
        }
        else if (scd->dollahCookie[i] == 42)
        {
            drawWsgSimple(&scd->miscWsgs[2], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
        }
        else
        {
            drawWsgSimple(&scd->miscWsgs[0], scd->dollahX[i] + esp_random() % 3, scd->dollahY[i]);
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
        case 145:
            trophyUpdate(&scmTrophies[2], 1, true);
            break;
        case 500:
            trophyUpdate(&scmTrophies[3], 1, true);
            break;
        case 925:
            trophyUpdate(&scmTrophies[4], 1, true);
            break;
        case 1000:
            trophyUpdate(&scmTrophies[5], 1, true);
            break;
    }
}