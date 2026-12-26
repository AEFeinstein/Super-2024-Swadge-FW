//==============================================================================
// Includes
//==============================================================================

#include <inttypes.h>
#include <stdio.h>
#include "esp_attr.h"
#include "hdw-dac.h"
#include "swSynth.h"
#include "macros.h"
#include "fp_math.h"

//==============================================================================
// Constant variables
//==============================================================================

/**
 * @brief Table of 256 16-bit signed values for a sine wave
 *
 * \code{.c}
 * for(int i = 0; i < 256; i++)
 * {
 *     printf("%d, ", (int)round((65535*( (sin((i * 2 * M_PI) / 256) + 1) / 2.0f  )) - 32768));
 * }
 * @endcode
 */
static const int16_t sinTab[] = {
    -1,     804,    1607,   2410,   3211,   4011,   4807,   5601,   6392,   7179,   7961,   8739,   9511,   10278,
    11039,  11792,  12539,  13278,  14009,  14732,  15446,  16151,  16845,  17530,  18204,  18867,  19519,  20159,
    20787,  21402,  22005,  22594,  23170,  23731,  24279,  24811,  25329,  25832,  26319,  26790,  27245,  27683,
    28105,  28510,  28898,  29268,  29621,  29956,  30273,  30571,  30852,  31113,  31356,  31580,  31785,  31971,
    32137,  32285,  32412,  32521,  32609,  32678,  32728,  32757,  32767,  32757,  32728,  32678,  32609,  32521,
    32412,  32285,  32137,  31971,  31785,  31580,  31356,  31113,  30852,  30571,  30273,  29956,  29621,  29268,
    28898,  28510,  28105,  27683,  27245,  26790,  26319,  25832,  25329,  24811,  24279,  23731,  23170,  22594,
    22005,  21402,  20787,  20159,  19519,  18867,  18204,  17530,  16845,  16151,  15446,  14732,  14009,  13278,
    12539,  11792,  11039,  10278,  9511,   8739,   7961,   7179,   6392,   5601,   4807,   4011,   3211,   2410,
    1607,   804,    0,      -805,   -1608,  -2411,  -3212,  -4012,  -4808,  -5602,  -6393,  -7180,  -7962,  -8740,
    -9512,  -10279, -11040, -11793, -12540, -13279, -14010, -14733, -15447, -16152, -16846, -17531, -18205, -18868,
    -19520, -20160, -20788, -21403, -22006, -22595, -23171, -23732, -24280, -24812, -25330, -25833, -26320, -26791,
    -27246, -27684, -28106, -28511, -28899, -29269, -29622, -29957, -30274, -30572, -30853, -31114, -31357, -31581,
    -31786, -31972, -32138, -32286, -32413, -32522, -32610, -32679, -32729, -32758, -32768, -32758, -32729, -32679,
    -32610, -32522, -32413, -32286, -32138, -31972, -31786, -31581, -31357, -31114, -30853, -30572, -30274, -29957,
    -29622, -29269, -28899, -28511, -28106, -27684, -27246, -26791, -26320, -25833, -25330, -24812, -24280, -23732,
    -23171, -22595, -22006, -21403, -20788, -20160, -19520, -18868, -18205, -17531, -16846, -16152, -15447, -14733,
    -14010, -13279, -12540, -11793, -11040, -10279, -9512,  -8740,  -7962,  -7180,  -6393,  -5602,  -4808,  -4012,
    -3212,  -2411,  -1608,  -805,
};

/**
 * @brief Table of 256 16-bit signed values for a triangle wave
 *
 * \code{.c}
 * for(int i = 0; i < 256; i++)
 * {
 *     if(i < 64)
 *     {
 *         printf("%d, ", i * 2);
 *     }
 *     else if (i == 64)
 *     {
 *         printf("%d, ", 127);
 *     }
 *     else if (i <= 192)
 *     {
 *         printf("%d, ", 256 - (i * 2));
 *     }
 *     else
 *     {
 *         printf("%d, ", (i * 2) - 512);
 *     }
 * }
 * @endcode
 */
static const int16_t triTab[] = {
    0,      512,    1024,   1536,   2048,   2560,   3072,   3584,   4096,   4608,   5120,   5632,   6144,   6656,
    7168,   7680,   8192,   8704,   9216,   9728,   10240,  10752,  11264,  11776,  12288,  12800,  13312,  13824,
    14336,  14848,  15360,  15872,  16384,  16896,  17408,  17920,  18432,  18944,  19456,  19968,  20480,  20992,
    21504,  22016,  22528,  23040,  23552,  24064,  24576,  25088,  25600,  26112,  26624,  27136,  27648,  28160,
    28672,  29184,  29696,  30208,  30720,  31232,  31744,  32256,  32767,  32256,  31744,  31232,  30720,  30208,
    29696,  29184,  28672,  28160,  27648,  27136,  26624,  26112,  25600,  25088,  24576,  24064,  23552,  23040,
    22528,  22016,  21504,  20992,  20480,  19968,  19456,  18944,  18432,  17920,  17408,  16896,  16384,  15872,
    15360,  14848,  14336,  13824,  13312,  12800,  12288,  11776,  11264,  10752,  10240,  9728,   9216,   8704,
    8192,   7680,   7168,   6656,   6144,   5632,   5120,   4608,   4096,   3584,   3072,   2560,   2048,   1536,
    1024,   512,    0,      -512,   -1024,  -1536,  -2048,  -2560,  -3072,  -3584,  -4096,  -4608,  -5120,  -5632,
    -6144,  -6656,  -7168,  -7680,  -8192,  -8704,  -9216,  -9728,  -10240, -10752, -11264, -11776, -12288, -12800,
    -13312, -13824, -14336, -14848, -15360, -15872, -16384, -16896, -17408, -17920, -18432, -18944, -19456, -19968,
    -20480, -20992, -21504, -22016, -22528, -23040, -23552, -24064, -24576, -25088, -25600, -26112, -26624, -27136,
    -27648, -28160, -28672, -29184, -29696, -30208, -30720, -31232, -31744, -32256, -32768, 33280,  33792,  34304,
    34816,  35328,  35840,  36352,  36864,  37376,  37888,  38400,  38912,  39424,  39936,  40448,  40960,  41472,
    41984,  42496,  43008,  43520,  44032,  44544,  45056,  45568,  46080,  46592,  47104,  47616,  48128,  48640,
    49152,  49664,  50176,  50688,  51200,  51712,  52224,  52736,  53248,  53760,  54272,  54784,  55296,  55808,
    56320,  56832,  57344,  57856,  58368,  58880,  59392,  59904,  60416,  60928,  61440,  61952,  62464,  62976,
    63488,  64000,  64512,  65024,
};

static const uint8_t chorusOffsets[] = {
    139, 227, 5,   103, 241, 67, 251, 109, 197, 59,  61,  3,   53,  229, 127, 23,  73,  223,
    13,  19,  47,  7,   181, 37, 2,   239, 29,  113, 167, 131, 41,  151, 83,  137, 11,  193,
    107, 17,  191, 43,  101, 71, 233, 179, 97,  79,  31,  211, 163, 157, 89,  199, 149, 173,
};

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Get a 16-bit signed sample from a 256 point sine wave.
 *
 * @param idx The index to get, must be between 0 and 255
 * @return A signed 16-bit sample of a sine wave
 */
static int16_t sineGen(uint16_t idx, void* data __attribute__((unused)))
{
    return sinTab[idx];
}

/**
 * @brief Get a 16-bit signed sample from a 256 point square wave.
 *
 * This has a smaller amplitude than the other waves because it is naturally louder
 *
 * @param idx The index to get, must be between 0 and 255
 * @return A signed 16-bit sample of a square wave
 */
static int16_t squareGen(uint16_t idx, void* data __attribute__((unused)))
{
    return (idx >= 128) ? 16384 : -16384;
}

/**
 * @brief Get a 16-bit signed sample from a 256 point sawtooth wave.
 *
 * @param idx The index to get, must be between 0 and 255
 * @return A signed 16-bit sample of a sawtooth wave
 */
static int16_t sawtoothGen(uint16_t idx, void* data __attribute__((unused)))
{
    return (idx - 128) * 256;
}

/**
 * @brief Get a 16-bit signed sample from a 256 point triangle wave.
 *
 * @param idx The index to get, must be between 0 and 255
 * @return A signed 16-bit sample of a triangle wave
 */
static int16_t triangleGen(uint16_t idx, void* data __attribute__((unused)))
{
    return triTab[idx];
}

/**
 * @brief Get an 16-bit signed random noise sample
 *
 * See https://en.wikipedia.org/wiki/Linear-feedback_shift_register#Fibonacci_LFSRs
 *
 * @param idx Unused
 * @return A random signed 16-bit sample
 */
static int16_t noiseGen(uint16_t idx __attribute__((unused)), void* data __attribute__((unused)))
{
    /* Static variable persists between function calls */
    static uint16_t shiftReg = 0xACE1u;

    /* taps: 16 14 13 11; feedback polynomial: x^16 + x^14 + x^13 + x^11 + 1 */
    uint16_t bit = ((shiftReg >> 0) ^ (shiftReg >> 2) ^ (shiftReg >> 3) ^ (shiftReg >> 5)) & 1u;
    shiftReg     = (shiftReg >> 1) | (bit << 15);

    /* This will return as a 16-bit signed value */
    return shiftReg - 32768;
}

/**
 * @brief Initialize a software synthesizer oscillator
 *
 * @param osc The oscillator to initialize
 * @param shape The shape of the wave to generate
 * @param freq The frequency of the wave to generate, in hertz
 * @param volume The volume (amplitude) of the wave to generate
 */
void swSynthInitOscillator(synthOscillator_t* osc, oscillatorShape_t shape, uint32_t freq, uint8_t volume)
{
    osc->accumulator.accum32 = 0;
    osc->cVol                = 0;
    osc->chorus              = 0;
    osc->stepSize            = 0;
    osc->waveFuncData        = NULL;
    swSynthSetShape(osc, shape);
    swSynthSetFreq(osc, freq);
    swSynthSetVolume(osc, volume);
}

/**
 * @brief Initialize a software synthesizer oscillator
 *
 * @param osc The oscillator to initialize
 * @param waveFunc The wave function to use
 * @param waveData Custom data to pass into the wave function
 * @param freq The frequency of the wave to generate, in hertz
 * @param volume The volume (amplitude) of the wave to generate
 */
void swSynthInitOscillatorWave(synthOscillator_t* osc, waveFunc_t waveFunc, void* waveData, uint32_t freq,
                               uint8_t volume)
{
    osc->accumulator.accum32 = 0;
    osc->cVol                = 0;
    osc->stepSize            = 0;
    osc->chorus              = 0;
    swSynthSetWaveFunc(osc, waveFunc, waveData);
    swSynthSetFreq(osc, freq);
    swSynthSetVolume(osc, volume);
}

/**
 * @brief Set a software synthesizer oscillator's shape
 *
 * @param osc The oscillator to set the shape for
 * @param shape The shape to set (sine, square, sawtooth, triangle, or noise)
 */
void swSynthSetShape(synthOscillator_t* osc, oscillatorShape_t shape)
{
    osc->waveFuncData = NULL;
    switch (shape)
    {
        case SHAPE_SINE:
        {
            osc->waveFunc = sineGen;
            break;
        }
        case SHAPE_SAWTOOTH:
        {
            osc->waveFunc = sawtoothGen;
            break;
        }
        case SHAPE_SQUARE:
        {
            osc->waveFunc = squareGen;
            break;
        }
        case SHAPE_TRIANGLE:
        {
            osc->waveFunc = triangleGen;
            break;
        }
        case SHAPE_NOISE:
        {
            osc->waveFunc = noiseGen;
            break;
        }
    }
}

/**
 * @brief Set the wave function of an oscillator
 *
 * @param osc The oscillator to set the wave function of
 * @param waveFunc The wave function to use
 * @param waveFuncData Data to be passed to the wave function
 */
void swSynthSetWaveFunc(synthOscillator_t* osc, waveFunc_t waveFunc, void* waveFuncData)
{
    osc->waveFunc     = waveFunc;
    osc->waveFuncData = waveFuncData;
}

/**
 * @brief Set the frequency of an oscillator
 *
 * @param osc The oscillator to set the frequency for
 * @param freq The frequency to set
 */
void swSynthSetFreq(synthOscillator_t* osc, uint32_t freq)
{
    osc->freq     = freq;
    osc->stepSize = ((uint64_t)(ARRAY_SIZE(sinTab) * freq) << 16) / (DAC_SAMPLE_RATE_HZ);
}

/**
 * @brief Set the frequency of an oscillator with 16 bits of decimal precision
 *
 * @param osc The oscillator to set the frequency for
 * @param freq The frequency to set, as a fixed-point value with 16 bits of decimal precision
 */
void swSynthSetFreqPrecise(synthOscillator_t* osc, uq16_16 freq)
{
    osc->freq = freq;
    // equivalent to ((ARRAY_SIZE(sinTab) * freq) / DAC_SAMPLE_RATE_HZ except without overflow
    osc->stepSize = freq / (DAC_SAMPLE_RATE_HZ >> 8);
}

/**
 * @brief Return the current frequency. Interpreting the value depends on if swSynthSetFreq() or swSynthSetFreqPrecise()
 * set the frequency
 *
 * @param osc The oscillator to get the frequency of
 * @return uint32_t The frequency, either a uint32_t or a uq16_16
 */
uint32_t swSynthGetFreq(synthOscillator_t* osc)
{
    return osc->freq;
}

/**
 * @brief Set the volume (amplitude) of an oscillator
 *
 * @param osc The oscillator to set the volume for
 * @param volume The volume, 255 is loudest, 0 is off
 */
void swSynthSetVolume(synthOscillator_t* osc, uint8_t volume)
{
    osc->tVol = volume;
}

/**
 * @brief Increment a set of oscillators by one step each, mix together the resulting samples, and return the single
 * mixed sample
 *
 * @param oscillators An array of pointers to oscillators to step and mix together
 * @param numOscillators The number of oscillators to step and mix
 * @return The mixed unsigned 16-bit output sample
 */
int16_t swSynthMixOscillators(synthOscillator_t* oscillators[], uint16_t numOscillators)
{
    // Return the 16-bit signed sample
    return swSynthSumOscillators(oscillators, numOscillators) / numOscillators;
}

/**
 * @brief Increment and mix together a set of oscillators like swSynthMixOscillators(), but returns the
 * intermediate sample sum rather than the average, to allow mixing in other sources without losing precision.
 *
 * The caller must divide this value by the number of oscillators (plus the number of other sources).
 *
 * @param oscillators An array of oscillator pointers
 * @param numOscillators The number of members in oscillators
 * @return int32_t The signed sum of all oscillator samples
 */
int32_t swSynthSumOscillators(synthOscillator_t* oscillators[], uint16_t numOscillators)
{
    // Start off with an empty sample. It's 32-bit for math but will be returned as 16-bit
    int32_t sample = 0;
    // For each oscillator
    for (int32_t oscIdx = 0; oscIdx < numOscillators; oscIdx++)
    {
        synthOscillator_t* osc = oscillators[oscIdx];

        if (osc->tVol == 0 && osc->cVol == 0)
        {
            continue;
        }

        // Step the oscillator's accumulator
        osc->accumulator.accum32 += osc->stepSize;

        // If the oscillator's current volume doesn't match the target volume
        if (osc->cVol != osc->tVol)
        {
            // Either increment or decrement it, depending
            if (osc->cVol < osc->tVol)
            {
                osc->cVol++;
            }
            else
            {
                osc->cVol--;
            }
        }

        // Mix this oscillator's output into the sample
        uint8_t offset = 0;
        do
        {
            sample += ((osc->waveFunc((osc->accumulator.bytes[2] + chorusOffsets[offset]) % 256, osc->waveFuncData)
                        * ((int32_t)osc->cVol))
                       / 256);
        } while (offset++ < osc->chorus);
    }

    return sample;
}

int16_t swSynthSampleWave(oscillatorShape_t shape, uint8_t idx)
{
    switch (shape)
    {
        case SHAPE_SINE:
            return sineGen(idx, NULL);
        case SHAPE_SAWTOOTH:
            return sawtoothGen(idx, NULL);
        case SHAPE_TRIANGLE:
            return triangleGen(idx, NULL);
        case SHAPE_SQUARE:
            return squareGen(idx, NULL);
        case SHAPE_NOISE:
            return noiseGen(idx, NULL);
    }

    return 0;
}
