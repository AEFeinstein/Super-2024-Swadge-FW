#include "secretCharity.h"

const char charityModeName[] = "Secret Charity Mode";

static const cnfsFileIdx_t secretCharityDudes[] = {
    SCM_ADAM_1_WSG, SCM_ADAM_2_WSG, SCM_DAC_1_WSG,  SCM_DAC_2_WSG,   SCM_HUEY_1_WSG,
    SCM_HUEY_2_WSG, SCM_HUEY_3_WSG, SCM_HUEY_4_WSG, SCM_HUEY_5_WSG,  SCM_HUEY_6_WSG,
    SCM_HUEY_7_WSG, SCM_HUEY_8_WSG, SCM_HUEY_9_WSG, SCM_HUEY_10_WSG, SCM_HUEY_11_WSG,
};

// Adam is dudes 0-1, Dac is 1-2, Huey is 3-14

static const cnfsFileIdx_t secretCharityText[] = {
    SCM_HU_WSG,
    SCM_EY_WSG,
    SCM_AUCTION_WSG,
    SCM_BIG_HUEY_WSG,
};

// display frames for each text option
static const int secretCharityTextFrames[] = {
    2,  // SCM_HU_WSG
    2,  // SCM_EY_WSG
    16, // SCM_AUCTION_WSG
    4,  // SCM_BIG_HUEY_WSG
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
    dude_t dude;
    int dudeIndex;
    int animIndex;
    int animFrames;
    int animFrame;
    int duder;
    int repeat;
    int wordFrame;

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
};

static void secretCharityEnterMode()
{
    setFrameRateUs(1000000 / 4); // set frame rate to 4fps

    scd = (secretCharityData_t*)heap_caps_calloc(1, sizeof(secretCharityData_t), MALLOC_CAP_8BIT);

    scd->dudeWsgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(secretCharityDudes), sizeof(wsg_t), MALLOC_CAP_8BIT);
    scd->textWsgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(secretCharityText), sizeof(wsg_t), MALLOC_CAP_8BIT);

    for (int i = 0; i < ARRAY_SIZE(secretCharityDudes); i++)
    {
        loadWsg(secretCharityDudes[i], &scd->dudeWsgs[i], true);
    }
    for (int i = 0; i < ARRAY_SIZE(secretCharityText); i++)
    {
        loadWsg(secretCharityText[i], &scd->textWsgs[i], true);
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

    heap_caps_free(scd->dudeWsgs);
    heap_caps_free(scd->textWsgs);
    heap_caps_free(scd);
}

static void secretCharityMainLoop(int64_t elapsedUs)
{
    scd->duder = esp_random() % 100;
    ESP_LOGI("Secret Charity", "Duder: %d", scd->duder);
    if (scd->duder == 0)
    {
        scd->dude = ADAM;
    }
    else if (scd->duder == 99)
    {
        scd->dude = DAC;
    }
    else
    {
        scd->dude = HUEY;
    }

    if (scd->animFrame == 0)
    {
        if (scd->repeat > 0)
        {
            scd->repeat--;
        }
        else
        {
            switch (scd->dude)
            {
                case HUEY:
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
                    break;
                case ADAM:
                    dudeWave(ADAM);
                    break;
                case DAC:
                    dudeWave(DAC);
                    break;
            }
        }
    }

    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c200);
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
    scd->animFrame++;
    ESP_LOGI("SCM", "Secret Charity Anim Frame: %d", scd->animFrame);
    ESP_LOGI("SCM", "Repeat? %d", (int)scd->repeat);
    if (scd->animFrame > scd->animFrames)
    {
        scd->animFrame = 0;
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
        scd->repeat = esp_random() % 4; // 0-3 extra repeats of the wave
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
    scd->repeat     = esp_random() % 4;
}

void hueyGlasses(void)
{
    scd->animIndex  = 11;
    scd->animFrames = 1;
    scd->repeat     = esp_random() % 4;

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
        if (scd->wordFrame >= framesSoFar)
        {
            scd->wordFrame = 0;
        }
    }