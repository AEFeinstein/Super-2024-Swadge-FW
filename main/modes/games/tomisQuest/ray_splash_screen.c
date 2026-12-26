//==============================================================================
// Includes
//==============================================================================

#include "ray_splash_screen.h"

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Setup and switch to showing a splash screen
 * 
 * @param ray The entire game state
 * @param img The image to display
 */
void rayShowSplashScreen(ray_t* ray, cnfsFileIdx_t img)
{
    freeWsg(&ray->splashScreen);
    loadWsg(img, &ray->splashScreen, true);
    ray->splashScreenTimer = 3000000;
    raySwitchToScreen(RAY_SPLASH_SCREEN);
}

/**
 * @brief Draw the foreground for the splash screen and run the timer
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void raySplashScreenRender(ray_t* ray, uint32_t elapsedUs)
{
    // Decrement button input timer
    ray->splashScreenTimer -= elapsedUs;

    // Check buttons to return to the menu
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if ((ray->splashScreenTimer <= 0) && evt.down && (PB_A == evt.button || PB_B == evt.button))
        {
            freeWsg(&ray->splashScreen);
            // Return to the menu
            raySwitchToScreen(RAY_MENU);
            return;
        }
    }

    // Draw the image
    drawWsgTile(&ray->splashScreen, 0, 0);
}
