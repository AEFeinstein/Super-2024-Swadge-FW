//==============================================================================
// Includes
//==============================================================================

#include "ray_final_pic.h"

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Draw the foreground for the finalPic screen and run the timer
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayFinalPicRender(ray_t* ray, uint32_t elapsedUs)
{
    // Decrement button input timer
    ray->finalPicTimer -= elapsedUs;

    // Check buttons to return to the menu
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if ((ray->finalPicTimer <= 0) && evt.down && (PB_A == evt.button || PB_B == evt.button))
        {
            freeWsg(&ray->finalPic);
            // Return to the menu
            raySwitchToScreen(RAY_MENU);
            return;
        }
    }

    // Draw the image
    drawWsgTile(&ray->finalPic, 0, 0);
}
