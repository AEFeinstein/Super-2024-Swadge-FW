#pragma once

#include <stdint.h>
#include "dance.h"

typedef struct
{
    bool sideLit;
    uint32_t tAccumulated;
} dancePoliceSirenState_t;

void dancePoliceSiren(uint32_t tElapsedUs, uint32_t arg __attribute__((unused)), bool reset,
                      bool useArgColor __attribute__((unused)), void* state);

#ifdef DANCE_IMPLEMENTATION

/**
 * police sirens, flash half red then half blue
 *
 * @param tElapsedUs The time elapsed since last call, in microseconds
 * @param reset      true to reset this dance's variables
 */
void dancePoliceSiren(uint32_t tElapsedUs, uint32_t arg __attribute__((unused)), bool reset,
                      bool useArgColor __attribute__((unused)), void* state)
{
    dancePoliceSirenState_t* danceState = state;

    if (reset)
    {
        danceState->sideLit      = false;
        danceState->tAccumulated = 500000;
        return;
    }

    // Declare some LEDs, all off
    led_t leds[CONFIG_NUM_LEDS] = {{0}};
    bool ledsUpdated            = false;

    danceState->tAccumulated += tElapsedUs;
    while (danceState->tAccumulated >= 500000)
    {
        danceState->tAccumulated -= 500000;
        ledsUpdated = true;

        // Alternate which side is lit
        danceState->sideLit = !danceState->sideLit;

        // These are the LEDs on each side
        static const uint8_t halves[2][7] = {
            {0, 4, 5, 6, 11, 12, 13},
            {1, 2, 3, 7, 8, 9, 10},
        };

        // These are the colors for each side
        static const led_t colors[2] = {
            {
                .r = 0xFF,
                .g = 0x00,
                .b = 0x00,
            },
            {
                .r = 0x00,
                .g = 0x00,
                .b = 0xFF,
            },
        };

        // Set the appropriate LEDs to the appropriate color
        for (uint32_t i = 0; i < ARRAY_SIZE(halves[0]); i++)
        {
            uint8_t ledNum = halves[danceState->sideLit][i];
            if (ledNum < CONFIG_NUM_LEDS)
            {
                leds[ledNum] = colors[danceState->sideLit];
            }
        }
    }
    // Output the LED data, actually turning them on
    if (ledsUpdated)
    {
        setLeds(leds, CONFIG_NUM_LEDS);
    }
}

#endif
