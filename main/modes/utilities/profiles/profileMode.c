//==============================================================================
// Includes
//==============================================================================

#include "profileMode.h"
#include "profileModeData.h"

#include "mainMenu.h"
#include "portableDance.h"

//==============================================================================
// Defines
//==============================================================================

#define NO_IMG_SET -1

// Pixel positions
#define SCROLL_AMOUNT   40
#define X_PADDING       22
#define Y_BUFFER        8
#define Y_LINE_BUFFER   4
#define Y_OFFSET        30
#define MARQUEE_Y       4
#define DESC_BOX_MAX    96
#define DESC_BOX_BORDER 5

// Timers
#define INPUT_DELAY  5000000
#define SCROLL_DELAY (1000000 / 30) // Second / Pixels
#define END_DELAY    5000000

//==============================================================================
// Consts
//==============================================================================

const char pmModeName[] = "Repulse mode";

const char marquee[] = "PLAY SWADGE GAMES   - - -   PRESS MENU   - - -   DISCOVER YOURSELF   - - -";

static const profile_t profileList[] = {
    {
        .name      = "Jeremy Stintzcum",
        .username  = "Johnny Wycliffe",
        .modes     = {"Fairy Collection", "Gotta Go!", "Profiles"},
        .modeRoles = {"Primary Dev", "Dev, Artist", "Dev"},
        .hobbies   = {"Writing", "Cosplay", "Game Dev", "Cars"},
        .desc      = "The man with too many plans for swadge that are all just slightly too insane",
        .quote     = "'Two possibilities exist: either we are alone in the Universe or we are not. Both are equally "
                     "terrifying.' - Arthur C. Clark",
        .song      = "I Sat By the Ocean - Queens of the Stone Age",
        .sMedia    = "Insta: @condenseroverflow",
        .bgCol     = c121,
        .textHighlight = c433,
        .textCol       = c454,
        .img[0]        = J_STINTZCUM_PROFILE_1_WSG,
        .img[1]        = J_STINTZCUM_PROFILE_2_WSG,
        .img[2]        = J_STINTZCUM_PROFILE_3_WSG,
        .img[3]        = CALLIOPE_PROFILE_WSG,
    },
    {
        .name     = "James Albracht",
        .username = "DebrisHauler",
        .modes
        = {"Intro animation", "Tutorial pong", "Talky Rocky", "Light Dances", "Jukebox", "Fairy Collection Mode"},
        .modeRoles     = {"Dev", "Dev, Artist", "Dev, Artist", "Dev", "Dev", "Artist"},
        .hobbies       = {"Violin", "Game dev", "Running", "VR"},
        .desc          = "Orchestra and Swadge lyfe",
        .quote         = "'But it is one thing to read about dragons and another to meet them.' - Ursula K. Le Guin",
        .song          = "On Green Dolphin Street - Turtle Island String Quartet",
        .sMedia        = "BSKY: @DebrisHauler.itch.io",
        .bgCol         = c112,
        .textCol       = c355,
        .textHighlight = c555,
        .img[0]        = JAMES_PROFILE_1_WSG,
        .img[1]        = JAMES_PROFILE_3_WSG,
        .img[2]        = JAMES_PROFILE_2_WSG,
        .img[3]        = NO_IMG_SET,
    },
    {
        .name          = "Emily A.",
        .username      = "TheLegendOfEmily",
        .modes         = {"Hey, Listen", "PCB Dev", "Secret Charity", "Fairy Collection"},
        .modeRoles     = {"Dev", "Dept. Head", "Dev, Artist", "Artist"},
        .hobbies       = {"Ice Hockey", "Cosplay", "Motorcycles"},
        .desc          = "THE John MAGFest!",
        .quote         = "'The most important words a man can say are, 'I will do better'.' - Dalinar Kholin",
        .song          = "Hypnosis - Sleep Token",
        .sMedia        = "@TheLegendOfEmily",
        .bgCol         = c525,
        .textCol       = c313,
        .textHighlight = c202,
        .img[0]        = EMILY_PROFILE_1_WSG,
        .img[1]        = EMILY_PROFILE_2_WSG,
        .img[2]        = EMILY_PROFILE_3_WSG,
        .img[3]        = EMILY_PET_WSG,
    },
    {
        .name          = "Joe Newman",
        .username      = "Newmajoe",
        .modes         = {"Tomi's Quest", "Talky Rocky", "Tutorial"},
        .modeRoles     = {"Sound Design", "Sound Design", "Sound Design"},
        .hobbies       = {},
        .desc          = "Go see Joe play with the Goronsemble, Powerglove Orchestra, Neostalgics and Carington Swing!",
        .quote         = NULL,
        .song          = NULL,
        .sMedia        = NULL,
        .bgCol         = c111,
        .textCol       = c444,
        .textHighlight = c540,
        .img[0]        = NEWMAJOE_1_WSG,
        .img[1]        = NO_IMG_SET,
        .img[2]        = NEWMAJOE_2_WSG,
        .img[3]        = NO_IMG_SET,
    },
    {
        .name          = "Alex Podgorski",
        .username      = "M_Gargantua",
        .modes         = {"Swadge Electronics"},
        .modeRoles     = {"Hardware"},
        .hobbies       = {"Electronics", "DIY", "Snowboarding"},
        .desc          = "All the games I play resemble spreadsheets. Says a lot about me.",
        .quote         = "'Freedom is a pure idea. It occurs spontaneously and without instruction.' - Nemik",
        .song          = "Hold Your Color bi-polar Mix - Pendulum",
        .sMedia        = "@M_Gargantua",
        .bgCol         = c344,
        .textCol       = c410,
        .textHighlight = c300,
        .img[0]        = ALEX_P_1_WSG,
        .img[1]        = ALEX_P_2_WSG,
        .img[2]        = ALEX_P_3_WSG,
        .img[3]        = ALEX_P_PET_WSG,
    },
    {
        .name          = "Jarett Millard",
        .username      = "Evening Newbs",
        .modes         = {"Main Menu", "Ftheremin", "TQ-DeeJay Tree"},
        .modeRoles     = {"Dev, Artist", "Dev, Artist", "Dev, Artist"},
        .hobbies       = {"Cosplay", "Video Games", "Secret Third Thing", "Beer"},
        .desc          = NULL,
        .quote         = "'I like turtles' - Johnathan",
        .song          = NULL,
        .sMedia        = "https://teeth.trading",
        .bgCol         = c232,
        .textCol       = c111,
        .textHighlight = c011,
        .img[0]        = JARETT_PROFILE_1_WSG,
        .img[1]        = JARETT_PROFILE_2_WSG,
        .img[2]        = JARETT_PROFILE_3_WSG,
        .img[3]        = JARETT_PROFILE_PET_WSG,
    },
    {
        .name          = "Nick Harman",
        .username      = NULL,
        .modes         = {"Hardware & Firmware"},
        .modeRoles     = {"Dev"},
        .hobbies       = {},
        .desc          = "Overworked Hardware Minion",
        .quote         = NULL,
        .song          = NULL,
        .sMedia        = NULL,
        .bgCol         = c531,
        .textCol       = c153,
        .textHighlight = c315,
        .img[0]        = NICK_HPROFILE_WSG,
        .img[1]        = NO_IMG_SET,
        .img[2]        = NO_IMG_SET,
        .img[3]        = NO_IMG_SET,
    },
};

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    // Data
    wsg_t imgs[PM_NUM_IMAGES * ARRAY_SIZE(profileList)];

    // State
    int selection;
    int scroll;
    int marqueeStep;
    int32_t timer;

    // Auto Scroll
    int64_t timeSinceInput;
    int64_t scrollTimer;
    int64_t timeSinceEnd;

    // LEDs
    portableDance_t* portableDances;
} pmData_t;

//==============================================================================
// Static Functions
//==============================================================================

static void pmEnterMode(void);
static void pmExitMode(void);
static void pmMainLoop(int64_t elapsedUs);

//==============================================================================
// Variables
//==============================================================================

swadgeMode_t profileMode = {
    .modeName          = pmModeName,
    .wifiMode          = NO_WIFI,
    .overrideUsb       = false,
    .usesAccelerometer = false,
    .usesThermometer   = false,
    .fnEnterMode       = pmEnterMode,
    .fnExitMode        = pmExitMode,
    .fnMainLoop        = pmMainLoop,
};

pmData_t* pmd;

//==============================================================================
// Functions
//==============================================================================

static void pmEnterMode(void)
{
    pmd = (pmData_t*)heap_caps_calloc(1, sizeof(pmData_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(profileList); idx++)
    {
        for (int i = 0; i < PM_NUM_IMAGES; i++)
        {
            if (profileList[idx].img[i] != NO_IMG_SET)
            {
                loadWsg(profileList[idx].img[i], &pmd->imgs[idx * PM_NUM_IMAGES + i], true);
            }
        }
    }
    pmd->portableDances = initPortableDance(NULL);
}

static void pmExitMode(void)
{
    freePortableDance(pmd->portableDances);
    for (int idx = 0; idx < ARRAY_SIZE(profileList); idx++)
    {
        freeWsg(&pmd->imgs[idx * PM_NUM_IMAGES]);
        freeWsg(&pmd->imgs[idx * PM_NUM_IMAGES + 1]);
        freeWsg(&pmd->imgs[idx * PM_NUM_IMAGES + 2]);
    }
    heap_caps_free(pmd);
}

static void pmMainLoop(int64_t elapsedUs)
{
    // Wallpaper over
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, profileList[pmd->selection].bgCol);
    int height = Y_OFFSET - pmd->scroll;
    char buffer[128];

    // Name
    if (profileList[pmd->selection].name != NULL)
    {
        snprintf(buffer, sizeof(buffer), "Name: %s", profileList[pmd->selection].name);
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, buffer, X_PADDING, height);
        height += getSysFont()->height + Y_BUFFER;
    }

    // Username
    if (profileList[pmd->selection].username != NULL)
    {
        snprintf(buffer, sizeof(buffer), "Username: %s", profileList[pmd->selection].username);
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, buffer, X_PADDING, height);
        height += getSysFont()->height + Y_BUFFER;
    }

    // Pictures
    for (int i = 0; i < PM_NUM_IMAGES - 1; i++)
    {
        if (profileList[pmd->selection].img[i] != NO_IMG_SET)
        {
            drawWsgSimple(&pmd->imgs[pmd->selection * PM_NUM_IMAGES + i],
                          X_PADDING + i * (X_PADDING + pmd->imgs[pmd->selection * PM_NUM_IMAGES + i].w), height);
        }
    }
    height += pmd->imgs[pmd->selection * PM_NUM_IMAGES].h + Y_BUFFER;

    // Description
    int16_t xStart = X_PADDING, yStart = height, yEnd = height + DESC_BOX_MAX;
    if (profileList[pmd->selection].desc != NULL)
    {
        drawTextWordWrap(getSysFont(), profileList[pmd->selection].textCol, profileList[pmd->selection].desc, &xStart,
                         &yStart, TFT_WIDTH - X_PADDING, yEnd);
        drawRect(X_PADDING - DESC_BOX_BORDER, height - DESC_BOX_BORDER, TFT_WIDTH - (X_PADDING - DESC_BOX_BORDER),
                 yStart + DESC_BOX_BORDER + getSysFont()->height, profileList[pmd->selection].textCol);
        height = yStart + getSysFont()->height + Y_BUFFER;
    }
    height += Y_BUFFER;

    // Work performed
    drawText(getSysFont(), profileList[pmd->selection].textHighlight, "Worked on:", X_PADDING, height);
    height += getSysFont()->height + Y_LINE_BUFFER;
    for (int i = 0; i < PM_NUM_MODES; i++)
    {
        if (profileList[pmd->selection].modes[i] == NULL)
        {
            continue;
        }
        snprintf(buffer, sizeof(buffer), "%s, %s", profileList[pmd->selection].modes[i],
                 profileList[pmd->selection].modeRoles[i]);
        drawText(getSysFont(), profileList[pmd->selection].textCol, buffer, X_PADDING, height);
        height += getSysFont()->height + Y_LINE_BUFFER;
    }
    height += Y_LINE_BUFFER;

    // Hobbies
    if (profileList[pmd->selection].hobbies[0] != NULL)
    {
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, "Hobbies:", X_PADDING, height);
        height += getSysFont()->height + Y_LINE_BUFFER;
        for (int i = 0; i < PM_NUM_HOBBIES; i++)
        {
            if (profileList[pmd->selection].hobbies[i] == NULL)
            {
                if (i % 2 == 1)
                {
                    height += getSysFont()->height + Y_LINE_BUFFER;
                }
                continue;
            }
            snprintf(buffer, sizeof(buffer), "- %s -", profileList[pmd->selection].hobbies[i]);
            int x = X_PADDING;
            if (i % 2 == 1)
            {
                x = TFT_WIDTH - (X_PADDING + textWidth(getSysFont(), buffer));
            }
            drawText(getSysFont(), profileList[pmd->selection].textCol, buffer, x, height);
            if (i % 2 == 1)
            {
                height += getSysFont()->height + Y_LINE_BUFFER;
            }
        }
        height += Y_LINE_BUFFER;
    }

    // Quote
    if (profileList[pmd->selection].quote != NULL)
    {
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, "Favorite Quote:", X_PADDING, height);
        height += getSysFont()->height + Y_LINE_BUFFER;
        xStart = X_PADDING, yStart = height, yEnd = height + DESC_BOX_MAX;
        drawTextWordWrap(getSysFont(), profileList[pmd->selection].textCol, profileList[pmd->selection].quote, &xStart,
                         &yStart, TFT_WIDTH - X_PADDING, yEnd);
        height = yStart + getSysFont()->height + Y_BUFFER;
    }

    // Favorite song
    if (profileList[pmd->selection].song != NULL)
    {
        snprintf(buffer, sizeof(buffer), "Favorite song:");
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, buffer, X_PADDING, height);
        height += getSysFont()->height + Y_BUFFER;
        xStart = X_PADDING, yStart = height, yEnd = height + DESC_BOX_MAX;
        drawTextWordWrap(getSysFont(), profileList[pmd->selection].textCol, profileList[pmd->selection].song, &xStart,
                         &yStart, TFT_WIDTH - X_PADDING, yEnd);
        height = yStart + getSysFont()->height + Y_BUFFER;
    }

    // Social media
    if (profileList[pmd->selection].sMedia != NULL)
    {
        drawText(getSysFont(), profileList[pmd->selection].textHighlight, profileList[pmd->selection].sMedia, X_PADDING,
                 height);
        height += getSysFont()->height + Y_BUFFER;
    }

    // Draw pet
    if (profileList[pmd->selection].img[PM_NUM_IMAGES - 1] != NO_IMG_SET)
    {
        drawWsgSimple(&pmd->imgs[pmd->selection * PM_NUM_IMAGES + PM_NUM_IMAGES - 1],
                      (TFT_WIDTH - pmd->imgs[pmd->selection * PM_NUM_IMAGES + PM_NUM_IMAGES - 1].w) / 2, height);
    }

    // Final buffer off the bottom
    height += pmd->imgs[pmd->selection * PM_NUM_IMAGES + 3].h + Y_BUFFER * 2;

    // Marquee
    drawRectFilled(0, 0, TFT_WIDTH, getSysFont()->height + 2 * MARQUEE_Y, profileList[pmd->selection].bgCol);
    pmd->timer += elapsedUs;
    drawTextMarquee(getSysFont(), c000, marquee, -1, MARQUEE_Y - 1, TFT_WIDTH - 1, &pmd->timer);
    drawTextMarquee(getSysFont(), c555, marquee, 0, MARQUEE_Y, TFT_WIDTH, &pmd->timer);

    int maxHeight = height + pmd->scroll;

    // Buttons
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            pmd->timeSinceInput = 0;
            if (evt.button & PB_LEFT)
            {
                pmd->selection--;
                if (pmd->selection < 0)
                {
                    pmd->selection = ARRAY_SIZE(profileList) - 1;
                }
                pmd->scroll = 0;
            }
            else if (evt.button & PB_RIGHT)
            {
                pmd->selection++;
                if (pmd->selection >= ARRAY_SIZE(profileList))
                {
                    pmd->selection = 0;
                }
                pmd->scroll = 0;
            }
            else if (evt.button & PB_UP)
            {
                pmd->scroll -= SCROLL_AMOUNT;
                if (pmd->scroll < 0)
                {
                    pmd->scroll = 0;
                }
            }
            else if (evt.button & PB_DOWN)
            {
                if (maxHeight > TFT_HEIGHT)
                {
                    if (height - SCROLL_AMOUNT <= TFT_HEIGHT)
                    {
                        pmd->scroll += height - TFT_HEIGHT;
                    }
                    else
                    {
                        pmd->scroll += SCROLL_AMOUNT;
                    }
                }
            }
            else if (evt.button & PB_START || evt.button & PB_B || evt.button & PB_SELECT)
            {
                switchToSwadgeMode(&mainMenuMode);
            }
        }
    }

    // Auto Scroll
    if (pmd->timeSinceInput >= INPUT_DELAY)
    {
        if (height < TFT_HEIGHT)
        {
            if (pmd->timeSinceEnd >= END_DELAY)
            {
                pmd->selection++;
                pmd->selection %= ARRAY_SIZE(profileList);
                pmd->timeSinceInput = 0;
                pmd->timeSinceEnd   = 0;
                pmd->scrollTimer    = 0;
                pmd->scroll         = 0;
                portableDanceNext(pmd->portableDances);
            }
            else
            {
                pmd->timeSinceEnd += elapsedUs;
            }
        }
        else
        {
            RUN_TIMER_EVERY(pmd->scrollTimer, SCROLL_DELAY, elapsedUs, pmd->scroll++;);
        }
    }
    else
    {
        pmd->timeSinceInput += elapsedUs;
    }
}
