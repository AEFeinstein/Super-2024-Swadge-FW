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
#define MAX_OPTIONS       8
#define TAB_EXTEND        10
#define TIMER_PERIOD      500000
#define RIGHT_TOUCH_WIDTH (1023 / 6)

//==============================================================================
// Consts
//==============================================================================

static const cnfsFileIdx_t tabImages[] = {
    FC_ICON_TAB_WSG,  FC_ICON_JAR_WSG,      FC_ICON_PED_WSG,  FC_ICON_FILLING_WSG, FC_ICON_CHARM_WSG,
    FC_ICON_BODY_WSG, FC_ICON_COLOR_WSG,    FC_ICON_WING_WSG, FC_ICON_AURA_WSG,    FC_ICON_CARD_WSG,
    FC_ICON_TIME_WSG, FC_ICON_ATTENDEE_WSG, FC_ICON_NAME_WSG, FC_ICON_TAB_HI_WSG,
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
    "Profile card",
    "Attendee type",
    "Years attended",
    "Fairy name",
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

//==============================================================================
// Functions
//==============================================================================

void fcInitCreation(fcCreationData_t* fcdd, savedProfile_t* sp)
{
    fcdd->df.fsp     = sp;
    fcdd->optionImgs = heap_caps_calloc(MAX_OPTIONS, sizeof(wsg_t), MALLOC_CAP_8BIT);
    fcdd->tabImgs    = heap_caps_calloc(ARRAY_SIZE(tabImages), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        loadWsg(tabImages[idx], &fcdd->tabImgs[idx], true);
    }
    loadWsg(FC_HAND_OPEN_WSG, &fcdd->pointer, true);
    loadWsg(FC_ARROW_WSG, &fcdd->arrows[0], true);
    loadWsg(FC_ARROW_2_WSG, &fcdd->arrows[1], true);
    structToArray(fcdd);
    fcdd->firstTouch = false;
    fcdd->state      = CS_FAIRY;
}

void fcDeInitCreation(fcCreationData_t* fcdd)
{
    freeWsg(&fcdd->arrows[0]);
    freeWsg(&fcdd->arrows[1]);
    freeWsg(&fcdd->pointer);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        freeWsg(&fcdd->tabImgs[idx]);
    }
    heap_caps_free(fcdd->tabImgs);
    if (fcdd->optionImgs != NULL)
    {
        for (int idx = 0; idx < MAX_OPTIONS; idx++)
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
        // TODO: Add card selection
        // TODO: Add years selection
        // TODO: Add attendee type selection
        // TODO: Add name selection
        // TODO: Add Save button
        case CS_YEARS:
        {
            buttonEvt_t evt;
            while (checkButtonQueueWrapper(&evt))
            {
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
                    fcdd->options[fcdd->optionSel]
                        = menu2DNavigate(&evt, fcdd->options[fcdd->optionSel], 2, MAX_OPTIONS);
                    arrayToStruct(fcdd);
                    if (evt.button & PB_A)
                    {
                        saveFairyToNVS(fcdd);
                    }
                    else if (evt.button & PB_B)
                    {
                        return true;
                    }
                    break;
                }
            }
            // Touch strip selection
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
                if (fcdd->optionSel < MAX_OPTIONS)
                {
                    for (int idx = 0; idx < MAX_OPTIONS; idx++)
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
                // TODO: Select a state based on touch strip
                // - A enters the new mode when index selected, arrows keys do nothing
                // - B button always goes back to creator
            }
        }
    }

    return false;
}

void fcDrawCreation(fcCreationData_t* fcdd, font_t* font, int64_t elapsedUs)
{
    switch (fcdd->state)
    {
        // TODO: Add card selection
        // TODO: Add years selection
        // TODO: Add attendee type selection
        // TODO: Add name selection
        // TODO: Add Save button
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
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c223);
    // Draw Left tabs
    for (int idx = 0; idx < 8; idx++)
    {
        if (fcdd->optionSel == idx)
        {
            drawWsgSimple(&fcdd->tabImgs[0], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
            drawWsgSimple(&fcdd->tabImgs[0], TAB_EXTEND, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
            drawWsgSimple(&fcdd->tabImgs[idx + 1], TAB_EXTEND, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        }
        else
        {
            drawWsgSimple(&fcdd->tabImgs[0], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
            drawWsgSimple(&fcdd->tabImgs[idx + 1], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        }
    }
    // Draw centerline
    drawLineFast(TFT_WIDTH / 2, 0, TFT_WIDTH / 2, TFT_HEIGHT, c000);
    // Draw Fairy/bottle
    fcFairyAnimate(&fcdd->df, elapsedUs);
    fcDrawFairy(&fcdd->df, TFT_WIDTH / 2 + FAIRY_OFFSET, 4 + TFT_HEIGHT / 2 - JAR_HEIGHT, 1, true);
    // Draw options
    int optCenter = (TFT_WIDTH / 4 + (fcdd->tabImgs[0].w + TAB_EXTEND) / 2);
    for (int idx = 0; idx < MAX_OPTIONS; idx++)
    {
        if (fcdd->optionSel >= MAX_OPTIONS)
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
        if (fcdd->optionSel == idx + MAX_OPTIONS)
        {
            drawWsg(&fcdd->tabImgs[0], (TFT_WIDTH / 2) + 10 + idx * fcdd->tabImgs[0].h, -4, false, false, 90);
            drawWsg(&fcdd->tabImgs[0], (TFT_WIDTH / 2) + 10 + idx * fcdd->tabImgs[0].h, -4 + TAB_EXTEND, false, false,
                    90);
            drawWsgSimple(&fcdd->tabImgs[idx + MAX_OPTIONS + 1], (TFT_WIDTH / 2) + 6 + idx * fcdd->tabImgs[0].h,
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
            drawWsgSimple(&fcdd->tabImgs[idx + MAX_OPTIONS + 1], (TFT_WIDTH / 2) + 6 + idx * fcdd->tabImgs[0].h, 0);
        }
    }
    // TODO: Draw save prompt (Press A to save!)
    // TODO: Draw 
}