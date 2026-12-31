//==============================================================================
// Includes
//==============================================================================

#include "fairyDraw.h"

// C
#include <stdio.h>
#include <sys/time.h>

// ESP
#include "esp_random.h"
#include <time.h>

// Swadge
#include "fill.h"
#include "fs_wsg.h"
#include "memory.h"
#include "nameList.h"
#include "shapes.h"
#include "trigonometry.h"
#include "wsgCanvas.h"

//==============================================================================
// Defines
//==============================================================================

#define CARD_CORNER     30
#define NAME_BOX_CORNER (10 + CARD_CORNER)
#define FAIRY_OFFSET    (CARD_CORNER + 33)
#define NAME_BOX_WIDTH  100
#define TEAM_BOX_TOP    143
#define TEAM_BOX_HEIGHT 27
#define TEXT_OFFSET     23
#define TEXT_BOX_OFFSET 84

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
// Function Declarations
//==============================================================================

void setupPalette(wsgPalette_t* pal, fairy_t* fairy);
void genNullFairy(drawFairy_t* f);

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
    if (fairy->pedestal == FC_PED_PARCHMENT || fairy->pedestal == FC_PED_PLATE)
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
    canvasDrawSimplePal(wsg, fcBodyImage[fairy->body], 12, 12, &pal);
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

void fcGenerateFairy(drawFairy_t* f)
{
    if (f->fsp == NULL)
    {
        genNullFairy(f);
        return;
    }
    loadWsg(fcCardImages[f->fsp->pCard.cardBG], &f->cardImg, true);
    fcGenerateFairyBGImage(&f->fsp->fairy, &f->imgs[FC_IMG_LAYER_BG]);
    fcGenerateFairyImage(&f->fsp->fairy, &f->imgs[FC_IMG_LAYER_FAIRY]);
    fcGenerateBottleImage(&f->fsp->fairy, &f->imgs[FC_IMG_LAYER_JAR]);
}

void fcGenerateRandomFairy(drawFairy_t* df)
{
    df->fsp->fairy.aura     = esp_random() % 8;
    df->fsp->fairy.body     = esp_random() % 8;
    df->fsp->fairy.charm    = esp_random() % 8;
    df->fsp->fairy.color    = esp_random() % 8;
    df->fsp->fairy.filling  = esp_random() % 8;
    df->fsp->fairy.pedestal = esp_random() % 8;
    df->fsp->fairy.shape    = esp_random() % 8;
    df->fsp->fairy.wing     = esp_random() % 8;
    fcGenerateFairy(df);
}

void fcFreeFairyImgs(drawFairy_t* f)
{
    freeWsg(&f->cardImg);
    freeWsg(&f->imgs[0]);
    freeWsg(&f->imgs[1]);
    freeWsg(&f->imgs[2]);
}

void fcFairyAnimate(drawFairy_t* f, int64_t elapsedUs)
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

void fcDrawFairy(drawFairy_t* f, int x, int y, int scale, bool regenerate)
{
    if (f->fsp == NULL)
    {
        genNullFairy(f);
        drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_BG], x, y, scale, scale);
        return;
    }
    if (regenerate)
    {
        fcGenerateFairy(f);
    }
    // Scale: 0 means don't change
    //        1 means double in size
    //       -1 means halve
    int fairyX;
    int fairyY;
    if (scale < 0)
    {
        fairyX = x + ((f->x + 12) >> -scale);
        fairyY = y + ((f->y + 33) >> -scale);
    }
    else
    {
        fairyX = x + ((f->x + 12) << scale);
        fairyY = y + ((f->y + 33) << scale);
    }
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_BG], x, y, scale, scale);
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_FAIRY], fairyX, fairyY, scale, scale);
    drawWsgSimpleScaled(&f->imgs[FC_IMG_LAYER_JAR], x, y, scale, scale);
}

void fcDrawFairyCard(drawFairy_t* f, font_t* font, nameData_t* nd, int64_t elapsedUs)
{
    drawWsgSimple(&f->cardImg, CARD_CORNER, CARD_CORNER);

    // Name
    setUsernameFrom32(nd, f->fsp->packedName);
    paletteColor_t textCol = c555;
    if (f->fsp->pCard.cardBG == FC_CARD_BIG_BUG || f->fsp->pCard.cardBG == FC_CARD_ZELDAMAP
        || f->fsp->pCard.cardBG == FC_CARD_URINAL || f->fsp->pCard.cardBG == FC_CARD_BEAN_CATCH
        || f->fsp->pCard.cardBG == FC_CARD_BOMBADEETLE || f->fsp->pCard.cardBG == FC_CARD_GAYLORD)
    {
        textCol = c000;
    }
    drawText(font, textCol, nd->nameBuffer,
             NAME_BOX_CORNER + 1 + (NAME_BOX_WIDTH - textWidth(font, nd->nameBuffer) / 2), NAME_BOX_CORNER + 1);

    // Fairy
    fcDrawFairy(f, NAME_BOX_CORNER, FAIRY_OFFSET, 0, false);

    // Team
    paletteColor_t colorBG, colorText;
    char buffer[32];
    bool set = false;
    switch (f->fsp->pCard.team)
    {
        case FC_BLUE:
        {
            colorBG   = c003;
            colorText = c445;
            set       = true;
            break;
        }
        case FC_GREEN:
        {
            colorBG   = c030;
            colorText = c454;
            set       = true;
            break;
        }
        case FC_RED:
        {
            colorBG   = c300;
            colorText = c544;
            set       = true;
            break;
        }
        default:
        {
            break;
        }
    }
    if (set)
    {
        drawRectFilled(NAME_BOX_CORNER, TEAM_BOX_TOP + CARD_CORNER, NAME_BOX_CORNER + JAR_WIDTH,
                       TEAM_BOX_TOP + font->height + 2 + CARD_CORNER, colorText);
        drawRectFilled(NAME_BOX_CORNER, TEAM_BOX_TOP + CARD_CORNER + font->height + 2, NAME_BOX_CORNER + JAR_WIDTH,
                       TEAM_BOX_TOP + TEAM_BOX_HEIGHT + CARD_CORNER, colorBG);
        snprintf(buffer, sizeof(buffer) - 1, "Team");
        drawText(font, colorBG, buffer, NAME_BOX_CORNER + 1, TEAM_BOX_TOP + 1 + CARD_CORNER);
        switch (f->fsp->pCard.team)
        {
            case FC_BLUE:
            {
                snprintf(buffer, sizeof(buffer) - 1, "Blue");
                break;
            }
            case FC_RED:
            {
                snprintf(buffer, sizeof(buffer) - 1, "Red");
                break;
            }
            case FC_GREEN:
            default:
            {
                snprintf(buffer, sizeof(buffer) - 1, "Green");
                break;
            }
        }
        drawText(font, colorText, buffer, NAME_BOX_CORNER + JAR_WIDTH - (1 + textWidth(font, buffer)),
                 169 + CARD_CORNER - (1 + font->height));
    }

    // Time since last seen:
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t seconds  = tv.tv_sec - f->fsp->timeOfPacket;
    struct tm* time = gmtime(&seconds);
    if (f->fsp->timeOfPacket == 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "This is you!");
    }
    else if (time->tm_year > 70)
    {
        snprintf(buffer, sizeof(buffer) - 1, "Seen %d yrs ago", time->tm_year);
    }
    else if (time->tm_yday > 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "Seen %d dys ago", time->tm_yday);
    }
    else if (time->tm_hour > 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "Seen %d hrs ago", time->tm_hour);
    }
    else if (time->tm_min > 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "Seen %d mns ago", time->tm_min);
    }
    else
    {
        snprintf(buffer, sizeof(buffer) - 1, "Seen seconds ago");
    }
    drawText(font, textCol, buffer, CARD_CORNER + TEXT_BOX_OFFSET + 1, CARD_CORNER + 10 + TEXT_OFFSET * 1 + 1);

    // Attendee type
    snprintf(buffer, sizeof(buffer) - 1, "%s", fcAttendeeText[f->fsp->pCard.attendeeType]);
    drawText(font, textCol, buffer, CARD_CORNER + TEXT_BOX_OFFSET + 1, CARD_CORNER + 10 + TEXT_OFFSET * 2 + 1);

    // Attendee years
    if (f->fsp->pCard.years == FC_NUM_YEAR_OPTIONS - 1)
    {
        snprintf(buffer, sizeof(buffer) - 1, "Num Years: 15+");
    }
    else if (f->fsp->pCard.years == 0)
    {
        snprintf(buffer, sizeof(buffer) - 1, "First timer!");
    }
    else
    {
        snprintf(buffer, sizeof(buffer) - 1, "Num Years: %" PRId16, f->fsp->pCard.years);
    }
    drawText(font, textCol, buffer, CARD_CORNER + TEXT_BOX_OFFSET + 1, CARD_CORNER + 10 + TEXT_OFFSET * 3 + 1);
    // Draw trophy score
    drawText(font, textCol, "Trophy score:", CARD_CORNER + 85, CARD_CORNER + 103);
    snprintf(buffer, sizeof(buffer) - 1, "%d", f->fsp->totalScore);
    drawText(font, textCol, buffer, CARD_CORNER + 85, CARD_CORNER + 119);

    // Draw last trophy earned
    drawText(font, textCol, "Last trophy won:", CARD_CORNER + 85, CARD_CORNER + 135);
    const trophyData_t* td = unpackTrophy(f->fsp->pt);
    f->xAccum += elapsedUs;
    int32_t timer = (int32_t)f->xAccum;
    drawTextMarquee(font, textCol, td->title, CARD_CORNER + 85, CARD_CORNER + 151, CARD_CORNER + 209, &timer);
    f->xAccum = timer;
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

void genNullFairy(drawFairy_t* f)
{
    fairy_t fairy = {.pedestal = FC_PED_WOOD, .aura = FC_AURA_NONE};
    fcGenerateFairyBGImage(&fairy, &f->imgs[FC_IMG_LAYER_BG]);
}