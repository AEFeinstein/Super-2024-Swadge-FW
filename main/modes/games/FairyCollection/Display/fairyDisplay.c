//==============================================================================
// Includes
//==============================================================================

#include "fairyDisplay.h"
#include "fairyDraw.h"
#include "swadge.h"

//==============================================================================
// Defines
//==============================================================================

#define NUM_COLS 5
// #define NUM_ROWS     4
#define NUM_PAGES     3
#define X_PADDING     40
#define Y_PADDING     40
#define CURSOR_SPEED  32
#define BUTTON_HEIGHT 32
#define BUTTON_WIDTH  100
#define BUTTON_OFFSET 20

//==============================================================================
// Functions
//==============================================================================

// TODO: Split into background/middleground
static const cnfsFileIdx_t shelfImgs[] = {
    SHELF_BACKGROUND_0_WSG,  SHELF_BACKGROUND_1_WSG,  SHELF_BACKGROUND_2_WSG,  SHELF_BACKGROUND_3_WSG,
    SHELF_BACKGROUND_4_WSG,  SHELF_BACKGROUND_5_WSG,  SHELF_BACKGROUND_6_WSG,  SHELF_BACKGROUND_7_WSG,
    SHELF_BACKGROUND_8_WSG,  SHELF_BACKGROUND_9_WSG,  SHELF_BACKGROUND_10_WSG, SHELF_BACKGROUND_11_WSG,
    SHELF_BACKGROUND_12_WSG, SHELF_BACKGROUND_13_WSG, SHELF_BACKGROUND_14_WSG, SHELF_BACKGROUND_15_WSG,
};

//==============================================================================
// Functions
//==============================================================================

void fcInitSPField(fcspField_t* fcspf, int settingVal)
{
    fcspf->bgImgs = (wsg_t*)heap_caps_calloc(16, sizeof(wsg_t), MALLOC_CAP_8BIT);
    // TODO: Add more backgrounds
    // TODO: Add in time based backgrounds
    // TODO: Split backgrounds into back- and middle-ground
    switch (settingVal)
    {
        case FC_BG_BOOKSHELF:
        default:
        {
            for (int idx = 0; idx < 16; idx++)
            {
                loadWsg(shelfImgs[idx], &fcspf->bgImgs[idx], true);
            }
            break;
        }
    }
    loadWsg(FC_HAND_OPEN_WSG, &fcspf->cursor, true);
    fcspf->cursorX = TFT_WIDTH / 2;
    fcspf->cursorY = TFT_HEIGHT / 2;
    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
    {
        fcspf->jarRects[idx].height = JAR_HEIGHT;
        fcspf->jarRects[idx].width  = JAR_WIDTH;
        fcspf->jarRects[idx].pos.x  = X_PADDING + (idx % NUM_COLS) * (JAR_WIDTH + X_PADDING - 1);
        fcspf->jarRects[idx].pos.y  = Y_PADDING + (idx / NUM_COLS) * (JAR_WIDTH + Y_PADDING - 1);
    }
    fcspf->buttons[0].height = BUTTON_HEIGHT;
    fcspf->buttons[0].width  = BUTTON_WIDTH;
    fcspf->buttons[0].pos.x  = X_PADDING;
    fcspf->buttons[0].pos.y  = (TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT);
    fcspf->buttons[1].height = BUTTON_HEIGHT;
    fcspf->buttons[1].width  = BUTTON_WIDTH;
    fcspf->buttons[1].pos.x  = (TFT_WIDTH * 2) - (X_PADDING + BUTTON_WIDTH);
    fcspf->buttons[1].pos.y  = (TFT_HEIGHT * 2) - (BUTTON_OFFSET + BUTTON_HEIGHT);
    fcspf->cursorRect.height = fcspf->cursor.h;
    fcspf->cursorRect.width  = fcspf->cursor.w;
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
                fcspf->drawCard = false;
            }
            else if (evt.button & PB_LEFT)
            {
                fcspf->cursorX -= CURSOR_SPEED;
                if (fcspf->cursorX < X_PADDING)
                {
                    fcspf->xPos -= X_PADDING - fcspf->cursorX;
                    if (fcspf->xPos < 0)
                    {
                        fcspf->xPos = 0;
                    }
                    fcspf->cursorX = X_PADDING;
                }
            }
            else if (evt.button & PB_RIGHT)
            {
                fcspf->cursorX += CURSOR_SPEED;
                if (fcspf->cursorX > TFT_WIDTH - X_PADDING)
                {
                    fcspf->xPos += fcspf->cursorX - (TFT_WIDTH - X_PADDING);
                    if (fcspf->xPos > TFT_WIDTH)
                    {
                        fcspf->xPos = TFT_WIDTH;
                    }
                    fcspf->cursorX = TFT_WIDTH - X_PADDING;
                }
            }
            else if (evt.button & PB_UP)
            {
                fcspf->cursorY -= CURSOR_SPEED;
                if (fcspf->cursorY < Y_PADDING)
                {
                    fcspf->yPos -= Y_PADDING - fcspf->cursorY;
                    if (fcspf->yPos < 0)
                    {
                        fcspf->yPos = 0;
                    }
                    fcspf->cursorY = Y_PADDING;
                }
            }
            else if (evt.button & PB_DOWN)
            {
                fcspf->cursorY += CURSOR_SPEED;
                if (fcspf->cursorY > TFT_HEIGHT - Y_PADDING)
                {
                    fcspf->yPos += fcspf->cursorY - (TFT_HEIGHT - Y_PADDING);
                    if (fcspf->yPos > TFT_HEIGHT)
                    {
                        fcspf->yPos = TFT_HEIGHT;
                    }
                    fcspf->cursorY = TFT_HEIGHT - Y_PADDING;
                }
            }
            else if (evt.button & PB_A)
            {
                vec_t temp;
                fcspf->cursorRect.pos.x = fcspf->cursorX + fcspf->xPos;
                fcspf->cursorRect.pos.y = fcspf->cursorY + fcspf->yPos;
                for (int idx = 0; idx < NUM_PER_PAGE; idx++)
                {
                    if (rectRectIntersection(fcspf->cursorRect, fcspf->jarRects[idx], &temp))
                    {
                        fcspf->fairyIndex = NUM_PER_PAGE * fcspf->pageNum + idx;
                        fcspf->drawCard   = true;
                    }
                }
                if (rectRectIntersection(fcspf->cursorRect, fcspf->buttons[0], &temp))
                {
                    fcspf->pageNum--;
                    if (fcspf->pageNum < 0)
                    {
                        fcspf->pageNum = NUM_PAGES - 1;
                    }
                }
                if (rectRectIntersection(fcspf->cursorRect, fcspf->buttons[1], &temp))
                {
                    fcspf->pageNum++;
                    if (fcspf->pageNum >= NUM_PAGES)
                    {
                        fcspf->pageNum = 0;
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

void fcDrawSPField(fcspField_t* fcspf, font_t* font, font_t* smallFont, int64_t elapsedUs)
{
    if (fcspf->drawCard)
    {
        nameData_t nd = {0};
        setUsernameFrom32(&nd, fcspf->spFairies[fcspf->fairyIndex].packedName);
        fcspf->f->fairy = &fcspf->spFairies[fcspf->fairyIndex].fairy;
        fcDrawFairyCard(&fcspf->spFairies[fcspf->fairyIndex].pCard, &fcspf->spFairies[fcspf->fairyIndex].fairy, &nd,
                        smallFont);
        return;
    }
    // Draw field
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            drawWsgSimple(&fcspf->bgImgs[(y * 4) + x], (x * 140) - fcspf->xPos, (y * 120) - fcspf->yPos);
        }
    }
    // Draw fairies
    for (int idx = 0; idx < NUM_PER_PAGE; idx++)
    {
        int x = X_PADDING + (idx % NUM_COLS) * (JAR_WIDTH + X_PADDING - 1);
        int y = Y_PADDING + (idx / NUM_COLS) * (JAR_WIDTH + Y_PADDING - 1);
        fcFairyAnimate(&fcspf->f[idx + (NUM_PER_PAGE * fcspf->pageNum)], elapsedUs);
        fcDrawFairy(&fcspf->f[idx + (NUM_PER_PAGE * fcspf->pageNum)], x - fcspf->xPos, y - fcspf->yPos,1, false);
    }
    // Draw text
    char buffer[32];
    snprintf(buffer, sizeof(buffer) - 1, "Page %" PRId16 "/%" PRId16, fcspf->pageNum + 1, NUM_PAGES);
    drawText(font, c550, buffer, (TFT_WIDTH - (textWidth(font, buffer) / 2)) - fcspf->xPos,
             (TFT_HEIGHT * 2 - 42) - fcspf->yPos);
    // TODO: Draw buttons
    // Draw cursor
    drawWsgSimple(&fcspf->cursor, fcspf->cursorX, fcspf->cursorY);
}