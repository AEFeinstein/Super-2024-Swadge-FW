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
#define NUM_ROWS     4
#define NUM_PAGES    3
#define NUM_PER_PAGE 20

#define X_PADDING 40
#define Y_PADDING 40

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
                fcspf->xPos -= 32;
            }
            else if (evt.button & PB_RIGHT)
            {
                fcspf->xPos += 32;
            }
            else if (evt.button & PB_UP)
            {
                fcspf->yPos -= 32;
            }
            else if (evt.button & PB_DOWN)
            {
                fcspf->yPos += 32;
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
    //drawWsgSimple();
}