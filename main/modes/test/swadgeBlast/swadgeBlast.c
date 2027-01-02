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
    bool trimmed;
    bool erased;
} sbData_t;

//==============================================================================
// Function declarations
//==============================================================================

static void sbEnterMode(void);
static void sbExitMode(void);
static void sbMainLoop(int64_t elapsedUs);

static void makeFakeSwadgePass(void);
static void deleteSwadgePassData(void);

static inline void macToStr(const uint8_t* macAddr, char* outStr, size_t outStrLen);
static inline void saveTimeToPacket(swadgePassData_t* spd);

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
            sbd->trimmed   = false;
            sbd->erased    = false;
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
            else if (evt.button & PB_B)
            {
                pruneSwadgePasses();
                sbd->trimmed = true;
            }
            else if (evt.button & PB_START)
            {
                deleteSwadgePassData();
                sbd->erased = true;
            }
        }
    }
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c001);
    char buffer[48];
    snprintf(buffer, sizeof(buffer), "Create how many swadgepasses? %d", sbd->selection);
    drawText(getSysFont(), c555, buffer, 12, TFT_HEIGHT / 2);
    snprintf(buffer, sizeof(buffer), "Max Swadge should load: %d", MAX_NUM_SWADGE_PASSES);
    drawText(getSysFont(), c055, buffer, 12, TFT_HEIGHT / 2 - 32);
    int16_t xStart = 12, yStart = 12;
    drawTextWordWrapCentered(
        getSysFont(), c055,
        "Press arrow keys to change number of swadgepasses to create, 'A' to create, and 'B' to trim to the max "
        "swadge should load. Press 'Start' to clear NVS.",
        &xStart, &yStart, TFT_WIDTH - 12, TFT_HEIGHT);
    if (sbd->submitted)
    {
        snprintf(buffer, sizeof(buffer), "Made %d swadgepasses", sbd->lastRun);
        drawText(getSysFont(), c353, buffer, 12, TFT_HEIGHT / 2 + 32);
    }
    else if (sbd->trimmed)
    {
        snprintf(buffer, sizeof(buffer), "Trimmed to %d swadgepasses", MAX_NUM_SWADGE_PASSES);
        drawText(getSysFont(), c531, buffer, 12, TFT_HEIGHT / 2 + 32);
    }
    else if (sbd->erased)
    {
        drawText(getSysFont(), c500, "Deleted all swadgepasses", 12, TFT_HEIGHT / 2 + 32);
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

    // Talky Rocky
    packet->gossipStone.attendeeMisery = (esp_random() % 10000) - 5000;

    // Write out appropriate data
    // Data
    writeNamespaceNvsBlob(NS_SP, spd->key, (void*)&spd->data, sizeof(swadgePassNvs_t));
}

// Modified prune routine from swadgePass.c
static void deleteSwadgePassData(void)
{
    // Get the NVS keys
    list_t keyList = {0};
    getNvsKeys(NS_SP, &keyList);

    // For each key
    node_t* keyNode = keyList.first;
    while (keyNode)
    {
        // Get the key and increment the count
        const char* key = (const char*)keyNode->val;

        eraseNamespaceNvsKey(NS_SP, key);

        // Iterate keys
        keyNode = keyNode->next;
    }

    // Free keys
    while (keyList.first)
    {
        heap_caps_free(pop(&keyList));
    }
}

static inline void macToStr(const uint8_t* macAddr, char* outStr, size_t outStrLen)
{
    snprintf(outStr, outStrLen, "%02X%02X%02X%02X%02X%02X", macAddr[0], macAddr[1], macAddr[2], macAddr[3], macAddr[4],
             macAddr[5]);
}

static inline void saveTimeToPacket(swadgePassData_t* spd)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    spd->data.timeRecv = tv.tv_sec & 0xFFFFFFFF;
}
