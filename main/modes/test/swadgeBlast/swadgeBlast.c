//==============================================================================
// Includes
//==============================================================================

#include "swadgeBlast.h"

#include "fairyDraw.h"
#include "nameList.h"
#include "modeIncludeList.h"

#include "time.h"
#include <sys/time.h>

//==============================================================================
// Defines
//==============================================================================

// NOTE: Pulled from swadgepass.c
#define SWADGE_PASS_PREAMBLE 0x5350 // 'SP' in ASCII
#define SWADGE_PASS_VERSION  1      // Version 1 for 2027
#define MAC_ADDR_LEN         6
#define MAC_STR_LEN          ((2 * MAC_ADDR_LEN) + 1)

//==============================================================================
// Constants
//==============================================================================

const char sbModeName[] = "Swadge Blast (TM)";

// NOTE: Pulled from swadgepass.c
static const char NS_SP[] = "SP";

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    int selection;
    int lastRun;
    bool submitted;
} sbData_t;

//==============================================================================
// Functions declarations
//==============================================================================

static void sbEnterMode(void);
static void sbExitMode(void);
static void sbMainLoop(int64_t elapsedUs);

static void makeFakeSwadgePass(void);

// NOTE: Pulled from swadgepass.c
static void macToStr(const uint8_t* macAddr, char* outStr, size_t outStrLen)
{
    snprintf(outStr, outStrLen, "%02X%02X%02X%02X%02X%02X", macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4],
             macAddr[5]);
}

// NOTE: Pulled from swadgepass.c
static inline void saveTimeToPacket(swadgePassData_t* spd)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    spd->data.timeRecv = tv.tv_sec & 0xFFFFFFFF;
}

//==============================================================================
// Variables
//==============================================================================

swadgeMode_t swadgeBlastMode = {
    .modeName          = sbModeName,
    .wifiMode          = NO_WIFI,
    .overrideUsb       = false,
    .usesAccelerometer = false,
    .usesThermometer   = false,
    .fnEnterMode       = sbEnterMode,
    .fnExitMode        = sbExitMode,
    .fnMainLoop        = sbMainLoop,
    .overrideSelectBtn = false,
};

sbData_t* sbd;

//==============================================================================
// Functions
//==============================================================================

static void sbEnterMode(void)
{
    sbd = heap_caps_calloc(1, sizeof(sbData_t), MALLOC_CAP_8BIT);

    sbd->selection = 1;

    // TODO: Provide button to truncate to max Swadgepasses
    // TODO: Print current listed max swadgepasses
}

static void sbExitMode(void)
{
    heap_caps_free(sbd);
}

static void sbMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            sbd->submitted = false;
            if (evt.button & PB_UP)
            {
                sbd->selection--;
                if (sbd->selection < 1)
                {
                    sbd->selection = 1;
                }
            }
            else if (evt.button & PB_DOWN)
            {
                sbd->selection++;
            }
            else if (evt.button & PB_RIGHT)
            {
                sbd->selection += 100;
            }
            else if (evt.button & PB_LEFT)
            {
                sbd->selection -= 100;
                if (sbd->selection < 1)
                {
                    sbd->selection = 1;
                }
            }
            else if (evt.button & PB_A)
            {
                sbd->lastRun = 0;
                for (int i = 0; i < sbd->selection; i++)
                {
                    makeFakeSwadgePass();
                    sbd->lastRun++;
                }
                sbd->submitted = true;
            }
        }
    }
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c001);
    char buffer[48];
    snprintf(buffer, sizeof(buffer), "Create how many swadgepasses? %d", sbd->selection);
    drawText(getSysFont(), c555, buffer, 12, TFT_HEIGHT / 2 - 6);
    if (sbd->submitted)
    {
        snprintf(buffer, sizeof(buffer), "Made %d swadgepasses", sbd->lastRun);
        drawText(getSysFont(), c550, buffer, 32, TFT_HEIGHT / 2 + 32);
    }
}

//==============================================================================
// Static Functions
//==============================================================================

static void makeFakeSwadgePass(void)
{
    swadgePassData_t* spd = heap_caps_calloc(1, sizeof(swadgePassData_t), MALLOC_CAP_8BIT);

    // Full data
    uint8_t mac[MAC_ADDR_LEN];
    for (int i = 0; i < 6; i++)
    {
        mac[i] = esp_random() % 256;
    }
    char buffer[MAC_STR_LEN];
    macToStr(mac, buffer, sizeof(buffer));
    memcpy(spd->key, buffer, sizeof(buffer));
    saveTimeToPacket(spd);

    // Packet
    swadgePassPacket_t* packet = &spd->data.packet;

    // Set the preamble
    packet->preamble = SWADGE_PASS_PREAMBLE;
    packet->version  = SWADGE_PASS_VERSION;

    // Load common data
    nameData_t nd;
    generateRandUsername(&nd);
    packet->username     = GET_PACKED_USERNAME(nd);
    packet->totalScore   = esp_random() & 0xFFFF;
    packet->packedTrophy = trophyGetLatestPacked();

    // Random fairy data
    drawFairy_t df;
    savedProfile_t sp;
    df.fsp = &sp;
    fcGenerateRandomFairy(&df);
    fcFreeFairyImgs(&df);
    packet->fairyCol.fairy             = df.fsp->fairy;
    packet->fairyCol.card.attendeeType = esp_random() % 16;
    packet->fairyCol.card.cardBG       = esp_random() % 16;
    packet->fairyCol.card.team         = 1 + esp_random() % 3;
    packet->fairyCol.card.years        = esp_random() % 16;
    packet->fairyCol.card.initialized  = true;

    // Gotta go
    packet->gottaGo.maxLevels  = esp_random() % 100;
    packet->gottaGo.accuracy   = esp_random() % 1000;
    packet->gottaGo.totalScore = esp_random() % 70000;
    packet->gottaGo.adjScore   = esp_random() % 70000;

    // Write out appropriate data
    // Data
    writeNamespaceNvsBlob(NS_SP, spd->key, (void*)&spd->data, sizeof(swadgePassNvs_t));
}