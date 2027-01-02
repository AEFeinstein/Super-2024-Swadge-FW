//==============================================================================
// Includes
//==============================================================================

#include "ray_credits.h"
#include "credits_utils.h"
#include "ray_pause.h"
#include "ray_splash_screen.h"

//==============================================================================
// Variables
//==============================================================================

// clang-format off
/// @brief Credits text
static const creditsEntry_t rayCreditEntries[] = {
    {.name = "---------------\n",     .color = c445},
    {.name = "Tomi's Quest\n",        .color = c445},
    {.name = "---------------\n",     .color = c445},
    {.name = "",                      .color = c000},
    {.name = "~ Story ~\n",           .color = c503},
    {.name = "Joe \"Newmajoe\"",      .color = c252},
    {.name = "Newman\n",              .color = c252},
    {.name = "",                      .color = c000},
    {.name = "~ Programming ~\n",     .color = c503},
    {.name = "Adam Feinstein\n",      .color = c230},
    {.name = "Jon Vega (JVeg199X)\n", .color = c250},
    {.name = "Jarett Millard\n",      .color = c341},
    {.name = "MrTroy\n",              .color = c034},
    {.name = "",                      .color = c000},
    {.name = "~ Art ~\n",             .color = c503},
    {.name = "Kaitie Muncie\n",       .color = c540},
    {.name = "Andy Goth\n",           .color = c420},
    {.name = "Art Ho\n",              .color = c450},
    {.name = "Joe \"Newmajoe\"",      .color = c252},
    {.name = "Newman\n",              .color = c252},
    {.name = "Jarett Millard\n",      .color = c341},
    {.name = "Adam Feinstein\n",      .color = c230},
    {.name = "objet discret\n",       .color = c345},
    {.name = "Lanea Zimmerman",       .color = c532},
    {.name = "\"Sharm\"\n",           .color = c532},
    {.name = "",                      .color = c000},
    {.name = "~ Music ~\n",           .color = c503},
    {.name = "Joe \"Newmajoe\"",      .color = c252},
    {.name = "Newman\n",              .color = c252},
    {.name = "",                      .color = c000},
    {.name = "~ Testing ~\n",         .color = c503},
    {.name = "Bryce Browner\n",       .color = c315},
    {.name = "Jackson Allen\n",       .color = c420},
    {.name = "JayC\n",                .color = c315},
    {.name = "Amemus\n",              .color = c420},
    {.name = "",                      .color = c000},
    {.name = "",                      .color = c000},
    {.name = "This game was entirely",.color = c335},
    {.name = "human-made",            .color = c335},
    {.name = "",                      .color = c000},
    {.name = "",                      .color = c000},
    {.name = "Now go on your",        .color = c335},
    {.name = "own adventure!",        .color = c335},
    {.name = "",                      .color = c000},
    {.name = "",                      .color = c000},
};
// clang-format on

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Show the credits screen and set up the button lockout
 *
 * @param ray The entire game state
 */
void rayShowCredits(ray_t* ray)
{
    ray->btnLockoutUs = RAY_BUTTON_LOCKOUT_US;

    // Make sure player data is loaded for the completion string
    rayStartGame();
    raySwitchToScreen(RAY_CREDITS);

    // Stop music
    globalMidiPlayerStop(false);

    // Init credits, which starts music
    initCredits(&ray->credits, &ray->rodin, rayCreditEntries, ARRAY_SIZE(rayCreditEntries));
}

/**
 * @brief Draw the foreground for the credits screen and run the timer
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayCreditsRender(ray_t* ray, uint32_t elapsedUs)
{
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (creditsButtonCb(&ray->credits, &evt))
        {
            globalMidiPlayerStop(false);
            deinitCredits(&ray->credits);

            // Check if the game was beaten
            int32_t gameBeaten = 0;
            bool valRead       = readNvs32(TOMIS_QUEST_FINISHED, &gameBeaten);

            // Write the value if it doesn't exist
            if (!valRead)
            {
                writeNvs32(TOMIS_QUEST_FINISHED, 0);
            }

            // If the game was beaten, show a final pic
            if (valRead && gameBeaten)
            {
                rayShowSplashScreen(ray, TQ_FINAL_PIC_WSG);
            }
            else
            {
                // Otherwise Return to the menu
                raySwitchToScreen(RAY_MENU);
            }
            return;
        }
    }

    drawCredits(&ray->credits, elapsedUs);
}
