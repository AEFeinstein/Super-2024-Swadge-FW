//==============================================================================
// Includes
//==============================================================================

#include "fairyDisplay.h"
#include "fairyDraw.h"
#include "swadge.h"
#include "wsgCanvas.h"

//==============================================================================
// Defines
//==============================================================================

#define NUM_COLS      5
#define NUM_PAGES     (FC_MAX_NUM_FAIRIES / 20)
#define X_PADDING     40
#define Y_PADDING     40
#define CURSOR_SPEED  54
#define BUTTON_HEIGHT 32
#define BUTTON_WIDTH  100
#define BUTTON_OFFSET 20
#define SHELF_OFFSET  15
#define BG_NUM_COLS   4
#define BG_NUM_ROWS   4
#define TIMER_MIN     1500000
#define TIMER_MAX     3500000
#define TIMER_1_3     33000
#define TIMER_2_3     67000
#define DIM_CONSTANT \
    43 // Moves from c555 to c444: -36 to reduce blue channel by 1, -6 to reduce green channel, and -1 to reduce red
       // channel. May not be correct channels, but it seems to work.

//==============================================================================
// Consts
//==============================================================================

static const cnfsFileIdx_t uiArrows[] = {
    FC_ORNAMENTAL_ARROW_0_WSG,
    FC_ORNAMENTAL_ARROW_1_WSG,
    FC_ORNAMENTAL_ARROW_2_WSG,
    FC_ORNAMENTAL_ARROW_3_WSG,
};

// WARNING: All of these need to be the same size!
static const cnfsFileIdx_t shelfDay[] = {
    FC_BG_SHELF_DAY_0_WSG,  FC_BG_SHELF_DAY_1_WSG,  FC_BG_SHELF_DAY_2_WSG,  FC_BG_SHELF_DAY_3_WSG,
    FC_BG_SHELF_DAY_4_WSG,  FC_BG_SHELF_DAY_5_WSG,  FC_BG_SHELF_DAY_6_WSG,  FC_BG_SHELF_DAY_7_WSG,
    FC_BG_SHELF_DAY_8_WSG,  FC_BG_SHELF_DAY_9_WSG,  FC_BG_SHELF_DAY_10_WSG, FC_BG_SHELF_DAY_11_WSG,
    FC_BG_SHELF_DAY_12_WSG, FC_BG_SHELF_DAY_13_WSG, FC_BG_SHELF_DAY_14_WSG, FC_BG_SHELF_DAY_15_WSG,
};
static const cnfsFileIdx_t shelfMiddle[] = {
    FC_BG_SHELF_MIDDLE_0_WSG,  FC_BG_SHELF_MIDDLE_1_WSG,  FC_BG_SHELF_MIDDLE_2_WSG,  FC_BG_SHELF_MIDDLE_3_WSG,
    FC_BG_SHELF_MIDDLE_4_WSG,  FC_BG_SHELF_MIDDLE_5_WSG,  FC_BG_SHELF_MIDDLE_6_WSG,  FC_BG_SHELF_MIDDLE_7_WSG,
    FC_BG_SHELF_MIDDLE_8_WSG,  FC_BG_SHELF_MIDDLE_9_WSG,  FC_BG_SHELF_MIDDLE_10_WSG, FC_BG_SHELF_MIDDLE_11_WSG,
    FC_BG_SHELF_MIDDLE_12_WSG, FC_BG_SHELF_MIDDLE_13_WSG, FC_BG_SHELF_MIDDLE_14_WSG, FC_BG_SHELF_MIDDLE_15_WSG,
};
static const cnfsFileIdx_t shelfForeground[] = {
    FC_BG_FORE_0_WSG,  FC_BG_FORE_1_WSG, FC_BG_FORE_2_WSG, FC_BG_FORE_3_WSG,  FC_BG_FORE_4_WSG, FC_BLANK_WSG,
    FC_BLANK_WSG,      FC_BG_FORE_7_WSG, FC_BLANK_WSG,     FC_BLANK_WSG,      FC_BLANK_WSG,     FC_BLANK_WSG,
    FC_BG_FORE_12_WSG, FC_BLANK_WSG,     FC_BLANK_WSG,     FC_BG_FORE_15_WSG,
};
static const cnfsFileIdx_t shelfForegroundBright[] = {
    FC_BG_FORE_BRIGHT_0_WSG,
    FC_BG_FORE_BRIGHT_1_WSG,
    FC_BG_FORE_BRIGHT_2_WSG,
    FC_BG_FORE_BRIGHT_3_WSG,
    FC_BG_FORE_BRIGHT_4_WSG,
    FC_BLANK_WSG,
    FC_BLANK_WSG,
    FC_BG_FORE_BRIGHT_7_WSG,
    FC_BLANK_WSG,
    FC_BLANK_WSG,
    FC_BLANK_WSG,
    FC_BLANK_WSG,
    FC_BG_FORE_BRIGHT_12_WSG,
    FC_BLANK_WSG,
    FC_BLANK_WSG,
    FC_BG_FORE_BRIGHT_15_WSG,
};

//==============================================================================
// Function Definitions
//==============================================================================

static void setFieldPos(fcspField_t* fcspf);

//==============================================================================
// Functions
//==============================================================================

void fcInitSPField(fcspField_t* fcspf, savedProfile_t sps[], int settingVal, bool night)
{
    for (int idx = 0; idx < FC_MAX_NUM_FAIRIES; idx++)
    {
        if (!sps[idx].pCard.initialized)
        {
            fcspf->f[idx].fsp = NULL;
        }
        else
        {
            fcspf->f[idx].fsp = &sps[idx];
        }
    }
    fcspf->bgImgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(shelfDay), sizeof(wsg_t), MALLOC_CAP_8BIT);
    fcspf->fgImgs = (wsg_t*)heap_caps_calloc(ARRAY_SIZE(shelfForeground) * 2, sizeof(wsg_t), MALLOC_CAP_8BIT);
    switch (settingVal)
    {
        case FC_BG_BOOKSHELF:
        default:
        {
            wsgPaletteReset(&fcspf->pal);
            if (night)
            {
                for (int idx = 0; idx < 217; idx++)
                {
                    paletteColor_t col = idx;
                    if (idx == c505 || idx == c550)
                    {
                        // Don't modify the light values
                        continue;
                    }
                    else if (col < DIM_CONSTANT)
                    {
                        col = c000;
                    }
                    else
                    {
                        col -= DIM_CONSTANT;
                    }
                    wsgPaletteSet(&fcspf->pal, idx, col);
                }
            }
            for (int idx = 0; idx < ARRAY_SIZE(shelfMiddle); idx++)
            {
                canvasBlankInit(&fcspf->bgImgs[idx], 140, 120, cTransparent, true);
                canvasDrawSimplePal(&fcspf->bgImgs[idx], shelfDay[idx], 0, 0, &fcspf->pal);
                canvasDrawSimple(&fcspf->bgImgs[idx], shelfMiddle[idx], 0, 0);
                loadWsg(shelfForeground[idx], &fcspf->fgImgs[idx], true);
                loadWsg(shelfForegroundBright[idx], &fcspf->fgImgs[idx + ARRAY_SIZE(shelfForeground)], true);
            }
            break;
        }
    }
    loadWsg(FC_HAND_OPEN_WSG, &fcspf->cursor, true);
    for (int idx = 0; idx < ARRAY_SIZE(uiArrows); idx++)
    {
        loadWsg(uiArrows[idx], &fcspf->arrow[idx], true);
    }
    loadWsg(FC_FAVORITE_FLAG_WSG, &fcspf->flag, true);
    fcspf->cursorX = TFT_WIDTH / 2;
    fcspf->cursorY = TFT_HEIGHT / 2;
    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
    {
        // Fairy WSGs
        fcGenerateFairy(&fcspf->f[idx]);
        // Jar collision
        fcspf->jarRects[idx].height = JAR_HEIGHT;
        fcspf->jarRects[idx].width  = JAR_WIDTH;
        fcspf->jarRects[idx].pos.x  = X_PADDING + (idx % NUM_COLS) * (JAR_WIDTH + X_PADDING - 1);
        fcspf->jarRects[idx].pos.y  = Y_PADDING - SHELF_OFFSET + (idx / NUM_COLS) * (JAR_WIDTH + Y_PADDING - 1);
    }
    fcspf->buttons[0].height = BUTTON_HEIGHT;
    fcspf->buttons[0].width  = BUTTON_WIDTH;
    fcspf->buttons[0].pos.x  = X_PADDING;
    fcspf->buttons[0].pos.y  = (TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT);
    fcspf->buttons[1].height = BUTTON_HEIGHT;
    fcspf->buttons[1].width  = BUTTON_WIDTH + 1; // Pointer far right position is technically not intersecting.
    fcspf->buttons[1].pos.x  = (TFT_WIDTH * 2) - (X_PADDING + BUTTON_WIDTH);
    fcspf->buttons[1].pos.y  = (TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT);
    fcspf->cursorRect.height = fcspf->cursor.h;
    fcspf->cursorRect.width  = fcspf->cursor.w;
    fcspf->scale             = 1;
    fcspf->pageNum           = 0;
    wsgPaletteReset(&fcspf->pal);
    wsgPaletteSet(&fcspf->pal, c505, c331);
}

void fcDeInitSPField(fcspField_t* fcspf)
{
    freeWsg(&fcspf->flag);
    for (int idx = 0; idx < ARRAY_SIZE(uiArrows); idx++)
    {
        freeWsg(&fcspf->arrow[idx]);
    }
    freeWsg(&fcspf->cursor);
    for (int idx = 0; idx < ARRAY_SIZE(shelfForeground); idx++)
    {
        freeWsg(&fcspf->bgImgs[idx]);
        freeWsg(&fcspf->fgImgs[idx]);
        freeWsg(&fcspf->fgImgs[idx + ARRAY_SIZE(shelfForeground)]);
    }
    heap_caps_free(fcspf->bgImgs);
    heap_caps_free(fcspf->fgImgs);
    for (int idx = 0; idx < FC_MAX_NUM_FAIRIES; idx++)
    {
        fcFreeFairyImgs(&fcspf->f[idx]);
    }
}

bool fcRunSPField(fcspField_t* fcspf)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        // Selection
        if (evt.down)
        {
            if (fcspf->drawCard)
            {
                if (evt.button & PB_A)
                {
                    fcspf->f[fcspf->fairyIndex].fsp->pCard.favorite = !fcspf->f[fcspf->fairyIndex].fsp->pCard.favorite;
                    fcspf->update                                   = true;
                    fcspf->favorite                                 = true;
                }
                else
                {
                    fcspf->drawCard = false;
                }
            }
            else if (evt.button & PB_LEFT)
            {
                fcspf->cursorX -= CURSOR_SPEED;
                if (fcspf->cursorX < X_PADDING)
                {
                    if (fcspf->scale == 1)
                    {
                        fcspf->xPos -= X_PADDING - fcspf->cursorX;
                        if (fcspf->xPos < 0)
                        {
                            fcspf->xPos = 0;
                        }
                    }
                    fcspf->cursorX = X_PADDING;
                }
            }
            else if (evt.button & PB_RIGHT)
            {
                fcspf->cursorX += CURSOR_SPEED;
                if (fcspf->cursorX > TFT_WIDTH - X_PADDING)
                {
                    if (fcspf->scale == 1)
                    {
                        fcspf->xPos += fcspf->cursorX - (TFT_WIDTH - X_PADDING);
                        if (fcspf->xPos > TFT_WIDTH)
                        {
                            fcspf->xPos = TFT_WIDTH;
                        }
                    }
                    fcspf->cursorX = TFT_WIDTH - X_PADDING;
                }
            }
            else if (evt.button & PB_UP)
            {
                fcspf->cursorY -= CURSOR_SPEED;
                if (fcspf->cursorY < Y_PADDING)
                {
                    if (fcspf->scale == 1)
                    {
                        fcspf->yPos -= Y_PADDING - fcspf->cursorY;
                        if (fcspf->yPos < 0)
                        {
                            fcspf->yPos = 0;
                        }
                    }
                    fcspf->cursorY = Y_PADDING;
                }
            }
            else if (evt.button & PB_DOWN)
            {
                fcspf->cursorY += CURSOR_SPEED;
                if (fcspf->cursorY > TFT_HEIGHT - Y_PADDING)
                {
                    if (fcspf->scale == 1)
                    {
                        fcspf->yPos += fcspf->cursorY - (TFT_HEIGHT - Y_PADDING);
                        if (fcspf->yPos > TFT_HEIGHT)
                        {
                            fcspf->yPos = TFT_HEIGHT;
                        }
                    }
                    fcspf->cursorY = TFT_HEIGHT - Y_PADDING;
                }
            }
            else if (evt.button & PB_START)
            {
                if (fcspf->scale == 1)
                {
                    fcspf->scale = 2;
                    fcspf->xPos  = 0;
                    fcspf->yPos  = 0;
                }
                else
                {
                    setFieldPos(fcspf);
                }
            }
            else if (evt.button & PB_A)
            {
                if (fcspf->scale == 2)
                {
                    setFieldPos(fcspf);
                    break;
                }
                vec_t temp;
                fcspf->cursorRect.pos.x = fcspf->cursorX + fcspf->xPos;
                fcspf->cursorRect.pos.y = fcspf->cursorY + fcspf->yPos;
                if (rectRectIntersection(fcspf->cursorRect, fcspf->buttons[0], &temp))
                {
                    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                    {
                        fcFreeFairyImgs(&fcspf->f[idx + fcspf->pageNum * NUM_PER_PAGE]);
                    }
                    fcspf->pageNum--;
                    if (fcspf->pageNum < 0)
                    {
                        fcspf->pageNum = NUM_PAGES - 1;
                    }
                    // Regen fairies
                    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                    {
                        // Fairy WSGs
                        fcGenerateFairy(&fcspf->f[idx + fcspf->pageNum * NUM_PER_PAGE]);
                    }
                }
                else if (rectRectIntersection(fcspf->cursorRect, fcspf->buttons[1], &temp))
                {
                    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                    {
                        fcFreeFairyImgs(&fcspf->f[idx + fcspf->pageNum * NUM_PER_PAGE]);
                    }
                    fcspf->pageNum++;
                    if (fcspf->pageNum >= NUM_PAGES)
                    {
                        fcspf->pageNum = 0;
                    }
                    // Regen fairies
                    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                    {
                        // Fairy WSGs
                        fcGenerateFairy(&fcspf->f[idx + fcspf->pageNum * NUM_PER_PAGE]);
                    }
                }
                else
                {
                    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                    {
                        if (rectRectIntersection(fcspf->cursorRect, fcspf->jarRects[idx], &temp))
                        {
                            fcspf->fairyIndex = NUM_PER_PAGE * fcspf->pageNum + idx;
                            fcspf->drawCard   = true;
                        }
                    }
                }
            }
            else if (evt.button & PB_B)
            {
                return true;
            }
        }
    }
    return false;
}

void fcDrawSPField(fcspField_t* fcspf, font_t* font, font_t* halfFont, font_t* smallFont, int64_t elapsedUs)
{
    fcspf->timer += elapsedUs;
    if (fcspf->timer >= fcspf->flickerTimer)
    {
        fcspf->timer -= fcspf->flickerTimer;
        if (fcspf->flicker)
        {
            fcspf->flickerTimer = TIMER_1_3 + (esp_random() % TIMER_2_3);
        }
        else
        {
            fcspf->flickerTimer = TIMER_MIN + (esp_random() % TIMER_MAX);
        }
        fcspf->flicker = !fcspf->flicker;
    }
    if (fcspf->drawCard)
    {
        if (fcspf->f[fcspf->fairyIndex].fsp != NULL)
        {
            nameData_t nd = {0};
            setUsernameFrom32(&nd, fcspf->f[fcspf->fairyIndex].fsp->packedName);
            fcDrawFairyCard(&fcspf->f[fcspf->fairyIndex], smallFont, &nd, elapsedUs);
            if (fcspf->f[fcspf->fairyIndex].fsp->pCard.favorite)
            {
                drawWsgSimple(&fcspf->flag, 31, 31);
            }
            if (!fcspf->favorite)
            {
                drawText(halfFont, c550, "Press 'A' to favorite!", 32, 4);
            }
            return;
        }
        else
        {
            fcspf->drawCard = false;
        }
    }
    // Draw field
    if (fcspf->flicker)
    {
        wsgPaletteSet(&fcspf->pal, c550, c331);
    }
    else
    {
        wsgPaletteSet(&fcspf->pal, c550, c211);
    }
    for (int y = 0; y < BG_NUM_ROWS; y++)
    {
        for (int x = 0; x < BG_NUM_COLS; x++)
        {
            int xPos = ((x * 140) / fcspf->scale) - fcspf->xPos;
            int yPos = ((y * 120) / fcspf->scale) - fcspf->yPos;
            if (fcspf->scale != 1)
            {
                drawWsgPaletteSimpleHalf(&fcspf->bgImgs[(y * 4) + x], xPos, yPos, &fcspf->pal);
            }
            else
            {
                drawWsgPaletteSimple(&fcspf->bgImgs[(y * 4) + x], xPos, yPos, &fcspf->pal);
            }
        }
    }
    // Foreground
    for (int y = 0; y < BG_NUM_ROWS; y++)
    {
        for (int x = 0; x < BG_NUM_COLS; x++)
        {
            int xPos = ((x * 140) / fcspf->scale) - fcspf->xPos;
            int yPos = ((y * 120) / fcspf->scale) - fcspf->yPos;
            int idx  = (y * 4) + x;
            if (fcspf->flicker)
            {
                idx += ARRAY_SIZE(shelfForeground);
            }
            drawWsgSimpleScaled(&fcspf->fgImgs[idx], xPos, yPos, -(fcspf->scale - 1), -(fcspf->scale - 1));
        }
    }
    // Draw fairies
    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
    {
        int x = X_PADDING + (idx % NUM_COLS) * (JAR_WIDTH + X_PADDING - 1);
        int y = Y_PADDING - SHELF_OFFSET + (idx / NUM_COLS) * (JAR_WIDTH + Y_PADDING - 1);
        fcFairyAnimate(&fcspf->f[idx + (NUM_PER_PAGE * fcspf->pageNum)], elapsedUs);
        fcDrawFairy(&fcspf->f[idx + (NUM_PER_PAGE * fcspf->pageNum)], (x / fcspf->scale) - fcspf->xPos,
                    (y / fcspf->scale) - fcspf->yPos, -(fcspf->scale - 1), false);
    }
    // Draw text
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "Page %" PRId16 "/%" PRId16, fcspf->pageNum + 1, NUM_PAGES);
    drawText((fcspf->scale == 2) ? halfFont : font, c550, buffer,
             (TFT_WIDTH - (textWidth(font, buffer) / 2)) / fcspf->scale - fcspf->xPos,
             (TFT_HEIGHT * 2 - 42) / fcspf->scale - fcspf->yPos);
    // Draw buttons
    vec_t temp;
    fcspf->cursorRect.pos.x = fcspf->cursorX + fcspf->xPos;
    fcspf->cursorRect.pos.y = fcspf->cursorY + fcspf->yPos;
    drawWsgSimpleScaled(&fcspf->arrow[(rectRectIntersection(fcspf->cursorRect, fcspf->buttons[0], &temp)) ? 1 : 0],
                        (X_PADDING / fcspf->scale) - fcspf->xPos,
                        (((TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT)) / fcspf->scale) - fcspf->yPos,
                        -(fcspf->scale - 1), -(fcspf->scale - 1));

    drawWsgSimpleScaled(&fcspf->arrow[(rectRectIntersection(fcspf->cursorRect, fcspf->buttons[1], &temp)) ? 3 : 2],
                        (((TFT_WIDTH * 2) - (X_PADDING + BUTTON_WIDTH)) / fcspf->scale) - fcspf->xPos,
                        (((TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT)) / fcspf->scale) - fcspf->yPos,
                        -(fcspf->scale - 1), -(fcspf->scale - 1));
    // Draw cursor
    drawWsgSimple(&fcspf->cursor, fcspf->cursorX, fcspf->cursorY);
    // Tutorials
    // Zoom
    if (fcspf->scale == 1)
    {
        drawText(halfFont, c000, "Pause to zoom", 19, TFT_HEIGHT - (halfFont->height + 3));
        drawText(halfFont, c550, "Pause to zoom", 20, TFT_HEIGHT - (halfFont->height + 4));
    }
    // Favorite
}

//==============================================================================
// Static Functions
//==============================================================================

static void setFieldPos(fcspField_t* fcspf)
{
    fcspf->scale = 1;
    if (fcspf->cursorX >= TFT_WIDTH / 2)
    {
        fcspf->xPos = TFT_WIDTH;
    }
    if (fcspf->cursorY >= TFT_HEIGHT / 2)
    {
        fcspf->yPos = TFT_HEIGHT;
    }
}