//==============================================================================
// Includes
//==============================================================================

#include "ggDraw.h"

// Data
#include "ggWSGs.h"

// Functions
#include "ggLevel.h"
#include "ggScoring.h"

#include "nameList.h"

//==============================================================================
// Defines
//==============================================================================

// All
#define TITLE_TEXT_Y 42
#define BUFFER_X     12
#define FLOOR_HEIGHT 40

// Warning
#define CONTROL_LOCKOUT (GG_SECOND)
#define TEXT_START      64

// Splash
#define SPLASH_TEXT_BUFFER 2
#define SPLASH_TEXT_X      44
#define SPLASH_TEXT_Y      44
#define SPLASH_TEXT_Y_OFF  210
#define SPLASH_US          (GG_SECOND / 2)

// Menu
#define OPTION_SPACING 24
#define OPTION_BUFFER  80
#define OPTION_X       32
#define OPTION_GAP     36

// Rules
#define RULES_X_BORDER 32
#define RULES_TITLE_Y  18
#define RULES_DESC_Y   8

// Level
// Pick
#define PICK_TOP_Y 70
#define PICK_BOT_Y 150
// Ready
#define READY_Y_OFFSET   100
#define NUMBERS_Y_OFFSET 160
#define NUMBERS_SPACING  (TFT_WIDTH / 4)
// Pause
#define PAUSE_INSTRUCTIONS_Y 110
// UI
#define UI_STALL_X       12
#define UI_STALL_Y       44
#define UI_SPACING       4
#define UI_X_DIM         12
#define UI_BAR_PADDING_X 12
#define UI_BAR_PADDING_Y 28
#define UI_BAR_HEIGHT    10
#define UI_TIMER_X       64
#define UI_TIMER_Y       5
#define UI_ARROW_Y       60
// End screen
#define SCORE_X          32
#define SCORE_Y          80
#define END_INSTR_OFFSET 170

// Urinals
#define URINAL_SPACING      41
#define URINAL_7_SPACING    37
#define URINAL_ROW_WIDTH    259
#define URINAL_HEIGHT       132
#define SMALL_URINAL_OFFSET 15
// Dividers
#define DIVIDER_X_OFFSET   32
#define DIVIDER_TOP_OFFSET -24
#define DIVIDER_BOT_OFFSET 12
// NPCs
#define NPC_X_OFFSET       3
#define NPC_Y_OFFSET       (URINAL_HEIGHT - 100)
#define NPC_LEGS_OFFSET    8
#define NPC_PANTS_X_OFFSET 6
#define NPC_PANTS_X_LARGE  -3
#define NPC_PANTS_Y_HIKE   -12

//==============================================================================
// Const
//==============================================================================

static const char* titleText = "Press 'A' to start!";

static const char* const warningText[] = {
    "ATTENTION",
    "This game contains 'suggestive themes' and may not be suitable for all audiences. Press A to continue and "
    "any other button to back out.",
    "Suggestive themes is a stupid way to put 'this game shows butts.' Saturday morning cartoons shows butts. "
    "Everyone has one, this isn't going to cause someone to have some sort of awakening or turn your children into "
    "perverts, it's just some very low pixel count butts. Getting your underwear in a twist over this says more about "
    "you that you would probably like.",
};

static const char* const levelText[] = {
    "Ready?",
    "3",
    "2",
    "1",
    "Paused",
    "Press A to continue, B to quit",
    "Good choice!",
    "You used a stall.",
    "Press any button to advance to next round",
    "You pee'd yourself",
    "You used a broken toilet",
    "All the stalls were filled",
    "You gave up",
    "Press any button to go back to the menu",
};

static const char* const menuText[] = {
    "Play!", "Rules", "High Scores", "Options", "Activate Helper Mode: ", "Touch entry: ", "Quit", "Back",
    "On",    "Off",   "Timed",       "Casual",
};

static const char* const hydrateText[] = {
    "Remember to stay hydrated!",
    "Drink plenty of fluids!",
    "Human bodies are approximately 70% water",
    "Hydration helps with hangovers",
    "Alcohol dehydrates you, drink water",
    "Hyperhydrosis requires a lot of water. Drink more water, you'll be fine.",
    "All hail the kidneys",
    "Urine is only sterile until it leaves the body",
    "The color of urine is a direct correlation with how much your kidneys are filtering.",
    "Normal urine colors are clear, yellow, orange, blue or luminescent pink",
    "Adraxian urine is a lovely shade of blue",
    "Do not drink Adraxian urine",
    "Do not agree to drink anything the Adraxians give you",
    "If you consume Adraxian body fluids, flush out of system with water",
    "Water is 54-84% of the Adraxian's physical makeup depending on egg cycle",
    "Adraxians can disguise themselves as humans for weeks at a time.",
    "Adraxians live among humans as societal infiltration",
    "If you suspect someone of being Adraxian, call your local planetary immigration office",
    "Adraxians do not eat humans under normal circumstances",
    "The best defense is being hydrated. They prefer the taste of overworked kidneys.",
    "Drink loooooots of water.",
};

static const char* const rulesText[] = {
    "Rules",
    "Here is a compendium fo the rules of picking a urinal. Some of these will feel pretty intuitive.",
    "Controls",
    "A: Select Urinal\n\nB: Use a stall\n\nLeft/right: Pick a urinal\n\nLeft swipe pad can also be "
    "used\n\nStart/select: Pause "
    "game",
    "Mechanics",
    "There's more that goes into choosing a urinal than you might expect or think about when you use the little boy's "
    "room, but all the details are included in these rules.",
    "Timer/Need to Pee",
    "There's a timer at the top of the screen with a numeric readout above it. This is how long you can hold your "
    "bladder for. Let it build up too much and you'll pee yourself.",
    "Number of Urinals",
    "There's always at least three urinals, and up to seven. The number is random. The urinals on the ends are more "
    "desirable.",
    "People",
    "There's a wide variety of people. Stay away from them.",
    "Weird people",
    "You want to stay away from the weirder people even more.",
    "Major issues",
    "All of the following options result in a failure. You'll get pee everywhere or at least damage the sign.",
    "Minor issues",
    "All of the following options are not deal-breakers. Still, you'd rather a clean toilet.",
    "Dividers",
    "Dividers provide a bit of privacy unless they're missing. The one next to the door can go missing too.",
    "Puddles",
    "Puddles suck to stand in, and even next to. Avoid them if possible.",
    "Low Urinals",
    "The low toilets are an accessability toilet. Use it only when the other options are really bad.",
    "Autoflusher",
    "Some urinals include an autoflusher, and with how disgusting these things get, you're probably going to want to "
    "use that one over the others.",
    "Stalls",
    "Use a stall if you have no good options or the situation is too confusing. Press 'B' to use a stall. You fail if "
    "you don't have any uses left, however.",
    "Helper mode",
    "If you want to be shown the best and worst options after each level, activate helper mode. The best ones have a "
    "green check, "
    "worst ones have a red X.",
    "Casual mode",
    "Don't really need to go? Play without the timer looming over your head and spend your time picking the best "
    "option.\n\nScores are not tallied, and you can keep playing until you're done.",
    "Scoring",
    "There are four metrics tracked: Game count, accuracy, total score, and adjusted score.",
    "Game count",
    "Game count is straightforward. The highest level a player has completed. It doesn't count the final round which "
    "is inevitably a loss, and the score is not counted for that round.",
    "Accuracy",
    "Accuracy is how well the player's choices match the best option in any given situation. 100% means the player "
    "always picks the best option. Turn on helper mode if you find yourself confused with what is the best option.",
    "Total Score",
    "Total raw score, calculated as per-level accuracy subtract time taken. The longer you take, the less of your "
    "score you get to keep.",
    "Adjusted score",
    "Total score multiplied by the overall accuracy for a single overall number to compare the performance of a player "
    "vs others. \n\nAll four scores are sent through swadgepass, compare with your friends!",
    "Cheatsheet: Penalties",
    "People (Normal): 200/distance\nPeople (Weird): 300/distance\nPuddles (S/M/L): 50/100/150\nPuddles incur half "
    "penalties for standing next to them\nDivders (Half): 50\nDividers (Missing): 100\nMinor issues: 50 each\nMajor "
    "issue: Instant fail\nADA toilet: 200",
    "Cheatsheet: Bonuses",
    "\nAutoflusher: 10\nEnd urinal: 20",
};

static const char* const scoreTypeText[] = {
    "Max Level",
    "Best Accuracy",
    "Highest Score",
    "Highest Adjusted Score",
};

static const paletteColor_t skinColors[] = {
    c555, c333, c444, c023, c402, c233, c343,
};
static const paletteColor_t shirtColors[] = {
    c500, c050, c005, c440, c204, c404, c044,
};
static const paletteColor_t shirtAccentColors[] = {
    c400, c040, c004, c330, c103, c303, c033,
};
static const paletteColor_t pantsColors[] = {
    c024, c330, c222, c224, c503, c240, c031,
};
static const paletteColor_t pantsAccentColors[] = {
    c012, c220, c111, c113, c402, c130, c020,
};
static const paletteColor_t shoeColors[] = {
    c210,
    c000,
    c111,
    c300,
};

//==============================================================================
// Function Declarations
//==============================================================================

// Common

/**
 * @brief Draws the background
 *
 * @param ggd Game data
 */
static void drawBackground(ggData_t* ggd);

/**
 * @brief Draws all of urinals
 *
 * @param ggd Game data
 */
static void drawUrinalArray(ggData_t* ggd);

/**
 * @brief Get the star position fo the Urinal row
 *
 * @param ggd Game data
 * @return int Start pixel for the urinals based on spacing
 */
static int getUrinalRowStart(ggData_t* ggd);

/**
 * @brief Draws the urinal
 *
 * @param ggd Game data
 * @param u urinal to draw
 * @param x X position
 * @param y Y position
 */
static void drawUrinal(ggData_t* ggd, ggUrinal_t* u, int x, int y);

/**
 * @brief Draws an NPC
 *
 * @param ggd Game data
 * @param u associated urinal
 * @param x X position
 * @param y Y position
 */
static void drawNPC(ggData_t* ggd, ggUrinal_t* u, int x, int y);

/**
 * @brief Draws the title
 *
 * @param ggd Game data
 */
static void drawTitleText(ggData_t* ggd);

/**
 * @brief Draws the current scores
 *
 * @param ggd Game data
 * @param x X position
 * @param y Y Position
 */
static void drawScores(ggData_t* ggd, int x, int y);

/**
 * @brief Draws the UI layer
 *
 * @param ggd Game data
 * @param solution If the solution should be drawn
 */
static void drawUI(ggData_t* ggd, bool solution);

/**
 * @brief Draws the solution overlay
 *
 * @param ggd Game data
 */
static void drawSolution(ggData_t* ggd);

/**
 * @brief Draws the scoreboard
 *
 * @param ggd Game data
 * @param hs High score table
 * @param percent If the score needs to be modified into a percent
 */
static void drawHSTable(ggData_t* ggd, ggHSTable_t* hs, bool percent);

//==============================================================================
// Functions
//==============================================================================

// Initialization

void ggInitWarning(ggData_t* ggd)
{
    if (ggd->toggle)
    {
        ggd->timeLimit = 0;
    }
    else
    {
        ggd->timeLimit = CONTROL_LOCKOUT;
    }
}

void ggInitSplash(ggData_t* ggd)
{
    // Splash screen
    ggClearUrinals(ggd);
    ggd->timer                     = 0;
    ggd->numActive                 = 6;
    ggd->urinals[0].small          = 1;
    ggd->urinals[1].npc.active     = 1;
    ggd->urinals[1].npc.skinColor  = 4;
    ggd->urinals[1].npc.shirtColor = 2;
    ggd->urinals[1].npc.randOffset = 4;
    ggd->urinals[1].npc.pantsColor = 2;
    ggd->urinals[1].npc.randOffset = -3;
    ggd->urinals[2].divider        = GG_DIV_BOTTOM;
    ggd->urinals[4].puddle         = GG_PEE_MED;
    ggd->urinals[4].outOfOrder     = 1;
    ggd->urinals[5].npc.active     = 1;
    ggd->urinals[5].npc.skinColor  = 6;
    ggd->urinals[5].npc.shirtColor = 5;
    ggd->urinals[5].npc.pantsColor = 1;
    ggd->urinals[5].npc.pants      = GG_SHORTS;
}

// Single screens

void ggDrawWarning(ggData_t* ggd, int64_t elapsedUs)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);
    const char* displayText = warningText[GG_WARNING_MESSAGE];
    // Timer
    ggd->timer += elapsedUs;
    if (ggd->timer >= LONG_WAIT)
    {
        displayText = warningText[GG_WARNING_MANI];
    }
    else if (ggd->timer >= ggd->timeLimit)
    {
        ggd->toggle = true;
    }
    // Draw
    drawText(&ggd->titleFont, c500, warningText[GG_WARNING_TEXT],
             (TFT_WIDTH - textWidth(&ggd->titleFont, warningText[GG_WARNING_TEXT])) / 2, TITLE_TEXT_Y);

    int16_t xOff = BUFFER_X;
    int16_t yOff = TEXT_START;
    drawTextWordWrap(&ggd->descFont, c555, displayText, &xOff, &yOff, TFT_WIDTH - BUFFER_X, TFT_HEIGHT);
}

void ggDrawSplash(ggData_t* ggd, int64_t elapsedUs)
{
    drawBackground(ggd);
    drawUrinalArray(ggd);
    drawTitleText(ggd);
    ggd->timer += elapsedUs;
    if (ggd->timer >= SPLASH_US)
    {
        ggd->toggle = !ggd->toggle;
        ggd->timer  = 0;
    }
    if (!ggd->toggle)
    {
        int x = (TFT_WIDTH - textWidth(&ggd->titleFont, titleText)) / 2;
        drawText(&ggd->titleFont, c555, titleText, x, SPLASH_TEXT_Y_OFF);
        drawText(&ggd->titleFontOutline, c000, titleText, x, SPLASH_TEXT_Y_OFF);
    }
}

void ggDrawPick(ggData_t* ggd)
{
    drawBackground(ggd);
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_TIMED],
             (TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_TIMED])) / 2, PICK_TOP_Y);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_TIMED],
             (TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_TIMED])) / 2, PICK_TOP_Y);
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_CASUAL],
             (TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_CASUAL])) / 2, PICK_BOT_Y);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_CASUAL],
             (TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_CASUAL])) / 2, PICK_BOT_Y);
    if (!ggd->selection)
    {
        drawRect((TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_TIMED])) / 2 - 2, PICK_TOP_Y - 2,
                 (TFT_WIDTH + textWidth(&ggd->titleFont, menuText[GG_TEXT_TIMED])) / 2 + 2, PICK_TOP_Y + 20 + 2, c500);
    }
    else
    {
        drawRect((TFT_WIDTH - textWidth(&ggd->titleFont, menuText[GG_TEXT_CASUAL])) / 2 - 2, PICK_BOT_Y - 2,
                 (TFT_WIDTH + textWidth(&ggd->titleFont, menuText[GG_TEXT_CASUAL])) / 2 + 2, PICK_BOT_Y + 20 + 2, c500);
    }
}

void ggDrawReady(ggData_t* ggd, int64_t elapsedUs)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);
    drawText(&ggd->titleFont, c555, levelText[GG_TEXT_READY],
             (TFT_WIDTH - textWidth(&ggd->titleFont, levelText[GG_TEXT_READY])) / 2, READY_Y_OFFSET);
    drawText(&ggd->descFont, c555, levelText[GG_TEXT_3],
             NUMBERS_SPACING - textWidth(&ggd->titleFont, levelText[GG_TEXT_3]) / 2, NUMBERS_Y_OFFSET);
    if (ggd->timer >= GG_SECOND)
    {
        drawText(&ggd->descFont, c555, levelText[GG_TEXT_2],
                 NUMBERS_SPACING * 2 - textWidth(&ggd->titleFont, levelText[GG_TEXT_3]) / 2, NUMBERS_Y_OFFSET);
    }
    if (ggd->timer >= GG_SECOND * 2)
    {
        drawText(&ggd->descFont, c555, levelText[GG_TEXT_1],
                 NUMBERS_SPACING * 3 - textWidth(&ggd->titleFont, levelText[GG_TEXT_3]) / 2, NUMBERS_Y_OFFSET);
    }
}

void ggDrawPause(ggData_t* ggd)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);
    drawText(&ggd->titleFont, c555, levelText[GG_TEXT_PAUSED],
             (TFT_WIDTH - textWidth(&ggd->titleFont, levelText[GG_TEXT_PAUSED])) / 2, TITLE_TEXT_Y);
    int16_t xOff = BUFFER_X;
    int16_t yOff = PAUSE_INSTRUCTIONS_Y;
    drawTextWordWrapCentered(&ggd->descFont, c555, levelText[GG_TEXT_INSTR_PAUSE], &xOff, &yOff, TFT_WIDTH - BUFFER_X,
                             TFT_HEIGHT);
}

void ggDrawResult(ggData_t* ggd)
{
    drawBackground(ggd);
    // Pick Title text
    ggLevelText_t title = GG_TEXT_BAD_2;
    if (ggd->pause)
    {
        title = GG_TEXT_BAD_4;
    }
    else if (!ggd->hasLost)
    {
        if (ggd->stallUsed)
        {
            title = GG_TEXT_GOOD_2;
        }
        else
        {
            title = GG_TEXT_GOOD_1;
        }
    }
    else if (ggd->timeRemaining <= 0)
    {
        title = GG_TEXT_BAD_1;
    }
    else if (ggd->stallUsed && ggd->stallUses <= 0)
    {
        title = GG_TEXT_BAD_3;
    }
    drawText(&ggd->titleFont, c555, levelText[title], (TFT_WIDTH - textWidth(&ggd->titleFont, levelText[title])) / 2,
             TITLE_TEXT_Y);
    drawText(&ggd->titleFont, c000, levelText[title], (TFT_WIDTH - textWidth(&ggd->titleFont, levelText[title])) / 2,
             TITLE_TEXT_Y);
    // Draw score
    drawScores(ggd, SCORE_X, SCORE_Y);
    // Draw instructions
    int16_t xOff = BUFFER_X + 5;
    int16_t yOff = END_INSTR_OFFSET;
    drawTextWordWrapCentered(&ggd->descFont, c000, levelText[((ggd->hasLost) ? GG_TEXT_INSTR_BAD : GG_TEXT_INSTR_GOOD)],
                             &xOff, &yOff, TFT_WIDTH - BUFFER_X, TFT_HEIGHT);
    // Draw icon for better legibility
    drawWsgSimple(&ggd->uiImages[(ggd->hasLost) ? 2 : 3], 200, 95);
}

// Levels
void ggDrawLevel(ggData_t* ggd, bool solution)
{
    drawBackground(ggd);
    drawUrinalArray(ggd);
    drawUI(ggd, solution);
}

// Menus
void ggDrawMenu(ggData_t* ggd)
{
    // Draw background
    drawBackground(ggd);
    // Draw Title
    drawTitleText(ggd);
    // Draw options
    for (int idx = 0; idx < GG_TEXT_MENU_COUNT; idx++)
    {
        drawText(&ggd->titleFont, c555, menuText[idx], OPTION_X, OPTION_BUFFER + idx * OPTION_SPACING);
        drawText(&ggd->titleFontOutline, c000, menuText[idx], OPTION_X, OPTION_BUFFER + idx * OPTION_SPACING);
    }
    // Draw quit
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_QUIT], OPTION_X,
             OPTION_BUFFER + GG_TEXT_MENU_COUNT * OPTION_SPACING);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_QUIT], OPTION_X,
             OPTION_BUFFER + GG_TEXT_MENU_COUNT * OPTION_SPACING);
    // Draw selection
    int yOff = OPTION_BUFFER + (ggd->selection) * OPTION_SPACING - 6;
    int xOff;
    if (ggd->selection == GG_TEXT_MENU_COUNT)
    {
        xOff = OPTION_X + textWidth(&ggd->titleFont, menuText[GG_TEXT_QUIT]) + 10;
    }
    else
    {
        xOff = OPTION_X + textWidth(&ggd->titleFont, menuText[ggd->selection]) + 10;
    }
    drawWsgSimple(&ggd->uiImages[1], xOff, yOff);
    // Draw cheeky reminder
    int16_t xOff2 = 12;
    int16_t yOff2 = 202;
    if (ggd->textOrder < 0 || ggd->textOrder >= ggGetDrinkTextLen())
    {
        ggd->textOrder = 0;
    }
    drawTextWordWrap(&ggd->descFont, c000, hydrateText[ggd->textOrder], &xOff2, &yOff2, TFT_WIDTH - 12, TFT_HEIGHT);
}

void ggDrawRules(ggData_t* ggd)
{
    // Draw background
    drawBackground(ggd);
    // Images
    switch (ggd->selection)
    {
        case 0:
        {
            ggd->numActive = 3;
            drawUrinalArray(ggd);
            break;
        }
        case 3:
        {
            // Draw bar
            drawRectFilled(10, 145, TFT_WIDTH - 10, 172, c222);
            char buffer[32];
            long timeLeft  = 1234567;
            ggd->timeLimit = 2000000;
            snprintf(buffer, sizeof(buffer) - 1, "Time left: %ld.%03ld", timeLeft / GG_SECOND,
                     (timeLeft % GG_SECOND) / 1000);
            drawText(&ggd->descFont, c550, buffer, UI_TIMER_X, 148);
            // Prog bar
            drawRectFilled(UI_BAR_PADDING_X, 160, TFT_WIDTH - UI_BAR_PADDING_X, 160 + UI_BAR_HEIGHT, c111);
            drawRectFilled(UI_BAR_PADDING_X + 1, 160 + 1,
                           UI_BAR_PADDING_X + 1
                               + ((timeLeft * (TFT_WIDTH - (2 * (UI_BAR_PADDING_X + 1) + 1))) / ggd->timeLimit),
                           160 + UI_BAR_HEIGHT - 1, c440);
            break;
        }
        case 4:
        {
            ggd->numActive = 3;
            drawUrinalArray(ggd);
            int xStart = getUrinalRowStart(ggd);
            drawWsgSimpleHalf(&ggd->uiImages[3],
                              0 * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
            drawWsgSimpleHalf(&ggd->uiImages[2],
                              1 * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
            drawWsgSimpleHalf(&ggd->uiImages[3],
                              2 * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
            break;
        }
        case 5:
        {
            ggd->numActive = 7;
            for (int i = 0; i < 7; i++)
            {
                ggNPC_t* n    = &ggd->urinals[i].npc;
                n->active     = 1;
                n->randOffset = 0;
                n->skinColor  = i;
                n->shirtColor = i;
                n->pantsColor = i;
                n->shoeColor  = i % 4;
            }
            ggd->urinals[1].npc.pants = GG_SHORTS;
            ggd->urinals[6].npc.pants = GG_SKIRT;
            ggd->urinals[3].npc.small = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 6:
        {
            ggd->numActive = 5;
            for (int i = 0; i < 5; i++)
            {
                ggd->urinals[i].npc.active = 1;
            }
            ggd->urinals[0].npc.pants = GG_DOWN;
            ggd->urinals[1].npc.pants = GG_UNDERWEAR;
            ggd->urinals[2].npc.pants = GG_NO_PANTS;
            ggd->urinals[3].npc.shirt = 0;
            ggd->urinals[4].npc.stink = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 7:
        {
            ggd->numActive               = 4;
            ggd->urinals[0].brokenBowl   = 1;
            ggd->urinals[1].brokenDrain  = 1;
            ggd->urinals[2].outOfOrder   = 1;
            ggd->urinals[3].pluggedDrain = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 8:
        {
            ggd->numActive            = 3;
            ggd->urinals[0].graffiti  = 7;
            ggd->urinals[1].cracks    = 3;
            ggd->urinals[2].waterLeak = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 9:
        {
            ggd->numActive          = 4;
            ggd->urinals[0].divider = GG_DIV_TOP;
            ggd->urinals[1].divider = GG_DIV_NONE;
            ggd->urinals[2].divider = GG_DIV_BOTTOM;
            ggd->urinals[3].divider = GG_DIV_FULL;
            drawUrinalArray(ggd);
            break;
        }
        case 10:
        {
            ggd->numActive         = 3;
            ggd->urinals[0].puddle = GG_PEE_SMALL;
            ggd->urinals[1].puddle = GG_PEE_MED;
            ggd->urinals[2].puddle = GG_PEE_LARGE;
            drawUrinalArray(ggd);
            break;
        }
        case 11:
        {
            ggd->numActive        = 2;
            ggd->urinals[1].small = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 12:
        {
            ggd->numActive            = 2;
            ggd->urinals[1].autoFlush = 1;
            drawUrinalArray(ggd);
            break;
        }
        case 13:
        {
            // Draw Stall icon
            drawWsgSimpleScaled(&ggd->uiImages[0], TFT_WIDTH / 2 - ggd->uiImages[0].w, 120, 2, 2);
            break;
        }
        case 14:
        {
            ggd->numActive             = 4;
            ggd->urinals[3].npc.active = 1;
            drawUrinalArray(ggd);
            int xStart = getUrinalRowStart(ggd);
            drawWsgSimpleHalf(&ggd->uiImages[3],
                              0 * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
            drawWsgSimpleHalf(&ggd->uiImages[2],
                              2 * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
            break;
        }
        default:
        {
            break;
        }
    }
    // Draw information
    int16_t xOff = 32;
    int16_t yOff = 32;
    drawText(&ggd->titleFont, c555, rulesText[ggd->selection * 2], RULES_X_BORDER, RULES_TITLE_Y);
    drawText(&ggd->titleFontOutline, c000, rulesText[ggd->selection * 2], RULES_X_BORDER, RULES_TITLE_Y);
    yOff += RULES_DESC_Y;
    drawTextWordWrap(&ggd->descFont, c111, rulesText[ggd->selection * 2 + 1], &xOff, &yOff, TFT_WIDTH - RULES_X_BORDER,
                     TFT_HEIGHT);
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "Page %d/%d", ggd->selection + 1, (int)ARRAY_SIZE(rulesText) / 2);
    drawText(&ggd->descFont, c000, buffer, RULES_X_BORDER, TFT_HEIGHT - 24);
}

void ggDrawHighScore(ggData_t* ggd)
{
    // Draw background
    drawBackground(ggd);
    // TItle
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_MENU_HS], RULES_X_BORDER, RULES_TITLE_Y);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_MENU_HS], RULES_X_BORDER, RULES_TITLE_Y);

    // Tables
    drawText(&ggd->titleFont, c000, scoreTypeText[ggd->selection],
             (TFT_WIDTH - textWidth(&ggd->titleFont, scoreTypeText[ggd->selection])) / 2, 44);
    drawHSTable(ggd, &ggd->tables[ggd->selection], (ggd->selection == 1));
}

void ggDrawOptions(ggData_t* ggd)
{
    // Draw background
    drawBackground(ggd);
    // Title
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_MENU_OPTIONS], OPTION_X / 2, 10);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_MENU_OPTIONS], OPTION_X / 2, 10);
    // Options
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_OPTIONS_HELPER], OPTION_X / 4, 10 + OPTION_GAP);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_OPTIONS_HELPER], OPTION_X / 4, 10 + OPTION_GAP);
    if (ggd->helper)
    {
        drawText(&ggd->titleFont, c000, menuText[GG_TEXT_OFF], OPTION_X, 10 + 2 * OPTION_GAP);
        drawText(&ggd->titleFont, c555, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 2 * OPTION_GAP);
        drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 2 * OPTION_GAP);
    }
    else
    {
        drawText(&ggd->titleFont, c555, menuText[GG_TEXT_OFF], OPTION_X, 10 + 2 * OPTION_GAP);
        drawText(&ggd->titleFont, c000, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 2 * OPTION_GAP);
        drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_OFF], OPTION_X, 10 + 2 * OPTION_GAP);
    }
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_OPTIONS_TOUCH], OPTION_X / 4, 10 + 3 * OPTION_GAP);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_OPTIONS_TOUCH], OPTION_X / 4, 10 + 3 * OPTION_GAP);
    if (ggd->touch)
    {
        drawText(&ggd->titleFont, c000, menuText[GG_TEXT_OFF], OPTION_X, 10 + 4 * OPTION_GAP);
        drawText(&ggd->titleFont, c555, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 4 * OPTION_GAP);
        drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 4 * OPTION_GAP);
    }
    else
    {
        drawText(&ggd->titleFont, c555, menuText[GG_TEXT_OFF], OPTION_X, 10 + 4 * OPTION_GAP);
        drawText(&ggd->titleFont, c000, menuText[GG_TEXT_ON],
                 TFT_WIDTH - OPTION_X - textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]), 10 + 4 * OPTION_GAP);
        drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_OFF], OPTION_X, 10 + 4 * OPTION_GAP);
    }
    drawText(&ggd->titleFont, c555, menuText[GG_TEXT_BACK], OPTION_X / 2, TFT_HEIGHT - 40);
    drawText(&ggd->titleFontOutline, c000, menuText[GG_TEXT_BACK], OPTION_X / 2, TFT_HEIGHT - 40);

    // Draw selection
    switch (ggd->selection)
    {
        case 0:
        {
            if (ggd->helper)
            {
                drawLineFast(TFT_WIDTH - OPTION_X, 10 + 2 * OPTION_GAP + 20,
                             TFT_WIDTH - (textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]) + OPTION_X),
                             10 + 2 * OPTION_GAP + 20, c500);
            }
            else
            {
                drawLineFast(OPTION_X, 10 + 2 * OPTION_GAP + 20,
                             OPTION_X + textWidth(&ggd->titleFont, menuText[GG_TEXT_OFF]), 10 + 2 * OPTION_GAP + 20,
                             c500);
            }
            break;
        }
        case 1:
        {
            if (ggd->touch)
            {
                drawLineFast(TFT_WIDTH - OPTION_X, 10 + 4 * OPTION_GAP + 20,
                             TFT_WIDTH - (textWidth(&ggd->titleFont, menuText[GG_TEXT_ON]) + OPTION_X),
                             10 + 4 * OPTION_GAP + 20, c500);
            }
            else
            {
                drawLineFast(OPTION_X, 10 + 4 * OPTION_GAP + 20,
                             OPTION_X + textWidth(&ggd->titleFont, menuText[GG_TEXT_OFF]), 10 + 4 * OPTION_GAP + 20,
                             c500);
            }
            break;
        }
        default:
        {
            drawLineFast(OPTION_X / 2, TFT_HEIGHT - 20,
                         OPTION_X / 2 + textWidth(&ggd->titleFont, menuText[GG_TEXT_BACK]), TFT_HEIGHT - 20, c500);
            break;
        }
    }

    // Red line under option
    // - sel = 3 pos
    // - either true ot false
}

int ggGetDrinkTextLen()
{
    return ARRAY_SIZE(hydrateText);
}

int ggGetRulesLenText()
{
    return ARRAY_SIZE(rulesText);
}

//==============================================================================
// Static Functions
//==============================================================================

// Common
static void drawBackground(ggData_t* ggd)
{
    fillDisplayArea(0, 0, TFT_WIDTH, ggd->backgroundImages[1].h, c222);
    drawLineFast(0, ggd->backgroundImages[1].h, TFT_WIDTH, ggd->backgroundImages[1].h, c000);
    for (int x = 0; x < TFT_WIDTH; x++)
    {
        for (int y = 1; y < TFT_HEIGHT; y++)
        {
            drawWsgSimple(&ggd->backgroundImages[1], x * ggd->backgroundImages[1].w, y * ggd->backgroundImages[1].h);
        }
    }
    fillDisplayArea(0, TFT_HEIGHT - FLOOR_HEIGHT, TFT_WIDTH, TFT_HEIGHT, c445);
    drawLineFast(0, TFT_HEIGHT - FLOOR_HEIGHT, TFT_WIDTH, TFT_HEIGHT - FLOOR_HEIGHT, c000);
    drawWsgSimple(&ggd->backgroundImages[0], TFT_WIDTH - ggd->backgroundImages[0].w,
                  TFT_HEIGHT - (ggd->backgroundImages[0].h + FLOOR_HEIGHT));
}

static void drawUrinalArray(ggData_t* ggd)
{
    int xStart = getUrinalRowStart(ggd);
    if (ggd->numActive < MAX_URINALS)
    {
        drawWsgSimple(&ggd->urinalImages[18], xStart - 6, URINAL_HEIGHT + DIVIDER_TOP_OFFSET);
    }
    for (int idx = 0; idx < ggd->numActive; idx++)
    {
        int spacing = ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING);
        drawUrinal(ggd, &ggd->urinals[idx], idx * spacing + xStart, URINAL_HEIGHT);
        drawNPC(ggd, &ggd->urinals[idx], idx * spacing + xStart, URINAL_HEIGHT);
    }
}

static int getUrinalRowStart(ggData_t* ggd)
{
    return (URINAL_ROW_WIDTH - (((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) * ggd->numActive))
           / 2;
}

static void drawUrinal(ggData_t* ggd, ggUrinal_t* u, int x, int y)
{
    // Divider - Always at same height
    switch (u->divider)
    {
        case GG_DIV_FULL:
        default:
        {
            drawWsgSimple(&ggd->urinalImages[18],
                          x + ((ggd->numActive == MAX_URINALS) ? DIVIDER_X_OFFSET : DIVIDER_X_OFFSET + 2),
                          y + DIVIDER_TOP_OFFSET);
            break;
        }
        case GG_DIV_TOP:
        {
            drawWsgSimple(&ggd->urinalImages[19],
                          x + ((ggd->numActive == MAX_URINALS) ? DIVIDER_X_OFFSET : DIVIDER_X_OFFSET + 2),
                          y + DIVIDER_TOP_OFFSET);
            break;
        }
        case GG_DIV_BOTTOM:
        {
            drawWsgSimple(&ggd->urinalImages[20],
                          x + ((ggd->numActive == MAX_URINALS) ? DIVIDER_X_OFFSET : DIVIDER_X_OFFSET + 2),
                          y + DIVIDER_BOT_OFFSET);
            break;
        }
        case GG_DIV_NONE:
        {
            break;
        }
    }
    // Set height offset
    y += (u->small) ? SMALL_URINAL_OFFSET : 0;
    // Puddle - Needs to happen before toilet is generated since debris can be on top
    switch (u->puddle)
    {
        case GG_PEE_NONE:
        default:
        {
            break;
        }
        case GG_PEE_SMALL:
        {
            drawWsgSimple(&ggd->urinalImages[21], x + 6, TFT_HEIGHT - FLOOR_HEIGHT + 4);
            break;
        }
        case GG_PEE_MED:
        {
            drawWsgSimple(&ggd->urinalImages[22], x + 3, TFT_HEIGHT - FLOOR_HEIGHT + 1);
            break;
        }
        case GG_PEE_LARGE:
        {
            drawWsgSimple(&ggd->urinalImages[23], x - 2, TFT_HEIGHT - FLOOR_HEIGHT + 1);
            break;
        }
    }
    // Flush
    drawWsgSimple(&ggd->urinalImages[u->autoFlush],
                  x + (ggd->urinalImages[2].w - ggd->urinalImages[u->autoFlush].w) / 2,
                  y - ggd->urinalImages[u->autoFlush].h);
    // Top
    drawWsgSimple(&ggd->urinalImages[2], x, y);
    // Middle
    int currHeight;
    for (currHeight = ggd->urinalImages[2].h; currHeight < u->height; currHeight++)
    {
        drawWsgSimple(&ggd->urinalImages[3], x, y + currHeight);
    }
    // Bottom
    if (u->brokenBowl)
    {
        drawWsgSimple(&ggd->urinalImages[5], x, y + currHeight);
        drawWsgSimple(&ggd->urinalImages[6], x, TFT_HEIGHT - FLOOR_HEIGHT - 6);
    }
    else
    {
        drawWsgSimple(&ggd->urinalImages[4], x, y + currHeight);
    }
    // Drain
    if (u->brokenBowl)
    {
        ;
    }
    else if (u->brokenDrain)
    {
        drawWsgSimple(&ggd->urinalImages[8], x + (ggd->urinalImages[2].w - ggd->urinalImages[8].w) / 2,
                      y + currHeight + ggd->urinalImages[4].h);
        drawWsgSimple(&ggd->urinalImages[9], x + 5, TFT_HEIGHT - FLOOR_HEIGHT + 4);
    }
    else
    {
        drawWsgSimple(&ggd->urinalImages[7], x + (ggd->urinalImages[2].w - ggd->urinalImages[7].w) / 2,
                      y + currHeight + ggd->urinalImages[4].h);
    }
    // Graffiti
    if ((u->graffiti & 0x1) == 0x1)
    {
        drawWsgSimple(&ggd->urinalImages[10], x + 16, y + 25);
    }
    if ((u->graffiti & 0x2) == 0x2)
    {
        drawWsgSimple(&ggd->urinalImages[11], x + 5, y + 15);
    }
    if ((u->graffiti & 0x4) == 0x4)
    {
        drawWsgSimple(&ggd->urinalImages[12], x + 7, y + 5);
    }
    // Cracks
    if ((u->cracks & 0x1) == 0x1)
    {
        drawWsgSimple(&ggd->urinalImages[13], x + 3, y + 25);
    }
    if ((u->cracks & 0x2) == 0x2)
    {
        drawWsgSimple(&ggd->urinalImages[14], x + ggd->urinalImages[2].w - (ggd->urinalImages[14].w + 4), y + 8);
    }
    // Water Leak
    if (u->waterLeak)
    {
        drawWsgSimple(&ggd->urinalImages[15], x + 12, y + 4);
    }
    // Plugged Drain
    if (u->pluggedDrain)
    {
        drawWsgSimple(&ggd->urinalImages[16], x + 5, y + currHeight - 1);
    }
    // OOO
    if (u->outOfOrder)
    {
        drawWsgSimple(&ggd->urinalImages[17], x + 5, y + 9);
    }
}

static void drawNPC(ggData_t* ggd, ggUrinal_t* u, int x, int y)
{
    ggNPC_t* n = &u->npc;
    // Bail if not active
    if (!n->active)
    {
        return;
    }
    // Set height offset
    y += (u->small) ? SMALL_URINAL_OFFSET : 0;
    // Set palette
    wsgPaletteSet(&ggd->npcPalette, c555, skinColors[n->skinColor]);
    wsgPaletteSet(&ggd->npcPalette, c500, shirtColors[n->shirtColor]);
    wsgPaletteSet(&ggd->npcPalette, c300, shirtAccentColors[n->shirtColor]);
    wsgPaletteSet(&ggd->npcPalette, c024, pantsColors[n->pantsColor]);
    wsgPaletteSet(&ggd->npcPalette, c013, pantsAccentColors[n->pantsColor]);
    wsgPaletteSet(&ggd->npcPalette, c005, c555);
    if (n->shoes)
    {
        wsgPaletteSet(&ggd->npcPalette, c210, shoeColors[n->shoeColor]);
    }
    else
    {
        wsgPaletteSet(&ggd->npcPalette, c210, skinColors[n->skinColor]);
    }
    // Vars
    int xOff = x - NPC_X_OFFSET;
    int yOff = y - NPC_Y_OFFSET - ((u->small) ? SMALL_URINAL_OFFSET : 0) + ((n->small) ? ggd->npcImages[1].h : 0)
               + n->randOffset;
    // Body
    drawWsgPaletteSimple(&ggd->npcImages[0], xOff, yOff, &ggd->npcPalette);
    drawWsgPaletteSimple(&ggd->npcImages[1], xOff + NPC_LEGS_OFFSET, yOff + ggd->npcImages[0].h, &ggd->npcPalette);
    if (!n->small)
    {
        drawWsgPaletteSimple(&ggd->npcImages[1], xOff + NPC_LEGS_OFFSET,
                             yOff + ggd->npcImages[0].h + ggd->npcImages[1].h, &ggd->npcPalette);
        drawWsgPaletteSimple(&ggd->npcImages[2], xOff + NPC_LEGS_OFFSET,
                             yOff + ggd->npcImages[0].h + 2 * ggd->npcImages[1].h, &ggd->npcPalette);
    }
    else
    {
        drawWsgPaletteSimple(&ggd->npcImages[2], xOff + NPC_LEGS_OFFSET,
                             yOff + ggd->npcImages[0].h + ggd->npcImages[1].h, &ggd->npcPalette);
    }
    // Shirts
    if (n->shirt)
    {
        drawWsgPaletteSimple(&ggd->npcImages[4], xOff + 1, yOff + 24, &ggd->npcPalette);
    }
    // Pants
    switch (n->pants)
    {
        case GG_PANTS:
        default:
        {
            if (n->small)
            {
                drawWsgPaletteSimple(&ggd->npcImages[6], x + NPC_PANTS_X_OFFSET,
                                     yOff + ggd->npcImages[0].h + NPC_PANTS_Y_HIKE, &ggd->npcPalette);
            }
            else
            {
                drawWsgPaletteSimple(&ggd->npcImages[5], x + NPC_PANTS_X_OFFSET,
                                     yOff + ggd->npcImages[0].h + NPC_PANTS_Y_HIKE, &ggd->npcPalette);
            }
            break;
        }
        case GG_SHORTS:
        {
            drawWsgPaletteSimple(&ggd->npcImages[7], x + NPC_PANTS_X_OFFSET,
                                 yOff + ggd->npcImages[0].h + NPC_PANTS_Y_HIKE, &ggd->npcPalette);
            break;
        }
        case GG_SKIRT:
        {
            drawWsgPaletteSimple(&ggd->npcImages[8], x + NPC_PANTS_X_LARGE, yOff + ggd->npcImages[0].h - 13,
                                 &ggd->npcPalette);
            break;
        }
        case GG_DOWN:
        {
            drawWsgPaletteSimple(&ggd->npcImages[9], x + NPC_PANTS_X_LARGE, yOff + ggd->npcImages[0].h + 17,
                                 &ggd->npcPalette);
            break;
        }
        case GG_UNDERWEAR:
        {
            drawWsgPaletteSimple(&ggd->npcImages[10], x + NPC_PANTS_X_OFFSET, yOff + ggd->npcImages[0].h - 10,
                                 &ggd->npcPalette);
            break;
        }
        case GG_NO_PANTS:
        {
            break;
        }
    }
    // Stink
    if (n->stink)
    {
        drawWsgSimple(&ggd->npcImages[3], x + 8, yOff - 26);
    }
}

static void drawTitleText(ggData_t* ggd)
{
    int stdSpacing = SPLASH_TEXT_BUFFER + ggd->titleImages[0].w;
    drawWsgSimple(&ggd->titleImages[0], SPLASH_TEXT_X + stdSpacing * 0, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[5], SPLASH_TEXT_X + stdSpacing * 1, SPLASH_TEXT_Y - 1);
    drawWsgSimple(&ggd->titleImages[2], SPLASH_TEXT_X + stdSpacing * 2, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[2], SPLASH_TEXT_X + stdSpacing * 3, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[3], SPLASH_TEXT_X + stdSpacing * 4 - 4, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[0], SPLASH_TEXT_X + stdSpacing * 6 - 20, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[1], SPLASH_TEXT_X + stdSpacing * 7 - 20, SPLASH_TEXT_Y);
    drawWsgSimple(&ggd->titleImages[4], SPLASH_TEXT_X + stdSpacing * 8 - 20, SPLASH_TEXT_Y);
}

static void drawScores(ggData_t* ggd, int x, int y)
{
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "Number of Levels completed: %d", ggd->numLevels);
    drawText(&ggd->descFont, c000, buffer, x, y + 0 * (ggd->descFont.height + 4));
    snprintf(buffer, sizeof(buffer) - 1, "Level score: %d", ggd->levelScore);
    drawText(&ggd->descFont, c000, buffer, x, y + 1 * (ggd->descFont.height + 4));
    snprintf(buffer, sizeof(buffer) - 1, "Total score: %d", ggd->totalScore);
    drawText(&ggd->descFont, c000, buffer, x, y + 2 * (ggd->descFont.height + 4));
    snprintf(buffer, sizeof(buffer) - 1, "Accuracy score: %d.%d", ggd->accScore / 10, ggd->accScore % 10);
    drawText(&ggd->descFont, c000, buffer, x, y + 3 * (ggd->descFont.height + 4));
    snprintf(buffer, sizeof(buffer) - 1, "Adjusted score: %d", ggd->adjScore);
    drawText(&ggd->descFont, c000, buffer, x, y + 4 * (ggd->descFont.height + 4));
}

static void drawUI(ggData_t* ggd, bool solution)
{
    // Stalls icon
    drawWsgSimple(&ggd->uiImages[0], UI_STALL_X, UI_STALL_Y);
    // "X"
    int xStart = UI_STALL_X + ggd->uiImages[0].w + UI_SPACING;
    int yStart = UI_STALL_Y + (ggd->uiImages[0].h - UI_X_DIM) / 2 - 4;
    drawLineFast(xStart, yStart, xStart + UI_X_DIM, yStart + UI_X_DIM, c000);
    drawLineFast(xStart + UI_X_DIM, yStart, xStart, yStart + UI_X_DIM, c000);
    // Number of stall uses remaining
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "%i", ggd->stallUses);
    drawText(&ggd->descFont, c000, buffer, xStart + UI_X_DIM + UI_SPACING, yStart);
    // Draw selection
    xStart = getUrinalRowStart(ggd);
    drawWsg(&ggd->uiImages[1],
            xStart + ggd->selection * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING), UI_ARROW_Y,
            false, false, 270);
    // Timer/Solution bits
    if (solution && ggd->helper)
    {
        drawSolution(ggd);
    }
    else if (!solution)
    {
        if (ggd->casual)
        {
            drawText(&ggd->titleFont, c550, menuText[GG_TEXT_CASUAL], UI_TIMER_X, UI_TIMER_Y);
        }
        else
        {
            long timeLeft = ggd->timeLimit - ggd->timer;
            snprintf(buffer, sizeof(buffer) - 1, "Time left: %ld.%03ld", timeLeft / GG_SECOND,
                     (timeLeft % GG_SECOND) / 1000);
            drawText(&ggd->descFont, c550, buffer, UI_TIMER_X, UI_TIMER_Y);
            // Prog bar
            drawRectFilled(UI_BAR_PADDING_X, UI_BAR_PADDING_Y, TFT_WIDTH - UI_BAR_PADDING_X,
                           UI_BAR_PADDING_Y + UI_BAR_HEIGHT, c111);
            drawRectFilled(UI_BAR_PADDING_X + 1, UI_BAR_PADDING_Y + 1,
                           UI_BAR_PADDING_X + 1
                               + ((ggd->timer * (TFT_WIDTH - (2 * (UI_BAR_PADDING_X + 1) + 1))) / ggd->timeLimit),
                           UI_BAR_PADDING_Y + UI_BAR_HEIGHT - 1, c440);
        }
    }
    else if (ggd->stallUsed)
    {
        drawWsgSimpleHalf(&ggd->uiImages[(ggd->hasLost) ? 2 : 3], 35, 45);
    }
    else
    {
        ggUrinal_t* u = &ggd->urinals[ggd->selection];
        bool bad      = u->brokenBowl || u->brokenDrain || u->outOfOrder || u->pluggedDrain;
        drawWsgSimpleHalf(
            &ggd->uiImages[(bad) ? 2 : 3],
            ggd->selection * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1, 140);
    }
}

static void drawSolution(ggData_t* ggd)
{
    int values[7] = {0};
    int best, worst;
    ggCalcUrinalScores(ggd->urinals, ggd->numActive, values, &best, &worst);

    int bestUIPos[7]  = {0};
    int worstUIPos[7] = {0};
    for (int idx = 0; idx < ggd->numActive; idx++)
    {
        ggUrinal_t* u = &ggd->urinals[idx];
        if (u->npc.active)
        {
            continue; // Not an option, and usually have a lower score
        }
        else
        {
            if (best == values[idx] && !(u->brokenBowl || u->brokenDrain || u->outOfOrder || u->pluggedDrain))
            {
                bestUIPos[idx] = 1;
            }
            if (worst == values[idx])
            {
                worstUIPos[idx] = 1;
            }
        }
    }
    for (int idx = 0; idx < ggd->numActive; idx++)
    { // Second pass to ensure all the "Can't pick" options are marked off
        ggUrinal_t* u = &ggd->urinals[idx];
        if (u->npc.active)
        {
            continue; // Not an option, and usually have a lower score
        }
        if (u->brokenBowl || u->brokenDrain || u->outOfOrder || u->pluggedDrain)
        {
            worstUIPos[idx] = 1;
        }
    }
    int xStart = getUrinalRowStart(ggd);
    for (int idx = 0; idx < ggd->numActive; idx++)
    {
        if (bestUIPos[idx] == 1)
        {
            drawWsgSimpleHalf(&ggd->uiImages[3],
                              idx * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
        }
        if (worstUIPos[idx] == 1 && worstUIPos[idx] != bestUIPos[idx])
        {
            drawWsgSimpleHalf(&ggd->uiImages[2],
                              idx * ((ggd->numActive == MAX_URINALS) ? URINAL_7_SPACING : URINAL_SPACING) + xStart - 1,
                              140);
        }
    }
}

// High score
static void drawHSTable(ggData_t* ggd, ggHSTable_t* hs, bool percent)
{
    char buffer[64];
    for (int idx = 0; idx < MAX_SCORES; idx++)
    {
        if (hs->scores[idx].packedName == -1)
        {
            return;
        }
        nameData_t nd;
        setUsernameFrom32(&nd, hs->scores[idx].packedName);
        if (percent)
        {
            snprintf(buffer, sizeof(buffer) - 1, "%" PRId8 ": %s - %" PRId32 ".%" PRId8, idx + 1, nd.nameBuffer,
                     hs->scores[idx].score / 10, (int8_t)hs->scores[idx].score % 10);
        }
        else
        {
            snprintf(buffer, sizeof(buffer) - 1, "%" PRId8 ": %s - %" PRId32, idx + 1, nd.nameBuffer,
                     hs->scores[idx].score);
        }
        drawText(&ggd->descFont, c000, buffer, 32, 24 * (idx + 3));
    }
}