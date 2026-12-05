#pragma once

#include <stdint.h>
#include "dance.h"

typedef struct
{
    int32_t ledCount;
    uint32_t tAccumulated;
} danceSharpRainbowState_t;

void danceSharpRainbow(uint32_t tElapsedUs, uint32_t arg __attribute__((unused)), bool reset,
                       bool useArgColor __attribute__((unused)), void* state);

#ifdef DANCE_IMPLEMENTATION

/**
 * Sharply rotate a color wheel around the swadge
 *
 * @param tElapsedUs The time elapsed since last call, in microseconds
 * @param reset      true to reset this dance's variables
 */
void danceSharpRainbow(uint32_t tElapsedUs, uint32_t arg __attribute__((unused)), bool reset,
                       bool useArgColor __attribute__((unused)), void* state)
{
    danceSharpRainbowState_t* danceState = state;
    static const int8_t ledMap[]         = {// Down the right side
                                            10, 3, 9, 2, 1, 8, 7,
                                            // Up the left side
                                            6, 13, 0, 5, 12, 4, 11};

    if (reset)
    {
        danceState->ledCount     = 0;
        danceState->tAccumulated = 300000;
        return;
    }

    // Declare some LEDs, all off
    led_t leds[CONFIG_NUM_LEDS] = {{0}};
    bool ledsUpdated            = false;

    danceState->tAccumulated += tElapsedUs;
    while (danceState->tAccumulated >= 300000)
    {
        danceState->tAccumulated -= 300000;
        ledsUpdated = true;

        danceState->ledCount = danceState->ledCount + 1;
        if (danceState->ledCount >= (int32_t)ARRAY_SIZE(ledMap))
        {
            danceState->ledCount = 0;
        }

        for (uint8_t i = 0; i < ARRAY_SIZE(ledMap); i++)
        {
            int16_t angle  = (((i * 256) / ARRAY_SIZE(ledMap))) % 256;
            uint32_t color = EHSVtoHEXhelper(angle, 0xFF, 0xFF, false);
            int8_t ledNum  = ledMap[(i + danceState->ledCount) % ARRAY_SIZE(ledMap)];

            if (ledNum >= 0 && ledNum < CONFIG_NUM_LEDS)
            {
                leds[ledNum].r = ARG_R(color);
                leds[ledNum].g = ARG_G(color);
                leds[ledNum].b = ARG_B(color);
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
