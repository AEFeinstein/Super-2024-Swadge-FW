//==============================================================================
// Includes
//==============================================================================

#include "fairyCreation.h"

// Fairy
#include "fairyCreationData.h"

// Swadge
#include "swadge.h"
#include "nameList.h"

#include "macros.h"

//==============================================================================
// Defines
//==============================================================================

#define TAB_VERT_OFF      12
#define FAIRY_OFFSET      8
#define FAIRY_JAR_OPTS    8
#define TAB_EXTEND        10
#define TIMER_PERIOD      500000
#define RIGHT_TOUCH_WIDTH (1023 / 6)
#define CARD_OFF_X        15
#define CARD_OFF_Y        40
#define CARD_SPACING      10

//==============================================================================
// Consts
//==============================================================================

static const cnfsFileIdx_t tabImages[] = {
    FC_ICON_TAB_WSG,      FC_ICON_JAR_WSG,   FC_ICON_PED_WSG,  FC_ICON_FILLING_WSG, FC_ICON_CHARM_WSG,
    FC_ICON_BODY_WSG,     FC_ICON_COLOR_WSG, FC_ICON_WING_WSG, FC_ICON_AURA_WSG,    FC_ICON_NAME_WSG,
    FC_ICON_ATTENDEE_WSG, FC_ICON_TIME_WSG,  FC_ICON_CARD_WSG, FC_SAVE_TAB_WSG,
};

static const cnfsFileIdx_t colorImages[] = {
    FC_COLOR_PINK_WSG,   FC_COLOR_RED_WSG,    FC_COLOR_BLUE_WSG, FC_COLOR_GREEN_WSG,
    FC_COLOR_YELLOW_WSG, FC_COLOR_PURPLE_WSG, FC_COLOR_GRAY_WSG, FC_COLOR_ORANGE_WSG,
};

static const cnfsFileIdx_t* imgArrs[] = {
    fcJarImages, fcPedestalImages, fcDecoImages, fcCharmImages, fcBodyImage, colorImages, fcWingImages, fcAuraImages,
};

static const char* const creationText[] = {
    "Use touch strips on either side to select options!",
    "Press 'A' to edit ",
    "Fairy name",
    "Attendee type",
    "Years attended",
    "Profile card",
    "Save",
    "Quit",
    "Years attended: ",
};

//==============================================================================
// Function Definitions
//==============================================================================

// Helper
static void structToArray(fcCreationData_t* fcdd);
static void arrayToStruct(fcCreationData_t* fcdd);
static void saveFairyToNVS(fcCreationData_t* fcdd);
static int menu2DNavigate(buttonEvt_t* evt, int selection, int colLim, int maxVal);
static void drawFairyCreator(fcCreationData_t* fcdd, font_t* font, int64_t elapsedUs);
static void drawCardSelection(fcCreationData_t* fcdd, font_t* font);
static void drawAttendeeType(fcCreationData_t* fcdd, font_t* font);
static void drawYearsAttended(fcCreationData_t* fcdd, font_t* font);

//==============================================================================
// Functions
//==============================================================================

void fcInitCreation(fcCreationData_t* fcdd, savedProfile_t* sp)
{
    fcdd->df.fsp     = sp;
    fcdd->optionImgs = heap_caps_calloc(FAIRY_JAR_OPTS, sizeof(wsg_t), MALLOC_CAP_8BIT);
    fcdd->tabImgs    = heap_caps_calloc(ARRAY_SIZE(tabImages), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        loadWsg(tabImages[idx], &fcdd->tabImgs[idx], true);
    }
    fcdd->cardImgs = heap_caps_calloc(FC_CARD_COUNT, sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < FC_CARD_COUNT; idx++)
    {
        loadWsg(fcCardImages[idx], &fcdd->cardImgs[idx], true);
    }
    loadWsg(FC_HAND_OPEN_WSG, &fcdd->pointer, true);
    loadWsg(FC_ORNAMENTAL_ARROW_0_WSG, &fcdd->arrows[0], true);
    loadWsg(FC_ORNAMENTAL_ARROW_2_WSG, &fcdd->arrows[1], true);
    loadWsg(BG_TEST_WSG, &fcdd->background, true);

    // Get system vars
    structToArray(fcdd);
    fcdd->nd                 = getSystemUsername();
    fcdd->df.fsp->totalScore = trophyGetPoints(true, NULL);
    fcdd->df.fsp->pt         = trophyGetLatestPacked();

    // MAC
    uint8_t mac[6];
    getMacAddrNvs(mac);
    int team                   = 1 + (mac[5] * mac[4] * mac[3]) % 3;
    fcdd->options[FC_OPT_TEAM] = team;

    // Init
    fcdd->firstTouch = false;
    fcdd->state      = CS_FAIRY;
}

void fcDeInitCreation(fcCreationData_t* fcdd)
{
    freeWsg(&fcdd->background);
    freeWsg(&fcdd->arrows[0]);
    freeWsg(&fcdd->arrows[1]);
    freeWsg(&fcdd->pointer);
    for (int idx = 0; idx < FC_CARD_COUNT; idx++)
    {
        freeWsg(&fcdd->cardImgs[idx]);
    }
    heap_caps_free(fcdd->cardImgs);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        freeWsg(&fcdd->tabImgs[idx]);
    }
    heap_caps_free(fcdd->tabImgs);
    if (fcdd->optionImgs != NULL)
    {
        for (int idx = 0; idx < FAIRY_JAR_OPTS; idx++)
        {
            freeWsg(&fcdd->optionImgs[idx]);
        }
    }
    heap_caps_free(fcdd->optionImgs);
    fcFreeFairyImgs(&fcdd->df);
}

bool fcRunCreation(fcCreationData_t* fcdd)
{
    switch (fcdd->state)
    {
        case CS_CARD:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    fcdd->otherSel = menu2DNavigate(&evt, fcdd->otherSel, 4, FC_CARD_COUNT);
                    if (evt.button & PB_A)
                    {
                        if (fcdd->displayCard)
                        {
                            fcdd->options[FC_OPT_CARD] = fcdd->otherSel;
                            fcdd->state                = CS_FAIRY;
                            fcdd->displayCard          = false;
                        }
                        else
                        {
                            fcdd->displayCard = true;
                        }
                    }
                    else if (evt.button & PB_B)
                    {
                        if (fcdd->displayCard)
                        {
                            fcdd->displayCard = false;
                        }
                        else
                        {
                            fcdd->state = CS_FAIRY;
                        }
                    }
                }
            }
            break;
        }
        case CS_ATTENDEE:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (evt.button & PB_A)
                    {
                        fcdd->options[FC_OPT_ATTENDEE] = fcdd->otherSel;
                        fcdd->state                    = CS_FAIRY;
                    }
                    else if (evt.button & PB_DOWN)
                    {
                        fcdd->otherSel++;
                        if (fcdd->otherSel >= FC_AT_COUNT)
                        {
                            fcdd->otherSel = 0;
                        }
                    }
                    else if (evt.button & PB_UP)
                    {
                        fcdd->otherSel--;
                        if (fcdd->otherSel < 0)
                        {
                            fcdd->otherSel = FC_AT_COUNT - 1;
                        }
                    }
                    else if (evt.button & PB_B)
                    {
                        fcdd->state = CS_FAIRY;
                    }
                }
            }
            break;
        }
        case CS_YEARS:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                if (evt.down)
                {
                    if (evt.button & PB_A)
                    {
                        fcdd->options[FC_OPT_YEAR] = fcdd->otherSel;
                        fcdd->state                = CS_FAIRY;
                    }
                    else if (evt.button & PB_DOWN)
                    {
                        fcdd->otherSel++;
                        if (fcdd->otherSel >= FC_NUM_YEAR_OPTIONS)
                        {
                            fcdd->otherSel = 0;
                        }
                    }
                    else if (evt.button & PB_UP)
                    {
                        fcdd->otherSel--;
                        if (fcdd->otherSel < 0)
                        {
                            fcdd->otherSel = FC_NUM_YEAR_OPTIONS - 1;
                        }
                    }
                    else if (evt.button & PB_B)
                    {
                        fcdd->state = CS_FAIRY;
                    }
                }
            }
            break;
        }
        case CS_NAME:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                if (handleUsernamePickerInput(&evt, fcdd->nd))
                {
                    fcdd->state = CS_FAIRY;
                }
            }
            break;
        }
        case CS_FAIRY:
        default:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
                // Buttons
                if (evt.down)
                {
                    if (fcdd->optionSel < FAIRY_JAR_OPTS)
                    {
                        fcdd->options[fcdd->optionSel]
                            = menu2DNavigate(&evt, fcdd->options[fcdd->optionSel], 2, FAIRY_JAR_OPTS);
                    }
                    arrayToStruct(fcdd);
                    if (evt.button & PB_A)
                    {
                        switch (fcdd->optionSel)
                        {
                            case CS_CARD:
                            {
                                fcdd->state    = fcdd->optionSel;
                                fcdd->otherSel = fcdd->df.fsp->pCard.cardBG;
                                break;
                            }
                            case CS_ATTENDEE:
                            {
                                fcdd->state    = fcdd->optionSel;
                                fcdd->otherSel = fcdd->df.fsp->pCard.attendeeType;
                                break;
                            }
                            case CS_YEARS:
                            {
                                fcdd->state    = fcdd->optionSel;
                                fcdd->otherSel = fcdd->df.fsp->pCard.years;
                                break;
                            }
                            case CS_NAME:
                            {
                                fcdd->state = fcdd->optionSel;
                                break;
                            }
                            case CS_SAVE:
                            {
                                // Draw card until player presses A again
                                if (fcdd->displayCard)
                                {
                                    fcdd->df.fsp->pCard.initialized = true;
                                    saveFairyToNVS(fcdd);
                                }
                                fcdd->displayCard = !fcdd->displayCard;
                                break;
                            }
                            case CS_QUIT:
                            {
                                return true;
                            }
                            default:
                            {
                                break;
                            }
                        }
                    }
                    else if (evt.button & PB_B)
                    {
                        if (fcdd->displayCard)
                        {
                            fcdd->displayCard = false;
                        }
                        else
                        {
                            return true;
                        }
                    }
                    break;
                }
            }
            // Touch strip selection
            if (!fcdd->displayCard)
            {
                linearTouch_t touches[2] = {0};
                getTouchLinear(touches, ARRAY_SIZE(touches));
                if (touches[0].touched)
                {
                    // Set selection
                    fcdd->optionSel  = touches[0].position >> 7;
                    fcdd->touched    = true;
                    fcdd->firstTouch = true;
                }
                else if (!touches[0].touched && !touches[1].touched && fcdd->touched)
                {
                    fcdd->touched = false;
                    if (fcdd->optionSel < FAIRY_JAR_OPTS)
                    {
                        for (int idx = 0; idx < FAIRY_JAR_OPTS; idx++)
                        {
                            loadWsg(imgArrs[fcdd->optionSel][idx], &fcdd->optionImgs[idx], true);
                        }
                    }
                }
                if (touches[1].touched)
                {
                    fcdd->optionSel  = 8 + touches[1].position / RIGHT_TOUCH_WIDTH;
                    fcdd->touched    = true;
                    fcdd->firstTouch = true;
                }
            }
        }
    }
    return false;
}

void fcDrawCreation(fcCreationData_t* fcdd, font_t* font, int64_t elapsedUs)
{
    switch (fcdd->state)
    {
        case CS_ATTENDEE:
        {
            drawAttendeeType(fcdd, font);
            break;
        }
        case CS_YEARS:
        {
            drawYearsAttended(fcdd, font);
            break;
        }
        case CS_NAME:
        {
            drawUsernamePicker(fcdd->nd, elapsedUs);
            break;
        }
        case CS_CARD:
        {
            drawCardSelection(fcdd, font);
            break;
        }
        default:
        {
            drawFairyCreator(fcdd, font, elapsedUs);
            break;
        }
    }
}

//==============================================================================
// Static Functions
//==============================================================================

static void structToArray(fcCreationData_t* fcdd)
{
    fcdd->options[FC_OPT_YEAR]     = fcdd->df.fsp->pCard.years;
    fcdd->options[FC_OPT_ATTENDEE] = fcdd->df.fsp->pCard.attendeeType;
    fcdd->options[FC_OPT_CARD]     = fcdd->df.fsp->pCard.cardBG;
    fcdd->options[FC_OPT_TEAM]     = fcdd->df.fsp->pCard.team;
    fcdd->options[FC_OPT_SHAPE]    = fcdd->df.fsp->fairy.body;
    fcdd->options[FC_OPT_CHARM]    = fcdd->df.fsp->fairy.charm;
    fcdd->options[FC_OPT_DECO]     = fcdd->df.fsp->fairy.filling;
    fcdd->options[FC_OPT_PEDESTAL] = fcdd->df.fsp->fairy.pedestal;
    fcdd->options[FC_OPT_COLOR]    = fcdd->df.fsp->fairy.color;
    fcdd->options[FC_OPT_WING]     = fcdd->df.fsp->fairy.wing;
    fcdd->options[FC_OPT_BODY]     = fcdd->df.fsp->fairy.body;
    fcdd->options[FC_OPT_AURA]     = fcdd->df.fsp->fairy.aura;
}

static void arrayToStruct(fcCreationData_t* fcdd)
{
    fcdd->df.fsp->pCard.years        = fcdd->options[FC_OPT_YEAR];
    fcdd->df.fsp->pCard.attendeeType = fcdd->options[FC_OPT_ATTENDEE];
    fcdd->df.fsp->pCard.cardBG       = fcdd->options[FC_OPT_CARD];
    fcdd->df.fsp->pCard.team         = fcdd->options[FC_OPT_TEAM];
    fcdd->df.fsp->fairy.shape        = fcdd->options[FC_OPT_SHAPE];
    fcdd->df.fsp->fairy.charm        = fcdd->options[FC_OPT_CHARM];
    fcdd->df.fsp->fairy.filling      = fcdd->options[FC_OPT_DECO];
    fcdd->df.fsp->fairy.pedestal     = fcdd->options[FC_OPT_PEDESTAL];
    fcdd->df.fsp->fairy.color        = fcdd->options[FC_OPT_COLOR];
    fcdd->df.fsp->fairy.wing         = fcdd->options[FC_OPT_WING];
    fcdd->df.fsp->fairy.body         = fcdd->options[FC_OPT_BODY];
    fcdd->df.fsp->fairy.aura         = fcdd->options[FC_OPT_AURA];
}

static void saveFairyToNVS(fcCreationData_t* fcdd)
{
    fcdd->df.fsp->pCard.initialized = true;
    arrayToStruct(fcdd);
    size_t size = sizeof(savedProfile_t);
    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], fcdd->df.fsp, size);
}

static int menu2DNavigate(buttonEvt_t* evt, int selection, int colLim, int maxVal)
{
    int outVal = selection;
    if (evt->button & PB_RIGHT)
    {
        outVal++;
        if (outVal % colLim == 0)
        {
            outVal -= colLim;
        }
        if (outVal >= maxVal)
        {
            outVal = (maxVal / colLim) * colLim;
        }
    }
    else if (evt->button & PB_LEFT)
    {
        outVal--;
        if (outVal == -1 || outVal % colLim == colLim - 1)
        {
            outVal += colLim;
        }
        if (outVal >= maxVal)
        {
            outVal = maxVal - 1;
        }
    }
    else if (evt->button & PB_DOWN)
    {
        outVal += colLim;
        if (outVal >= maxVal)
        {
            outVal %= maxVal;
            outVal += maxVal % colLim;
            if (outVal > colLim - 1)
            {
                outVal -= colLim;
            }
        }
    }
    else if (evt->button & PB_UP)
    {
        outVal -= colLim;
        if (outVal < 0)
        {
            outVal += maxVal;
            outVal -= maxVal % colLim;
            if (outVal + colLim < maxVal)
            {
                outVal += colLim;
            }
        }
    }
    return outVal;
}

static void drawFairyCreator(fcCreationData_t* fcdd, font_t* font, int64_t elapsedUs)
{
    //fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c223);
    drawWsgSimple(&fcdd->background, 0, 0);
    
    // Draw Left tabs
    for (int idx = 0; idx < FAIRY_JAR_OPTS; idx++)
    {
        drawWsgSimple(&fcdd->tabImgs[0], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        if (fcdd->optionSel == idx)
        {
            drawWsgSimple(&fcdd->tabImgs[0], TAB_EXTEND, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
            drawWsgSimple(&fcdd->tabImgs[idx + 1], TAB_EXTEND, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        }
        else
        {
            drawWsgSimple(&fcdd->tabImgs[idx + 1], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        }
    }
    // Draw centerline
    drawLineFast(TFT_WIDTH / 2, 0, TFT_WIDTH / 2, TFT_HEIGHT, c000);
    // Draw Fairy/bottle
    if (!fcdd->displayCard)
    {
        fcFairyAnimate(&fcdd->df, elapsedUs);
    }
    else
    {
        fcdd->df.x = 0;
        fcdd->df.y = 0;
    }
    fcDrawFairy(&fcdd->df, TFT_WIDTH / 2 + FAIRY_OFFSET, 4 + TFT_HEIGHT / 2 - JAR_HEIGHT, 1, true);
    // Draw options
    int optCenter = (TFT_WIDTH / 4 + (fcdd->tabImgs[0].w + TAB_EXTEND) / 2);
    for (int idx = 0; idx < FAIRY_JAR_OPTS; idx++)
    {
        if (fcdd->optionSel >= FAIRY_JAR_OPTS)
        {
            break;
        }
        if (fcdd->touched || !fcdd->firstTouch)
        {
            int16_t xStart = (fcdd->tabImgs[0].w + TAB_EXTEND) + 2;
            int16_t yStart = TFT_HEIGHT / 2 + 12;
            drawTextWordWrapCentered(font, c555, creationText[0], &xStart, &yStart, TFT_WIDTH / 2, TFT_HEIGHT);
            if (!fcdd->firstTouch)
            {
                RUN_TIMER_EVERY(fcdd->timer, TIMER_PERIOD, elapsedUs, fcdd->drawArrows = !fcdd->drawArrows;);
                if (fcdd->drawArrows)
                {
                    // Draw arrows
                    drawWsgSimple(&fcdd->arrows[0], 20, (TFT_HEIGHT - fcdd->arrows->h) / 2);
                    drawWsgSimple(&fcdd->arrows[1], TFT_WIDTH - fcdd->arrows[1].w - 20,
                                  (TFT_HEIGHT - fcdd->arrows->h) / 2);
                }
            }
            break;
        }
        int x_start = optCenter + ((idx % 2 == 1) ? TFT_WIDTH / 8 : -TFT_WIDTH / 8) - fcdd->optionImgs[idx].w / 2;
        int y_start = (TFT_HEIGHT / 4) * (idx / 2) + TFT_HEIGHT / 8 - fcdd->optionImgs[idx].h / 2;
        if (fcdd->optionSel == 3 || fcdd->optionSel == 5)
        {
            drawWsgSimple(&fcdd->optionImgs[idx], x_start, y_start);
        }
        else if (fcdd->optionSel == 4)
        {
            x_start -= fcdd->optionImgs[idx].w / 4;
            y_start -= fcdd->optionImgs[idx].h / 4;
            drawWsgSimpleScaledUp(&fcdd->optionImgs[idx], x_start, y_start, 2, 2);
        }
        else
        {
            x_start += fcdd->optionImgs[idx].w / 4;
            y_start += fcdd->optionImgs[idx].h / 4;
            drawWsgSimpleHalf(&fcdd->optionImgs[idx], x_start, y_start);
        }
        // Draw part selection
        if (idx == fcdd->options[fcdd->optionSel])
        {
            drawWsgSimple(&fcdd->pointer, optCenter + ((idx % 2 == 1) ? TFT_WIDTH / 8 : -TFT_WIDTH / 8) + 8,
                          (TFT_HEIGHT / 4) * (idx / 2) + TFT_HEIGHT / 8 - 12);
        }
    }
    // Draw top tabs
    for (int idx = 0; idx < 4; idx++)
    {
        if (fcdd->optionSel == idx + FAIRY_JAR_OPTS)
        {
            drawWsg(&fcdd->tabImgs[0], (TFT_WIDTH / 2) + 10 + idx * fcdd->tabImgs[0].h, -4, false, false, 90);
            drawWsg(&fcdd->tabImgs[0], (TFT_WIDTH / 2) + 10 + idx * fcdd->tabImgs[0].h, -4 + TAB_EXTEND, false, false,
                    90);
            drawWsgSimple(&fcdd->tabImgs[idx + FAIRY_JAR_OPTS + 1], (TFT_WIDTH / 2) + 6 + idx * fcdd->tabImgs[0].h,
                          TAB_EXTEND);
            if (!fcdd->touched || !fcdd->firstTouch)
            {
                char buffer[40];
                int16_t xStart = (fcdd->tabImgs[0].w + TAB_EXTEND) + 2;
                int16_t yStart = TFT_HEIGHT / 2 - 18;
                snprintf(buffer, sizeof(buffer) - 1, "%s%s", creationText[1], creationText[idx + 2]);
                drawTextWordWrapCentered(font, c555, buffer, &xStart, &yStart, TFT_WIDTH / 2, TFT_HEIGHT);
            }
        }
        else
        {
            drawWsg(&fcdd->tabImgs[0], (TFT_WIDTH / 2) + 10 + idx * fcdd->tabImgs[0].h, -4, false, false, 90);
            drawWsgSimple(&fcdd->tabImgs[idx + FAIRY_JAR_OPTS + 1], (TFT_WIDTH / 2) + 6 + idx * fcdd->tabImgs[0].h, 0);
        }
    }
    // Draw save tab
    drawWsgSimple(&fcdd->tabImgs[13], TFT_WIDTH / 2 + 4, TFT_HEIGHT - fcdd->tabImgs[13].h);
    if (fcdd->optionSel == CS_SAVE)
    {
        drawText(font, c555, creationText[6],
                 (TFT_WIDTH + (fcdd->tabImgs[13].w - textWidth(font, creationText[6]))) / 2 + 4, TFT_HEIGHT - 13);
        if (!fcdd->touched || !fcdd->firstTouch)
        {
            int16_t xStart = (fcdd->tabImgs[0].w + TAB_EXTEND) + 2;
            int16_t yStart = TFT_HEIGHT / 2 - 18;
            drawTextWordWrapCentered(font, c555, "Press 'A' to save your fairy!", &xStart, &yStart, TFT_WIDTH / 2,
                                     TFT_HEIGHT);
        }
    }
    else
    {
        drawText(font, c000, creationText[6],
                 (TFT_WIDTH + (fcdd->tabImgs[13].w - textWidth(font, creationText[6]))) / 2 + 4, TFT_HEIGHT - 13);
    }
    // Draw quit tab
    drawWsgSimple(&fcdd->tabImgs[13], TFT_WIDTH / 2 + 8 + fcdd->tabImgs[13].w, TFT_HEIGHT - fcdd->tabImgs[13].h);
    if (fcdd->optionSel == CS_QUIT)
    {
        drawText(font, c555, creationText[7],
                 (TFT_WIDTH + (fcdd->tabImgs[13].w - textWidth(font, creationText[7]))) / 2 + 8 + fcdd->tabImgs[13].w,
                 TFT_HEIGHT - 13);
        if (!fcdd->touched || !fcdd->firstTouch)
        {
            int16_t xStart = (fcdd->tabImgs[0].w + TAB_EXTEND) + 2;
            int16_t yStart = TFT_HEIGHT / 2 - 18;
            drawTextWordWrapCentered(font, c555, "Press 'A' to go back to fairy menu!", &xStart, &yStart, TFT_WIDTH / 2,
                                     TFT_HEIGHT);
        }
    }
    else
    {
        drawText(font, c000, creationText[7],
                 (TFT_WIDTH + (fcdd->tabImgs[13].w - textWidth(font, creationText[7]))) / 2 + 8 + fcdd->tabImgs[13].w,
                 TFT_HEIGHT - 13);
    }
    if (fcdd->displayCard)
    {
        nameData_t nd            = *fcdd->nd;
        fcdd->df.fsp->packedName = GET_PACKED_USERNAME(nd);
        fcDrawFairyCard(&fcdd->df, font, fcdd->nd, elapsedUs);
    }
}

static void drawCardSelection(fcCreationData_t* fcdd, font_t* font)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c223);
    if (fcdd->displayCard)
    {
        drawWsgSimple(&fcdd->cardImgs[fcdd->otherSel], 30, 30);
        return;
    }
    int16_t xStart = 40;
    int16_t yStart = 12;
    drawTextWordWrapCentered(font, c555, "Pick the card background that looks the best!", &xStart, &yStart,
                             TFT_WIDTH - 40, TFT_HEIGHT);
    for (int idx = 0; idx < FC_CARD_COUNT; idx++)
    {
        int x = CARD_OFF_X + (idx % 4) * (fcdd->cardImgs[idx].w / 4 + CARD_SPACING);
        int y = CARD_OFF_Y + (idx / 4) * (fcdd->cardImgs[idx].h / 4 + 3);
        drawWsgSimpleScaledDown(&fcdd->cardImgs[idx], x, y, 2, 2);
        if (fcdd->otherSel == idx)
        {
            drawRect(x - 1, y - 1, x + 1 + fcdd->cardImgs[idx].w / 4, y + 1 + fcdd->cardImgs[idx].h / 4, c550);
        }
    }
}

static void drawAttendeeType(fcCreationData_t* fcdd, font_t* font)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c223);
    int16_t xStart = 40;
    int16_t yStart = 12;
    drawTextWordWrapCentered(font, c555, "Pick the type of attendee that best describes you!", &xStart, &yStart,
                             TFT_WIDTH - 40, TFT_HEIGHT);
    char buffer[40];
    snprintf(buffer, sizeof(buffer) - 1, "I am a(n): %s", fcAttendeeText[fcdd->otherSel]);
    drawText(font, c555, buffer, 32, TFT_HEIGHT / 2 - 6);
}

static void drawYearsAttended(fcCreationData_t* fcdd, font_t* font)
{
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c223);
    int16_t xStart = 40;
    int16_t yStart = 12;
    drawTextWordWrapCentered(font, c555, "How many years have you attended MAGFest Super?", &xStart, &yStart,
                             TFT_WIDTH - 40, TFT_HEIGHT);
    char buffer[40];
    if (fcdd->otherSel == 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "%s%s", creationText[8], "1 (First time!)");
    }
    else if (fcdd->otherSel == 15)
    {
        snprintf(buffer, sizeof(buffer) - 1, "%s%s", creationText[8], "15+");
    }
    else
    {
        snprintf(buffer, sizeof(buffer) - 1, "%s%d", creationText[8], fcdd->otherSel + 1);
    }
    drawText(font, c555, buffer, 32, TFT_HEIGHT / 2 - 6);
}