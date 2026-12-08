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

//==============================================================================
// Consts
//==============================================================================

const cnfsFileIdx_t tabImages[] = {
    FC_ICON_TAB_WSG,  FC_ICON_JAR_WSG,   FC_ICON_PED_WSG,  FC_ICON_FILLING_WSG, FC_ICON_CHARM_WSG,
    FC_ICON_BODY_WSG, FC_ICON_COLOR_WSG, FC_ICON_WING_WSG, FC_ICON_AURA_WSG,    FC_ICON_ATTENDEE_WSG,
    FC_ICON_TIME_WSG, FC_ICON_CARD_WSG,  FC_ICON_NAME_WSG, FC_ICON_TAB_HI_WSG,
};

//==============================================================================
// Function Definitions
//==============================================================================

// Helper
static void structToArray(fcCreationData_t* fcdd);
static void arrayToStruct(fcCreationData_t* fcdd);
static void saveFairyToNVS(fcCreationData_t* fcdd);
static int menu2DNavigate(buttonEvt_t* evt, int selection, int colLim, int maxVal);

//==============================================================================
// Functions
//==============================================================================

void fcInitCreation(fcCreationData_t* fcdd, fairy_t* fairy, profileCard_t* card)
{
    fcdd->f.fairy = fairy;
    fcdd->card    = card;
    fcdd->tabImgs = heap_caps_calloc(ARRAY_SIZE(tabImages), sizeof(wsg_t), MALLOC_CAP_8BIT);
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        loadWsg(tabImages[idx], &fcdd->tabImgs[idx], true);
    }
    structToArray(fcdd);
}

void fcDeInitCreation(fcCreationData_t* fcdd)
{
    for (int idx = 0; idx < ARRAY_SIZE(tabImages); idx++)
    {
        freeWsg(&fcdd->tabImgs[idx]);
    }
    free(fcdd->tabImgs);
}

bool fcRunCreation(fcCreationData_t* fcdd)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        // Buttons
        if (evt.down)
        {
            fcdd->selection = menu2DNavigate(&evt, fcdd->selection, 2, 8);
            if (evt.button & PB_A)
            {
                saveFairyToNVS(fcdd);
                /* fcdd->displayFairy = true; */
            }
            else if (evt.button & PB_B)
            {
                return true;
            }
        }
    }
    // Touch strip selection
    linearTouch_t touches[2] = {0};
    getTouchLinear(touches, ARRAY_SIZE(touches));
    if (touches[0].touched)
    {
        fcdd->optionSel = touches[0].position >> 7;
    }
    return false;
}

void fcDrawCreation(fcCreationData_t* fcdd, font_t* font)
{
    /*     if (fcdd->displayFairy)
        {
            nameData_t* nd = getSystemUsername();
            fcDrawFairyCard(fcdd->card, fcdd->f.fairy, nd, font);
            fcDrawFairy(&fcdd->f, 100, 160, 0, 0, true);
            return;
        } */
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c445);
    // Draw tabs
    for (int idx = 0; idx < 8; idx++)
    {
        drawWsgSimple(&fcdd->tabImgs[0], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        drawWsgSimple(&fcdd->tabImgs[idx + 1], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        if (fcdd->optionSel == idx)
        {
            drawWsgSimple(&fcdd->tabImgs[13], 0, TAB_VERT_OFF + idx * fcdd->tabImgs[0].h);
        }
    }
    drawLineFast(TFT_WIDTH / 2, 0, TFT_WIDTH / 2, TFT_HEIGHT, c000);
    // Draw Fairy/bottle
    fcDrawFairy(&fcdd->f, TFT_WIDTH / 2 + FAIRY_OFFSET, TFT_HEIGHT / 2 - JAR_HEIGHT, 0, 0, 2, true);

    /* drawText(font, c444, fcOptionTypes[fcdd->optionSelection], 12, 32);
    switch (fcdd->optionSelection)
    {
        case FC_OPT_YEAR:
        {
            char buffer[32];
            if (fcdd->options[fcdd->optionSelection] == 15)
            {
                snprintf(buffer, sizeof(buffer) - 1, "15+");
            }
            else
            {
                snprintf(buffer, sizeof(buffer) - 1, "%" PRId16, fcdd->options[fcdd->optionSelection] + 1);
            }
            drawText(font, c555, buffer, 12, 64);
            break;
        }
        case FC_OPT_ATTENDEE:
        {
            drawText(font, c555, fcAttendeeText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_CARD:
        {
            drawText(font, c555, fcCardText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_TEAM:
        {
            drawText(font, c555, fcTeamText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_SHAPE:
        {
            drawText(font, c555, fcShapeText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_CHARM:
        {
            drawText(font, c555, fcCharmText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_DECO:
        {
            drawText(font, c555, fcDecoText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_PEDESTAL:
        {
            drawText(font, c555, fcPedestalText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_COLOR:
        {
            drawText(font, c555, fcColorsText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_WING:
        {
            drawText(font, c555, fcWingText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_BODY:
        {
            drawText(font, c555, fcBodyText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        case FC_OPT_AURA:
        {
            drawText(font, c555, fcAuraText[fcdd->options[fcdd->optionSelection]], 12, 64);
            break;
        }
        default:
        {
            break;
        }
    }
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "Option Idx: %" PRId16, fcdd->optionSelection);
    drawText(font, c055, buffer, 12, TFT_HEIGHT - 60);
    snprintf(buffer, sizeof(buffer) - 1, "Option Setting: %" PRId16, fcdd->options[fcdd->optionSelection]);
    drawText(font, c055, buffer, 12, TFT_HEIGHT - 40);
    drawText(font, c550, "Press A to save", 12, TFT_HEIGHT - 20); */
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