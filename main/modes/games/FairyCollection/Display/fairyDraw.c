//==============================================================================
// Includes
//==============================================================================

#include "fairyDraw.h"

// C
#include <stdio.h>

// ESP
#include "esp_random.h"

// Swadge
#include "fill.h"
#include "fs_wsg.h"
#include "memory.h"
#include "nameList.h"
#include "shapes.h"
#include "trigonometry.h"
#include "wsgCanvas.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    FC_IMG_LAYER_BG,
    FC_IMG_LAYER_FAIRY,
    FC_IMG_LAYER_JAR,
} fcLayer_t;

//==============================================================================
// Function Declarions
//==============================================================================

void setupPalette(wsgPalette_t* pal, fairy_t* fairy);

//==============================================================================
// Functions
//==============================================================================

void fcGenerateFairyBGImage(fairy_t* fairy, wsg_t* wsg)
{
    if (wsg->w != 0)
    {
        freeWsg(wsg);
    }
    canvasBlankInit(wsg, JAR_WIDTH, JAR_HEIGHT, cTransparent, true);
    // - Aura
    if (fairy->aura != 0)
    {
        canvasDrawSimple(wsg, fcAuraImages[fairy->aura], 0, BOTTLE_OFFSET);
    }
    // - Pedestal
    if (fairy->pedestal == FC_PED_PARCHEMENT || fairy->pedestal == FC_PED_PLATE)
    {
        canvasDrawSimple(wsg, fcPedestalImages[fairy->pedestal], 0, PED_OFFSET - 8);
    }
    else
    {
        canvasDrawSimple(wsg, fcPedestalImages[fairy->pedestal], 0, PED_OFFSET);
    }
}

void fcGenerateFairyImage(fairy_t* fairy, wsg_t* wsg)
{
    // Free old image if it exists
    if (wsg->w != 0)
    {
        freeWsg(wsg);
    }
    canvasBlankInit(wsg, FAIRY_WIDTH, FAIRY_HEIGHT, cTransparent, true);
    // - Wings
    if (fairy->wing != 0)
    {
        canvasDrawSimple(wsg, fcWingImages[fairy->wing], 0, 0);
    }
    // - Ball/Color
    wsgPalette_t pal;
    setupPalette(&pal, fairy);
    canvasDrawSimplePal(wsg, fcBodyImage[fairy->body], 8, 8, &pal);
}

void fcGenerateBottleImage(fairy_t* fairy, wsg_t* wsg)
{
    if (wsg->w != 0)
    {
        freeWsg(wsg);
    }
    canvasBlankInit(wsg, JAR_WIDTH, JAR_HEIGHT, cTransparent, true);
    // - Jar
    canvasDrawSimple(wsg, fcJarImages[fairy->shape], 0, BOTTLE_OFFSET);
    // - Charm
    canvasDrawSimple(wsg, FC_CORK_WSG, 23, 8);
    canvasDrawSimple(wsg, fcCharmImages[fairy->charm], 24, 0);
    // - Decoration
    if (fairy->filling != 0)
    {
        canvasDrawSimple(wsg, fcDecoImages[fairy->filling], 0, BOTTLE_OFFSET);
    }
}

void fcFairyAnimate(fairyWsg_t* f, int64_t elapsedUs)
{
    if (!f->animInit)
    {
        // Initialize some vars
        // 1-5 seconds per full rotation
        f->xAng     = esp_random() % 360;
        f->xMax     = esp_random() % 3;
        f->xStep    = (1000000 + (esp_random() % 4000000)) / 360;
        f->yAng     = esp_random() % 360;
        f->yMax     = esp_random() % 3;
        f->yStep    = (1000000 + (esp_random() % 4000000)) / 360;
        f->animInit = true;
    }
    // Otherwise, animate
    // X
    f->xAccum += elapsedUs;
    while (f->xAccum >= f->xStep)
    {
        f->xAccum -= f->xStep;
        f->xAng++;
        if (f->xAng >= 360)
        {
            f->xAng = 0;
        }
        f->x = (getSin1024(f->xAng) * f->xMax) >> 10;
    }
    // y
    f->yAccum += elapsedUs;
    while (f->yAccum >= f->yStep)
    {
        f->yAccum -= f->yStep;
        f->yAng++;
        if (f->yAng >= 360)
        {
            f->yAng = 0;
        }
        f->y = (getSin1024(f->yAng) * f->yMax) >> 10;
    }
}

void fcDrawFairy(fairyWsg_t* f, int x, int y, int scale, bool regenerate)
{
    if (f->fairy == NULL)
    {
        fairy_t fairy = {.pedestal = FC_PED_WOOD, .aura = FC_AURA_NONE};
        fcGenerateFairyBGImage(&fairy, &f->imgs[FC_IMG_LAYER_BG]);
        drawWsgSimple(&f->imgs[FC_IMG_LAYER_BG], x, y);
        return;
    }
    if (regenerate)
    {
        fcGenerateFairyBGImage(f->fairy, &f->imgs[FC_IMG_LAYER_BG]);
        fcGenerateFairyImage(f->fairy, &f->imgs[FC_IMG_LAYER_FAIRY]);
        fcGenerateBottleImage(f->fairy, &f->imgs[FC_IMG_LAYER_JAR]);
    }
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_BG], x, y, scale - 1, scale - 1);
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_FAIRY], x + (f->x + 12) * scale, y + (f->y + 33) * scale, scale - 1,
                        scale - 1);
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_JAR], x, y, scale - 1, scale - 1);
}

void fcDrawFairyCard(profileCard_t* card, fairy_t* fairy, nameData_t* nd, font_t* font)
{
    // TODO:
    // Don't draw bg, use whatever is left in buffer
    // Draw card
    // Draw Fairy in top corner
    // Draw text
    // - Color team text appropriately
    // - Years attended
    // - Attendee type
    // - Username
    // If uninitialized, only draw a jar

    // FIXME: Draw some things animating
    // FIXME: Just drawing all of the text until graphics are around
    // Card
    fillDisplayArea(0, 0, 280, 240, c111);

// Draw crad from rects
#define CARD_X           30
#define CARD_Y           16
#define CARD_LENGTH      220
#define CARD_HEIGHT      180
#define CARD_BUFFER_SIDE 10
#define CARD_BUFFER_TOP  16
#define CARD_USER_X_OFF  8 // Not what emily posted
#define CARD_USER_WIDTH  130
#define CARD_USER_HEIGHT 16
#define CARD_USER_BUFFER 0
#define CARD_SEEN_HEIGHT 32

    drawRectFilled(CARD_X, CARD_Y, CARD_X + CARD_LENGTH, CARD_Y + CARD_HEIGHT, c544);
    drawRect(CARD_X + CARD_BUFFER_SIDE, CARD_Y + CARD_BUFFER_TOP, CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH,
             CARD_Y + CARD_BUFFER_TOP + JAR_HEIGHT, c553);
    drawRect(CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF, CARD_Y + CARD_BUFFER_TOP,
             CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF + CARD_USER_WIDTH,
             CARD_Y + CARD_BUFFER_TOP + CARD_USER_HEIGHT, c553);
    drawRect(CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF,
             CARD_Y + CARD_BUFFER_TOP + CARD_USER_HEIGHT + CARD_USER_BUFFER,
             CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF + CARD_USER_WIDTH,
             CARD_Y + CARD_BUFFER_TOP + CARD_USER_HEIGHT + CARD_USER_BUFFER + CARD_SEEN_HEIGHT, c553);
    drawRect(CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF,
             CARD_Y + CARD_BUFFER_TOP + CARD_USER_HEIGHT + CARD_USER_BUFFER,
             CARD_X + CARD_BUFFER_SIDE + JAR_WIDTH + CARD_USER_X_OFF + CARD_USER_WIDTH,
             CARD_Y + CARD_BUFFER_TOP + CARD_USER_HEIGHT + CARD_USER_BUFFER + CARD_SEEN_HEIGHT, c553);

    /* char buffer[64];
    // Name
    snprintf(buffer, sizeof(buffer) - 1, "Username: %s", nd->nameBuffer);
    drawText(font, c555, buffer, 12, 12);
    // Years attended
    if (card->years == 15)
    {
        snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_YEAR], "15+");
    }
    else
    {
        snprintf(buffer, sizeof(buffer) - 1, "%s %" PRId16, fcOptionTypes[FC_OPT_YEAR], card->years + 1);
    }
    drawText(font, c555, buffer, 12, 24);
    // Attendee
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_ATTENDEE], fcAttendeeText[card->attendeeType]);
    drawText(font, c555, buffer, 12, 36);
    // Card
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_CARD], fcCardText[card->cardBG]);
    drawText(font, c555, buffer, 12, 48);
    // Team
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_TEAM], fcTeamText[card->team]);
    paletteColor_t col = c555;
    switch (card->team)
    {
        case FC_RED:
        {
            col = c500;
            break;
        }
        case FC_YELLOW:
        {
            col = c550;
            break;
        }
        case FC_BLUE:
        {
            col = c005;
            break;
        }
    }
    drawText(font, col, buffer, 12, 60);
    // Shape
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_SHAPE], fcShapeText[fairy->shape]);
    drawText(font, c555, buffer, 12, 72);
    // Charm
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_CHARM], fcCharmText[fairy->charm]);
    drawText(font, c555, buffer, 12, 84);
    // Filling
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_DECO], fcDecoText[fairy->filling]);
    drawText(font, c555, buffer, 12, 96);
    // Pedestal
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_PEDESTAL], fcPedestalText[fairy->pedestal]);
    drawText(font, c555, buffer, 12, 108);
    // Colors
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_COLOR], fcColorsText[fairy->color]);
    drawText(font, c555, buffer, 12, 120);
    // Wing
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_WING], fcWingText[fairy->wing]);
    drawText(font, c555, buffer, 12, 132);
    // Ball
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_BODY], fcBodyText[fairy->body]);
    drawText(font, c555, buffer, 12, 144);
    // Aura
    snprintf(buffer, sizeof(buffer) - 1, "%s %s", fcOptionTypes[FC_OPT_AURA], fcAuraText[fairy->aura]);
    drawText(font, c555, buffer, 12, 156);
    // If Uninitialized, note it
    // Print time since last seen */
}

//==============================================================================
// Static Functions
//==============================================================================

void setupPalette(wsgPalette_t* pal, fairy_t* fairy)
{
    paletteColor_t old[4] = {c111, c222, c333, c444};
    paletteColor_t new[4];
    wsgPaletteReset(pal);
    switch (fairy->color)
    {
        case FC_COL_PINK:
        {
            new[0] = c312;
            new[1] = c423;
            new[2] = c534;
            new[3] = c555;
            break;
        }
        case FC_COL_RED:
        {
            new[0] = c211;
            new[1] = c311;
            new[2] = c411;
            new[3] = c555;
            break;
        }
        case FC_COL_BLUE:
        {
            new[0] = c113;
            new[1] = c224;
            new[2] = c335;
            new[3] = c555;
            break;
        }
        case FC_COL_GREEN:
        {
            new[0] = c020;
            new[1] = c030;
            new[2] = c040;
            new[3] = c454;
            break;
        }
        case FC_COL_YELLOW:
        {
            new[0] = c330;
            new[1] = c440;
            new[2] = c550;
            new[3] = c555;
            break;
        }
        case FC_COL_PURPLE:
        {
            new[0] = c203;
            new[1] = c304;
            new[2] = c405;
            new[3] = c545;
            break;
        }
        case FC_COL_ORANGE:
        {
            new[0] = c310;
            new[1] = c420;
            new[2] = c530;
            new[3] = c555;
            break;
        }
        default:
        {
            memcpy(new, old, 4);
            break;
        }
    }
    wsgPaletteSetGroup(pal, old, new, 4);
}