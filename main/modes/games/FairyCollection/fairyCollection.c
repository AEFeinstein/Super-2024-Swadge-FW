//==============================================================================
// Includes
//==============================================================================

#include "fairyCollection.h"

#include "fairyCollectionData.h"
#include "fairyCreation.h"
#include "fairyDisplay.h"
#include "fairyDraw.h"

#include "menu.h"
#include "mainMenu.h"

#include <sys/time.h>
#include <time.h>

//==============================================================================
// Consts
//==============================================================================

const char fcModeName[]        = "Fairy Collection";
const char fcTrophyNamespace[] = "fcTrophies";

static const char* const fcMenuText[] = {
    "Create-a-fairy",
    "Collection",
    "Background: ",
    "Main Menu",
};
static const char* const fcBGOptions[] = {
    "Greenhouse",
    "Forest",
    "Bookcase",
    "Lab",
};
static const int32_t fcBGOptionVals[] = {
    FC_BG_GREENHOUSE,
    FC_BG_FOREST,
    FC_BG_BOOKSHELF,
    FC_BG_LAB,
};
const settingParam_t opts = {
    .min = 0,
    .max = ARRAY_SIZE(fcBGOptionVals),
    .def = 0,
    .key = "fc-bg-key",
};

const trophyData_t fcTrophies[] = {
    {
        .title       = "Do they need air holes?",
        .description = "Create your fairy",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "Welcome to MAGFest",
        .description = "Meet someone who's attending for the first time",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "You've been here how long?",
        .description = "Meet someone who's attended for 15+ years",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = 1,
    },
    {
        .title       = "Rainbow of people",
        .description = "Meet one of each type of attendee",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_CHECKLIST,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 0xFFFF, // 16 options
    },
    {
        .title       = "Full page",
        .description = "Meet 20 fairies",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 20,
    },
    {
        .title       = "Full book",
        .description = "Meet 60 fairies",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 60,
    },
    {
        .title       = "A lot of fairies",
        .description = "Meet 100 fairies",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = 100,
    },
    {
        .title       = "Like, most of the fairies",
        .description = "Meet 1000 fairies",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_ADDITIVE,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 1000,
    },
    {
        .title       = "A new coat of paint",
        .description = "Meet someone more than once",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "Red Team's Score",
        .description = "Shred the Competition",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_PROGRESS,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 15000,
    },
    {
        .title       = "Blue Team's Score",
        .description = "Rhythm Rules",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_PROGRESS,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 15000,
    },
    {
        .title       = "Yellow Team's Score",
        .description = "Number One, as Expected",
        .image       = NO_IMAGE_SET, // FIXME: Replace art
        .type        = TROPHY_TYPE_PROGRESS,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 15000,
    },
};

const trophySettings_t fcTrophySettings = {
    .drawFromBottom   = false,
    .staticDurationUs = DRAW_STATIC_US * 4,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = fcTrophyNamespace,
};

const trophyDataList_t fcTrophyData = {
    .length   = ARRAY_SIZE(fcTrophies),
    .list     = fcTrophies,
    .settings = &fcTrophySettings,
};

//==============================================================================
// Enum
//==============================================================================

typedef enum
{
    FC_MENU,
    FC_SP,
    FC_CREATOR,
} fcState_t;

typedef enum
{
    FC_TR_CREATE,
    FC_TR_FIRST_TIME,
    FC_TR_FIFTEEN_PLUS,
    FC_TR_ONE_OF_EACH,
    FC_TR_20,
    FC_TR_60,
    FC_TR_100,
    FC_TR_1000,
    FC_TR_SAME,
    FC_TR_RED,
    FC_TR_BLUE,
    FC_TR_YELLOW,
} fcTrEnum_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    // Resources
    font_t font;
    font_t halfFont;
    font_t* smallFont;
    midiFile_t bgmDay;
    midiFile_t bgmNight;

    // Data
    savedProfile_t sp;
    savedProfile_t sps[FC_MAX_NUM_FAIRIES];

    // Menu
    menu_t* menu;
    menuZorldoRenderer_t* zr;
    int32_t background;

    // State
    fcState_t state;
    fcCreationData_t* fcdd;
    fcspField_t* fcspf;
    bool night;

    // LEDs
    led_t leds[CONFIG_NUM_LEDS];
    int64_t decayTimer;
    int64_t spawnTimer;
} fairyCollectionData_t;

//==============================================================================
// Functions declarations
//==============================================================================

static void fcEnterMode(void);
static void fcExitMode(void);
static void fcMainLoop(int64_t elapsedUs);

// Swadgepass
static void fcAddToSwadgePassPacket(struct swadgePassPacket* packet);
static void loadUserFairy(void);
static void loadFromSwadgePass(void);
static bool fcMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu);
static void convertMACToInt(char* mac, uint8_t* i);
static void updateCurrIdx(int* currIdx);

// LEDs
static void updateLEDs(int64_t elapsedUs);

//==============================================================================
// Variables
//==============================================================================

swadgeMode_t fairyCollectionMode = {
    .modeName                = fcModeName,
    .wifiMode                = NO_WIFI,
    .overrideUsb             = false,
    .usesAccelerometer       = false,
    .usesThermometer         = false,
    .fnEnterMode             = fcEnterMode,
    .fnExitMode              = fcExitMode,
    .fnMainLoop              = fcMainLoop,
    .overrideSelectBtn       = false,
    .fnAddToSwadgePassPacket = &fcAddToSwadgePassPacket,
    .trophyData              = &fcTrophyData,
};

fairyCollectionData_t* fcd;

//==============================================================================
// Functions
//==============================================================================

static void fcEnterMode(void)
{
    fcd        = (fairyCollectionData_t*)heap_caps_calloc(1, sizeof(fairyCollectionData_t), MALLOC_CAP_8BIT);
    fcd->fcdd  = (fcCreationData_t*)heap_caps_calloc(1, sizeof(fcCreationData_t), MALLOC_CAP_8BIT);
    fcd->fcspf = (fcspField_t*)heap_caps_calloc(1, sizeof(fcspField_t), MALLOC_CAP_8BIT);
    loadFont(PIX_ROMANA_FONT, &fcd->font, true);
    loadFont(PIX_ROMANA_HALF_FONT, &fcd->halfFont, true);
    fcd->smallFont = getSysFont();
    loadUserFairy();
    loadFromSwadgePass();
    loadMidiFile(FREDWARD_2_MID, &fcd->bgmDay, true);
    loadMidiFile(NIGHTTIME_FREDWARD_MID, &fcd->bgmNight, true);
    readNamespaceNvs32(nvsStrs[FC_NAMESPACE], nvsStrs[FC_BG], &fcd->background);

    // Init menu
    fcd->menu = initMenu(fcModeName, fcMenuCb);
    addSingleItemToMenu(fcd->menu, fcMenuText[0]);
    addSingleItemToMenu(fcd->menu, fcMenuText[1]);
    addSettingsOptionsItemToMenu(fcd->menu, fcMenuText[2], fcBGOptions, fcBGOptionVals, ARRAY_SIZE(fcBGOptions), &opts,
                                 fcd->background);
    addSingleItemToMenu(fcd->menu, fcMenuText[3]);
    fcd->zr = initMenuZorldoRenderer(NULL, NULL);

    // Init team

    // Time
    struct timeval tv;
    gettimeofday(&tv, NULL);
    const time_t t  = tv.tv_sec;
    struct tm* time = gmtime(&t);
    if (time->tm_hour < 6 || time->tm_hour > 18)
    {
        fcd->night = true;
    }

    // Audio
    midiPlayer_t* p = globalMidiPlayerGet(MIDI_BGM);
    p->loop         = true;
    midiGmOn(p);
    if (fcd->night)
    {
        // Play night theme
        // FIXME: uncomment for final release: globalMidiPlayerPlaySong(&fcd->bgmNight, MIDI_BGM);
    }
    else
    {
        // Play day theme
        // FIXME: uncomment for final release:globalMidiPlayerPlaySong(&fcd->bgmDay, MIDI_BGM);
    }

    fcd->state = FC_MENU;
}

static void fcExitMode(void)
{
    switch (fcd->state)
    {
        case FC_SP:
        {
            fcDeInitSPField(fcd->fcspf);
            break;
        }
        case FC_CREATOR:
        {
            fcDeInitCreation(fcd->fcdd);
            break;
        }
        default:
        {
            break;
        }
    }
    globalMidiPlayerStop(false);
    unloadMidiFile(&fcd->bgmDay);
    unloadMidiFile(&fcd->bgmNight);
    deinitMenuZorldoRenderer(fcd->zr);
    deinitMenu(fcd->menu);
    freeFont(&fcd->halfFont);
    freeFont(&fcd->font);
    heap_caps_free(fcd->fcspf);
    heap_caps_free(fcd->fcdd);
    heap_caps_free(fcd);
}

static void fcMainLoop(int64_t elapsedUs)
{
    switch (fcd->state)
    {
        case FC_MENU:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                fcd->menu = menuButton(fcd->menu, evt);
            }
            drawMenuZorldo(fcd->menu, fcd->zr, elapsedUs);
            break;
        }
        case FC_SP:
        {
            fcDrawSPField(fcd->fcspf, &fcd->font, &fcd->halfFont, fcd->smallFont, elapsedUs);
            if (fcRunSPField(fcd->fcspf))
            {
                if (fcd->fcspf->update)
                {
                    // Only save to NVS if update needed (Exclusively favorites)
                    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_SAVED], fcd->sps, sizeof(fcd->sps));
                }
                fcDeInitSPField(fcd->fcspf);
                fcd->state = FC_MENU;
            }
            break;
        }
        case FC_CREATOR:
        {
            fcDrawCreation(fcd->fcdd, fcd->smallFont, elapsedUs);
            if (fcRunCreation(fcd->fcdd))
            {
                if (fcd->fcdd->df.fsp->pCard.initialized)
                {
                    trophyUpdate(&fcTrophies[FC_TR_CREATE], 1, true);
                }
                fcDeInitCreation(fcd->fcdd);
                fcd->state = FC_MENU;
            }
            break;
        }
        default:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                // Allows backing out
            }
            break;
        }
    }
    updateLEDs(elapsedUs);
}

static void fcAddToSwadgePassPacket(struct swadgePassPacket* packet)
{
    // Load from NVS
    savedProfile_t fsp = {0};
    size_t fspSize     = sizeof(savedProfile_t);
    if (readNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], &fsp, &fspSize))
    {
        // Uninitialized
        fsp.pCard.initialized = true;
    }
    packet->fairyCol.fairy = fsp.fairy;
    packet->fairyCol.card  = fsp.pCard;
}

static void loadUserFairy(void)
{
    size_t size = sizeof(savedProfile_t);
    if (readNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], &fcd->sp, &size))
    {
        writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], &fcd->sp, size);
    }
}

static void loadFromSwadgePass(void)
{
    // Load SPP data into array
    switchToSpeaker();
    dacStop();
    int32_t currIdx = 0;
    readNamespaceNvs32(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_NEXT_IDX], &currIdx);
    size_t size = sizeof(fcd->sps);
    readNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_SAVED], &fcd->sps, &size);
    // Trophies
    int currFairies = trophyGetSavedValue(&fcTrophies[FC_TR_1000]);
    // Nodes
    list_t spList = {0};
    getSwadgePasses(&spList, &fairyCollectionMode, true);
    node_t* spNode = spList.first;
    while (spNode)
    {
        uint8_t i[3]           = {0};
        bool alreadyExists     = false;
        bool fav               = false;
        swadgePassData_t* spd  = (swadgePassData_t*)spNode->val;
        savedProfile_t* sfp    = &fcd->sps[currIdx];
        swadgePassPacket_t spp = spd->data.packet;
        // Convert MAC
        convertMACToInt(spd->key, i);
        for (int idx = 0; idx < FC_MAX_NUM_FAIRIES; idx++)
        {
            if (0 == memcmp(i, fcd->sps[idx].mac, 3 * sizeof(int8_t)))
            {
                alreadyExists = true;
                sfp           = &fcd->sps[idx];
                if (sfp->pCard.favorite)
                {
                    fav = true;
                    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_SAVED], fcd->sps, sizeof(fcd->sps));
                }
                trophyUpdate(&fcTrophies[FC_TR_SAME], 1, true);
                break;
            }
        }
        if (!isPacketUsedByMode(spd, &fairyCollectionMode))
        {
            memcpy(&sfp->fairy, &spp.fairyCol.fairy, sizeof(fairy_t));
            memcpy(&sfp->pCard, &spp.fairyCol.card, sizeof(profileCard_t));
            memcpy(&sfp->packedName, &spp.username, sizeof(int32_t));
            memcpy(&sfp->timeOfPacket, &spd->data.timeRecv, sizeof(int32_t));
            memcpy(&sfp->totalScore, &spp.totalScore, sizeof(uint16_t));
            memcpy(&sfp->pt, &spp.packedTrophy, sizeof(packedTrophy_t));
            memcpy(&sfp->mac, i, 3 * sizeof(uint8_t));
            if (!alreadyExists)
            {
                sfp->timesSeen = 1;
            }
            else
            {
                if (sfp->timesSeen != 255)
                {
                    sfp->timesSeen++;
                }
            }
            sfp->pCard.favorite = fav;

            // Update trophies
            currFairies++;
            trophyUpdateMilestone(&fcTrophies[FC_TR_20], currFairies, 100);
            trophyUpdateMilestone(&fcTrophies[FC_TR_60], currFairies, 100);
            trophyUpdateMilestone(&fcTrophies[FC_TR_100], currFairies, 25);
            trophyUpdateMilestone(&fcTrophies[FC_TR_1000], currFairies, 25);
            if (sfp->pCard.years == 0)
            {
                trophyUpdate(&fcTrophies[FC_TR_FIRST_TIME], 1, true);
            }
            else if (sfp->pCard.years == 15)
            {
                trophyUpdate(&fcTrophies[FC_TR_FIFTEEN_PLUS], 1, true);
            }
            trophySetChecklistTask(&fcTrophies[FC_TR_ONE_OF_EACH], sfp->pCard.attendeeType, true, true);

            // Get team vals and then update
            fcTrEnum_t team;
            switch (sfp->pCard.team)
            {
                case FC_RED:
                {
                    team = FC_TR_RED;
                    break;
                }
                case FC_BLUE:
                {
                    team = FC_TR_BLUE;
                    break;
                }
                case FC_YELLOW:
                {
                    team = FC_TR_YELLOW;
                    break;
                }
                default:
                {
                    team = 0;
                }
            }
            if (team != 0)
            {
                trophyUpdateMilestone(&fcTrophies[team], trophyGetSavedValue(&fcTrophies[team]) + sfp->totalScore, 25);
            }

            // Clean up
            setPacketUsedByMode(spd, &fairyCollectionMode, true);
            if (!alreadyExists)
            {
                updateCurrIdx(&currIdx);
            }
        }
        spNode = spNode->next;
    }
    dacStart();
    // Save to NVS
    writeNamespaceNvs32(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_NEXT_IDX], currIdx);
    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_SPP_SAVED], fcd->sps, sizeof(fcd->sps));
}

static bool fcMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu)
{
    if (selected)
    {
        if (label == fcMenuText[0])
        {
            fcInitCreation(fcd->fcdd, &fcd->sp);
            fcd->state = FC_CREATOR;
        }
        else if (label == fcMenuText[1])
        {
            // Load proper backgrounds
            fcInitSPField(fcd->fcspf, fcd->sps, settingVal, fcd->night);
            fcd->state = FC_SP;
        }
        else if (label == fcMenuText[3])
        {
            // Load proper backgrounds
            switchToSwadgeMode(&mainMenuMode);
        }
    }
    if (label == fcMenuText[2])
    {
        fcd->background = settingVal;
        writeNamespaceNvs32(nvsStrs[FC_NAMESPACE], nvsStrs[FC_BG], fcd->background);
    }
    return false;
}

static void convertMACToInt(char* mac, uint8_t* i)
{
    for (int idx = 0; idx < 3; idx++)
    {
        char c[3] = {0};
        strncpy(c, &mac[6 + idx * 2], 2);
        i[idx] = strtol(c, NULL, 16);
        // NOTE: If this crashes here, see if it's a specific MAC Address
    }
}

static void updateLEDs(int64_t elapsedUs)
{
    switch (fcd->state)
    {
        case FC_MENU:
        {
            // Let menu handle it
            return;
        }
        case FC_SP:
        {
            for (int idx = 0; idx < 6; idx++)
            {
                if (fcd->fcspf->drawCard)
                {
                    if (fcd->fcspf->f[fcd->fcspf->fairyIndex].fsp == NULL)
                    {
                        continue;
                    }
                    switch (fcd->fcspf->f[fcd->fcspf->fairyIndex].fsp->pCard.team)
                    {
                        case FC_RED:
                        {
                            fcd->leds[idx].r = 128;
                            fcd->leds[idx].g = 0;
                            fcd->leds[idx].b = 0;
                            break;
                        }
                        case FC_BLUE:
                        {
                            fcd->leds[idx].r = 0;
                            fcd->leds[idx].g = 0;
                            fcd->leds[idx].b = 128;
                            break;
                        }
                        case FC_YELLOW:
                        {
                            fcd->leds[idx].r = 128;
                            fcd->leds[idx].g = 128;
                            fcd->leds[idx].b = 0;
                            break;
                        }
                        case FC_UNSET:
                        {
                            // DEBUG: Should never be used
                            fcd->leds[idx].r = 128;
                            fcd->leds[idx].g = 0;
                            fcd->leds[idx].b = 128;
                            break;
                        }
                    }
                }
                else
                {
                    switch (fcd->background)
                    {
                        case FC_BG_GREENHOUSE:
                        {
                            fcd->leds[idx].r = 64;
                            fcd->leds[idx].g = 128;
                            fcd->leds[idx].b = 64;
                            break;
                        }
                        case FC_BG_FOREST:
                        {
                            fcd->leds[idx].r = 64;
                            fcd->leds[idx].g = 128;
                            fcd->leds[idx].b = 0;
                            break;
                        }
                        case FC_BG_BOOKSHELF:
                        {
                            /* if (!fcd->fcspf->flicker)
                            { // Flickers teh LEDs with the lanterns. Doesn't look that good in my opinion
                                fcd->leds[idx].r = 96;
                                fcd->leds[idx].g = 96;
                                fcd->leds[idx].b = 0;
                            }
                            else
                            { */
                            fcd->leds[idx].r = 128;
                            fcd->leds[idx].g = 128;
                            fcd->leds[idx].b = 0;
                            //}
                            break;
                        }
                        case FC_BG_LAB:
                        {
                            fcd->leds[idx].r = 0;
                            fcd->leds[idx].g = 64;
                            fcd->leds[idx].b = 128;
                            break;
                        }
                    }
                }
            }
            break;
        }
        case FC_CREATOR:
        {
            for (int idx = 0; idx < 6; idx++)
            {
                switch (fcd->fcdd->df.fsp->pCard.team)
                {
                    case FC_RED:
                    {
                        fcd->leds[idx].r = 128;
                        fcd->leds[idx].g = 0;
                        fcd->leds[idx].b = 0;
                        break;
                    }
                    case FC_BLUE:
                    {
                        fcd->leds[idx].r = 0;
                        fcd->leds[idx].g = 0;
                        fcd->leds[idx].b = 128;
                        break;
                    }
                    case FC_YELLOW:
                    {
                        fcd->leds[idx].r = 128;
                        fcd->leds[idx].g = 128;
                        fcd->leds[idx].b = 0;
                        break;
                    }
                    case FC_UNSET:
                    {
                        // NOTE: Should never be used
                        fcd->leds[idx].r = 128;
                        fcd->leds[idx].b = 0;
                        fcd->leds[idx].b = 128;
                        break;
                    }
                }
            }
            break;
        }
    }

    // Outer LEDs
    RUN_TIMER_EVERY(
        fcd->decayTimer, 33000, elapsedUs, for (int i = 6; i < CONFIG_NUM_LEDS; i++) {
            if (fcd->leds[i].b > 2)
            {
                fcd->leds[i].b -= 2;
                fcd->leds[i].g -= 2;
            }
            else if (fcd->leds[i].b > 0)
            {
                fcd->leds[i].b = 0;
                fcd->leds[i].g = 0;
            }
        });

    RUN_TIMER_EVERY(fcd->spawnTimer, 1500000, elapsedUs, int idx = 6 + esp_random() % (CONFIG_NUM_LEDS - 6);
                    fcd->leds[idx].b = 240; fcd->leds[idx].g = 240;);

    setLeds(fcd->leds, CONFIG_NUM_LEDS);
}

static void updateCurrIdx(int* currIdx)
{
    int mod = *currIdx;
    if (mod >= FC_MAX_NUM_FAIRIES)
    {
        mod = 0;
    }
    int seenCount[FC_MAX_NUM_FAIRIES] = {0};
    int highest                       = 0;
    for (int idx = 0; idx < FC_MAX_NUM_FAIRIES; idx++)
    {
        if (fcd->sps[idx].pCard.initialized)
        {
            seenCount[idx] = fcd->sps[idx].timesSeen;
            if (fcd->sps->pCard.favorite)
            {
                seenCount[idx] += 255; // Favorites are the last to go
            }
            if (highest < seenCount[idx])
            {
                highest = seenCount[idx];
            }
        }
    }
    bool set = false;
    int min  = 0;
    mod++;
    while (!set)
    {
        for (int idx = 0; idx < FC_MAX_NUM_FAIRIES; idx++)
        {
            int translated = mod + idx;
            translated %= FC_MAX_NUM_FAIRIES;
            if (min == highest)
            {
                mod = translated;
                set = true;
                break;
            }
            else if (seenCount[translated] == min)
            {
                mod = translated;
                set = true;
                break;
            }
        }
        min++;
    }
    *currIdx = mod;
}