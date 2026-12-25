//==============================================================================
// Includes
//==============================================================================

#include "ray_leds.h"

//==============================================================================
// Function Declarations
//==============================================================================

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief TODO doc
 *
 * @param ray
 * @param anim
 */
void raySetLedAnim(ray_t* ray, rayLedAnim_t anim)
{
    ray->ledAnim  = anim;
    ray->ledTimer = 0;
    ray->ledVar   = 0;
}

/**
 * @brief TODO doc
 *
 * @param ray
 * @param on
 */
void enableLowHealthLeds(ray_t* ray, bool on)
{
    ray->ledLowHealth = on;
}

/**
 * @brief TODO doc
 *
 * @param ray
 * @param elapsedUs
 */
void rayAnimateLeds(ray_t* ray, uint32_t elapsedUs)
{
    led_t leds[CONFIG_NUM_LEDS] = {0};

    // If low health is enabled, pulse body LEDs red
    if (ray->ledLowHealth)
    {
        // 512 steps in one second
        RUN_TIMER_EVERY(ray->ledLowHealthTimer, 1000000 / 512, elapsedUs, {
            ray->ledLowHealthVal++;
            if (0x1FF == ray->ledLowHealthVal)
            {
                ray->ledLowHealthVal = 0;
            }
        });

        uint16_t ledVal = ray->ledLowHealthVal;
        if (ledVal > 0xFF)
        {
            ledVal = 0x1FE - ledVal;
        }
        // Pulse fairy body LEDs
        for (int lIdx = 0; lIdx < 6; lIdx++)
        {
            leds[lIdx].r = ledVal;
            leds[lIdx].g = 0x00;
            leds[lIdx].b = 0x00;
        }
    }

    switch (ray->ledAnim)
    {
        case TQ_LED_NONE:
        default:
        {
            // Nothing
            break;
        }
        case TQ_LED_SWORD:
        {
            RUN_TIMER_EVERY(ray->ledTimer, 250000 / 255, elapsedUs, {
                ray->ledVar++;
                if (256 == ray->ledVar)
                {
                    ray->ledVar  = 0;
                    ray->ledAnim = TQ_LED_NONE;
                }
            });

            if (TQ_LED_NONE != ray->ledAnim)
            {
                // Wing flash and fade
                for (int lIdx = 6; lIdx < ARRAY_SIZE(leds); lIdx++)
                {
                    leds[lIdx].r = 0xFF - ray->ledVar;
                    leds[lIdx].g = 0xFF - ray->ledVar;
                    leds[lIdx].b = 0xFF - ray->ledVar;
                }
            }
            break;
        }
        case TQ_LED_JUMP:
        {
            // Rise on the wings
            RUN_TIMER_EVERY(ray->ledTimer, 100000, elapsedUs, {
                ray->ledVar++;
                if (4 == ray->ledVar)
                {
                    ray->ledVar  = 0;
                    ray->ledAnim = TQ_LED_NONE;
                }
            });

            if (TQ_LED_NONE != ray->ledAnim)
            {
                const int wingPattern[4][2]         = {{6, 7}, {8, 13}, {9, 12}, {10, 11}};
                leds[wingPattern[ray->ledVar][0]].r = 0x00;
                leds[wingPattern[ray->ledVar][1]].r = 0x00;
                leds[wingPattern[ray->ledVar][0]].g = 0x80;
                leds[wingPattern[ray->ledVar][1]].g = 0x80;
                leds[wingPattern[ray->ledVar][0]].b = 0xFF;
                leds[wingPattern[ray->ledVar][1]].b = 0xFF;
            }
            break;
        }
        case TQ_LED_BOMB:
        {
            // Inner then outer flash
            RUN_TIMER_EVERY(ray->ledTimer, 100000, elapsedUs, {
                ray->ledVar++;
                if (2 == ray->ledVar)
                {
                    ray->ledVar  = 0;
                    ray->ledAnim = TQ_LED_NONE;
                }
            });

            if (TQ_LED_NONE != ray->ledAnim)
            {
                if (!ray->ledVar)
                {
                    for (int lIdx = 0; lIdx < 6; lIdx++)
                    {
                        leds[lIdx].r = 0xFF;
                        leds[lIdx].g = 0x80;
                        leds[lIdx].b = 0x00;
                    }
                }
                else
                {
                    for (int lIdx = 6; lIdx < CONFIG_NUM_LEDS; lIdx++)
                    {
                        leds[lIdx].r = 0xFF / 2;
                        leds[lIdx].g = 0x80 / 2;
                        leds[lIdx].b = 0x00 / 2;
                    }
                }
            }
            break;
        }
        case TQ_LED_ARROW:
        {
            // Left wing then right wing
            RUN_TIMER_EVERY(ray->ledTimer, 100000, elapsedUs, {
                ray->ledVar++;
                if (2 == ray->ledVar)
                {
                    ray->ledVar  = 0;
                    ray->ledAnim = TQ_LED_NONE;
                }
            });

            if (TQ_LED_NONE != ray->ledAnim)
            {
                if (!ray->ledVar)
                {
                    const int wingLeds[] = {6, 11, 12, 13};
                    for (int lIdx = 0; lIdx < ARRAY_SIZE(wingLeds); lIdx++)
                    {
                        leds[wingLeds[lIdx]].r = 0x20;
                        leds[wingLeds[lIdx]].g = 0xFF;
                        leds[wingLeds[lIdx]].b = 0x20;
                    }
                }
                else
                {
                    const int wingLeds[] = {7, 8, 9, 10};
                    for (int lIdx = 0; lIdx < ARRAY_SIZE(wingLeds); lIdx++)
                    {
                        leds[wingLeds[lIdx]].r = 0x20;
                        leds[wingLeds[lIdx]].g = 0xFF;
                        leds[wingLeds[lIdx]].b = 0x20;
                    }
                }
            }
            break;
        }
        case TQ_LED_BOOMERANG:
        {
            // Ring around the wings
            RUN_TIMER_EVERY(ray->ledTimer, 1000000 / 8, elapsedUs, {
                ray->ledVar++;
                if (8 == ray->ledVar)
                {
                    ray->ledVar  = 0;
                    ray->ledAnim = TQ_LED_NONE;
                }
            });

            if (TQ_LED_NONE != ray->ledAnim)
            {
                uint32_t color = EHSVtoHEXhelper((ray->ledVar * 255) / 8, 0xFF, 0xFF, true);

                leds[6 + ray->ledVar].r = color & 0xFF;
                leds[6 + ray->ledVar].g = (color >> 8) & 0xFF;
                leds[6 + ray->ledVar].b = (color >> 16) & 0xFF;
            }

            break;
        }
    }

    setLeds(leds, CONFIG_NUM_LEDS);
}
