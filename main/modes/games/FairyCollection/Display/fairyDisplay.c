//==============================================================================
// Includes
//==============================================================================

#include "fairyDisplay.h"
#include "fairyDraw.h"
#include "swadge.h"

//==============================================================================
// Defines
//==============================================================================

#define NUM_COLS     5
//#define NUM_ROWS     4
//#define NUM_PAGES    3
#define NUM_PER_PAGE 20

#define X_PADDING 40
#define Y_PADDING 40

#define CURSOR_SPEED 32

//==============================================================================
// Functions
//==============================================================================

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
                    if(fcspf->xPos > TFT_WIDTH)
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
                    if(fcspf->yPos > TFT_HEIGHT)
                    {
                        fcspf->yPos = TFT_HEIGHT;
                    }
                    fcspf->cursorY = TFT_HEIGHT - Y_PADDING;
                }
            }
            else if (evt.button & PB_A)
            {
                // TODO: Find whats under the cursor, act accordingly
                // - Nothing: Do nothing
                // - Fairy: draw card
                // - Fwd/back buttons: Go to a different page
                fcspf->drawCard = true;
            }
            else if (evt.button & PB_B)
            {
                return true;
            }
        }
    }
    return false;
}

void fcDrawSPField(fcspField_t* fcspf, font_t* font, int64_t elapsedUs)
{
    if (fcspf->drawCard)
    {
        nameData_t nd = {0};
        setUsernameFrom32(&nd, fcspf->spFairies[fcspf->fairyIndex].packedName);
        fcspf->f->fairy = &fcspf->spFairies[fcspf->fairyIndex].fairy;
        fcDrawFairyCard(&fcspf->spFairies[fcspf->fairyIndex].pCard, &fcspf->spFairies[fcspf->fairyIndex].fairy, &nd,
                        font);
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
        fcDrawFairy(&fcspf->f[idx + (NUM_PER_PAGE * fcspf->pageNum)], x - fcspf->xPos, y - fcspf->yPos, 0, 0, false);
    }
    // Draw cursor
    drawWsgSimple(&fcspf->cursor, fcspf->cursorX, fcspf->cursorY);
}