#include "secretCharity.h"

const char charityModeName[] = "Secret Charity Mode";

static const cnfsFileIdx_t secretCharityDudes[] = {
    SCM_ADAM_1_WSG, SCM_ADAM_2_WSG, SCM_DAC_1_WSG,  SCM_DAC_2_WSG,   SCM_HUEY_1_WSG,
    SCM_HUEY_2_WSG, SCM_HUEY_3_WSG, SCM_HUEY_4_WSG, SCM_HUEY_5_WSG,  SCM_HUEY_6_WSG,
    SCM_HUEY_7_WSG, SCM_HUEY_8_WSG, SCM_HUEY_9_WSG, SCM_HUEY_10_WSG, SCM_HUEY_11_WSG,
};

// Adam is dudes 0-1, Dac is 1-2, Huey is 3-14

static const cnfsFileIdx_t secretCharityText[] = {
    SCM_AUCTION_WSG,
    SCM_BIG_HUEY_WSG,
    SCM_HU_WSG,
    SCM_EY_WSG,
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
    int priority;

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
    setFrameRateUs(1000000 / 20); // set frame rate to 20fps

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
    switch (scd->dude)
    {
        case HUEY:
            int picker = esp_random() % 10;
            if (picker == 0)
            {
                hueyDance();
            }
            if (picker == 1)
            {
                hueyGlasses();
            }
            if (picker == 2)
            {
                hueyDac();
            }
            if (picker == 3)
            {
                hueyThumbs();
            }
            if (picker >= 4)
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

    for (int i = 0; i < scd->animFrames; i++)
    {
        fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c200);
        drawWsgSimple(&scd->dudeWsgs[scd->animIndex + i], 0, 0);
    }
}

void dudeWave(int dude)
{
    scd->animIndex  = 0 + dude * 2;
    scd->animFrames = 2;
}

void hueyThumbs(void)
{
    scd->animIndex  = 4;
    scd->animFrames = 2;
}

void hueyDance(void)
{
    scd->animIndex  = 8;
    scd->animFrames = 3;
}

void hueyGlasses(void)
{
    scd->animIndex  = 11;
    scd->animFrames = 2;
}

void hueyDac(void)
{
    scd->animIndex  = 13;
    scd->animFrames = 2;
}