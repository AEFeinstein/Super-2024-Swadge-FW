//==============================================================================
// Includes
//==============================================================================

#include "fairyCreation.h"

// Fairy
#include "fairyCreationData.h"
#include "fairyDraw.h"

// Swadge
#include "swadge.h"
#include "nameList.h"

//==============================================================================
// Defines
//==============================================================================

#define TAB_VERT_OFF 12
#define FAIRY_OFFSET 8
#define MAX_OPTIONS  8
#define TAB_EXTEND   10

//==============================================================================
// Consts
//==============================================================================

static const cnfsFileIdx_t tabImages[] = {
    FC_ICON_TAB_WSG,  FC_ICON_JAR_WSG,   FC_ICON_PED_WSG,  FC_ICON_FILLING_WSG, FC_ICON_CHARM_WSG,
    FC_ICON_BODY_WSG, FC_ICON_COLOR_WSG, FC_ICON_WING_WSG, FC_ICON_AURA_WSG,    FC_ICON_ATTENDEE_WSG,
    FC_ICON_TIME_WSG, FC_ICON_CARD_WSG,  FC_ICON_NAME_WSG, FC_ICON_TAB_HI_WSG,
};

static const cnfsFileIdx_t colorImages[] = {
    FC_COLOR_PINK_WSG,   FC_COLOR_RED_WSG,    FC_COLOR_BLUE_WSG, FC_COLOR_GREEN_WSG,
    FC_COLOR_YELLOW_WSG, FC_COLOR_PURPLE_WSG, FC_COLOR_GRAY_WSG, FC_COLOR_ORANGE_WSG,
};

static const cnfsFileIdx_t* imgArrs[] = {
    fcJarImages, fcPedestalImages, fcDecoImages, fcCharmImages, fcBodyImage, colorImages, fcWingImages, fcAuraImages,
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

void fcInitCreation(fcCreationData_t* fcdd, fairy_t* fairy, profileCard_t* card)
{
    fcdd->f.fairy    = fairy;
    fcdd->card       = card;
    fcdd->optionImgs = heap_caps_calloc(MAX_OPTIONS, sizeof(wsg_t), MALLOC_CAP_8BIT);
    fcdd->tabImgs    = heap_caps_calloc(ARRAY_SIZE(tabImages), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        loadWsg(tabImages[idx], &fcdd->tabImgs[idx], true);
    }
    loadWsg(FC_HAND_OPEN_WSG, &fcdd->pointer, true);
    structToArray(fcdd);
    fcdd->firstTouch = false;
    fcdd->state      = CS_FAIRY;
}

void fcDeInitCreation(fcCreationData_t* fcdd)
{
    freeWsg(&fcdd->pointer);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        freeWsg(&fcdd->tabImgs[idx]);
    }
    free(fcdd->tabImgs);
    if (fcdd->optionImgs != NULL)
    {
        for (int idx = 0; idx < MAX_OPTIONS; idx++)
        {
            freeWsg(&fcdd->optionImgs[idx]);
        }
    }
    free(fcdd->optionImgs);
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
                    if (evt.button & PB_A)
                    {
                        arrayToStruct(fcdd);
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
            else if (!touches[0].touched && fcdd->touched)
            {
                fcdd->touched = false;
                for (int idx = 0; idx < MAX_OPTIONS; idx++)
                {
                    loadWsg(imgArrs[fcdd->optionSel][idx], &fcdd->optionImgs[idx], true);
                }
            }
            if (touches[1].touched)
            {
                fcdd->state = 1 + touches[1].position / 204;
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
    fcdd->options[FC_OPT_YEAR]     = fcdd->card->years;
    fcdd->options[FC_OPT_ATTENDEE] = fcdd->card->attendeeType;
    fcdd->options[FC_OPT_CARD]     = fcdd->card->cardBG;
    fcdd->options[FC_OPT_TEAM]     = fcdd->card->team;
    fcdd->options[FC_OPT_SHAPE]    = fcdd->f.fairy->shape;
    fcdd->options[FC_OPT_CHARM]    = fcdd->f.fairy->charm;
    fcdd->options[FC_OPT_DECO]     = fcdd->f.fairy->filling;
    fcdd->options[FC_OPT_PEDESTAL] = fcdd->f.fairy->pedestal;
    fcdd->options[FC_OPT_COLOR]    = fcdd->f.fairy->color;
    fcdd->options[FC_OPT_WING]     = fcdd->f.fairy->wing;
    fcdd->options[FC_OPT_BODY]     = fcdd->f.fairy->body;
    fcdd->options[FC_OPT_AURA]     = fcdd->f.fairy->aura;
}

static void arrayToStruct(fcCreationData_t* fcdd)
{
    fcdd->card->years        = fcdd->options[FC_OPT_YEAR];
    fcdd->card->attendeeType = fcdd->options[FC_OPT_ATTENDEE];
    fcdd->card->cardBG       = fcdd->options[FC_OPT_CARD];
    fcdd->card->team         = fcdd->options[FC_OPT_TEAM];
    fcdd->f.fairy->shape     = fcdd->options[FC_OPT_SHAPE];
    fcdd->f.fairy->charm     = fcdd->options[FC_OPT_CHARM];
    fcdd->f.fairy->filling   = fcdd->options[FC_OPT_DECO];
    fcdd->f.fairy->pedestal  = fcdd->options[FC_OPT_PEDESTAL];
    fcdd->f.fairy->color     = fcdd->options[FC_OPT_COLOR];
    fcdd->f.fairy->wing      = fcdd->options[FC_OPT_WING];
    fcdd->f.fairy->body      = fcdd->options[FC_OPT_BODY];
    fcdd->f.fairy->aura      = fcdd->options[FC_OPT_AURA];
}

static void saveFairyToNVS(fcCreationData_t* fcdd)
{
    fcdd->card->initialized = true;
    arrayToStruct(fcdd);
    size_t size = sizeof(fairy_t);
    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_FAIRY], fcdd->f.fairy, size);
    size = sizeof(profileCard_t);
    writeNamespaceNvsBlob(nvsStrs[FC_NAMESPACE], nvsStrs[FC_USER_CARD], fcdd->card, size);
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
    fcFairyAnimate(&fcdd->f, elapsedUs);
    fcDrawFairy(&fcdd->f, TFT_WIDTH / 2 + FAIRY_OFFSET, TFT_HEIGHT / 2 - JAR_HEIGHT, 2, true);
    // Draw options
    int optCenter = (TFT_WIDTH / 4 + (fcdd->tabImgs[0].w + TAB_EXTEND) / 2);
    for (int idx = 0; idx < MAX_OPTIONS; idx++)
    {
        if (fcdd->touched || !fcdd->firstTouch)
        {
            // TODO: Draw touch strip + arrow pointing to it
            int16_t xStart = (fcdd->tabImgs[0].w + TAB_EXTEND) + 2;
            int16_t yStart = TFT_HEIGHT / 2 - 24;
            drawTextWordWrapCentered(font, c555, "Use touch strips on either side to select options!", &xStart, &yStart,
                                     TFT_WIDTH / 2, TFT_HEIGHT);
            break;
        }
        int x_start = optCenter + ((idx % 2 == 1) ? TFT_WIDTH / 8 : -TFT_WIDTH / 8) - fcdd->optionImgs[idx].w / 2;
        int y_start = (TFT_HEIGHT / 4) * (idx / 2) + TFT_HEIGHT / 8 - fcdd->optionImgs[idx].h / 2;
        if (fcdd->optionSel == 3 && fcdd->optionSel == 5)
        {
            drawWsgSimple(&fcdd->optionImgs[idx], x_start, y_start);
        } else if (fcdd->optionSel == 4)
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
    // TODO: Draw right tabs
    // Draw Right tabs
}