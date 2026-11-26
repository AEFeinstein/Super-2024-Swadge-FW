#include "drums.h"
#include "swSynth.h"
#include "hdw-dac.h"
#include "midiNoteFreqs.h"
#include "midiUtil.h"
#include "cnfs.h"

#define USE_BAKED_DRUMS

#ifdef USE_BAKED_DRUMS
    #include "bakedDrums.h"
#endif

const char* getDrumName(percussionNote_t n)
{
    const char* names[] = {"ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM",
                           "ELECTRIC_BASS_DRUM_OR_HIGH_BASS_DRUM",
                           "SIDE_STICK",
                           "ACOUSTIC_SNARE",
                           "HAND_CLAP",
                           "ELECTRIC_SNARE_OR_RIMSHOT",
                           "LOW_FLOOR_TOM",
                           "CLOSED_HI_HAT",
                           "HIGH_FLOOR_TOM",
                           "PEDAL_HI_HAT",
                           "LOW_TOM",
                           "OPEN_HI_HAT",
                           "LOW_MID_TOM",
                           "HIGH_MID_TOM",
                           "CRASH_CYMBAL_1",
                           "HIGH_TOM",
                           "RIDE_CYMBAL_1",
                           "CHINESE_CYMBAL",
                           "RIDE_BELL",
                           "TAMBOURINE",
                           "SPLASH_CYMBAL",
                           "COWBELL",
                           "CRASH_CYMBAL_2",
                           "VIBRASLAP",
                           "RIDE_CYMBAL_2",
                           "HIGH_BONGO",
                           "LOW_BONGO",
                           "MUTE_HIGH_CONGA",
                           "OPEN_HIGH_CONGA",
                           "LOW_CONGA",
                           "HIGH_TIMBALE",
                           "LOW_TIMBALE",
                           "HIGH_AGOGO",
                           "LOW_AGOGO",
                           "CABASA",
                           "MARACAS",
                           "SHORT_WHISTLE",
                           "LONG_WHISTLE",
                           "SHORT_GUIRO",
                           "LONG_GUIRO",
                           "CLAVES",
                           "HIGH_WOODBLOCK",
                           "LOW_WOODBLOCK",
                           "MUTE_CUICA",
                           "OPEN_CUICA",
                           "MUTE_TRIANGLE",
                           "OPEN_TRIANGLE"};
    return names[n - ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM];
}

#ifdef BAKE_DRUMS

    #include <stdio.h>
    #include <inttypes.h>
    #include <errno.h>
    #include <string.h>

void bakeDrumsToFiles(void)
{
    char* prefixes[] = {
        "swadge",
        "donut",
    };
    percussionFunc_t percussionFuncs[] = {
        defaultDrumkitFunc,
        donutDrumkitFunc,
    };

    for (int bank = 0; bank < sizeof(percussionFuncs) / sizeof(*percussionFuncs); bank++)
    {
        char* prefix = prefixes[bank];
        percussionFunc_t percussionFunc = percussionFuncs[bank];

        for (percussionNote_t n = ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM; n <= OPEN_TRIANGLE; n++)
        {
            char filename[96] = {0};
            snprintf(filename, sizeof(filename), "%s_%03d_%s.bin", prefix, (int)(n - ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM), getDrumName(n));

            int32_t idx         = 0;
            bool done           = false;
            uint32_t scratch[4] = {0};

            // Make sure the file won't be empty, just do one sample
            percussionFunc(n, 0, &done, scratch, NULL);

            if (done)
            {
                continue;
            }

            done = false;
            memset(scratch, 0, sizeof(scratch));

            printf("> %s ", filename);

            errno = 0;
            FILE* out = fopen(filename, "wb");

            if (!out)
            {
                printf(": FAILED open, error %d\n", errno);
                continue;
            }

            while (!done)
            {
                uint32_t sample = percussionFunc(n, idx, &done, scratch, NULL) + 32768;
                if (!done)
                {
                    // write first byte
                    errno = 0;
                    if (EOF == putc((sample >> 8) & 0xFF, out))
                    {
                        printf(": FAILED write, error %d\n", errno);
                        break;
                    }

                    // write second byte
                    errno = 0;
                    if (EOF == putc(sample & 0xFF, out))
                    {
                        printf(": FAILED write, error %d\n", errno);
                        break;
                    }
                    idx++;
                }
            }

            if (EOF == fclose(out))
            {
                printf(": FAILED close, error %d\n", errno);
            }
            else
            {
                printf(": OK!\n");
            }
            out = NULL;
        }
    }
}

/**
 * @brief Call this function to print out all the drum samples
 *
 * This "bakes" the drums in, rather than calculating them on the fly
 *
 * It should be run on the emulator, not firmware.
 */
void bakeDrums(void)
{
    printf("#include \"bakedDrums.h\"\n\n");
    int32_t lengths[OPEN_TRIANGLE - ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM + 1] = {0};
    for (percussionNote_t n = ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM; n <= OPEN_TRIANGLE; n++)
    {
        int32_t idx         = 0;
        bool done           = false;
        uint32_t scratch[4] = {0};
        printf("static const int16_t %s_SAMPLES[] = {\n", getDrumName(n));
        while (!done)
        {
            int16_t sample = defaultDrumkitFunc(n, idx, &done, scratch, NULL);
            if (!done)
            {
                printf("%" PRId8 ", ", sample);
                idx++;
            }
        }
        printf("};\n\n");

        lengths[n - ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM] = idx;
    }

    printf("const int16_t* bakedDrums[] = {\n");
    for (percussionNote_t n = ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM; n <= OPEN_TRIANGLE; n++)
    {
        printf("%s_SAMPLES, ", getDrumName(n));
    }
    printf("};\n");

    printf("const int32_t bakedDrumsLens[] = {\n");
    for (percussionNote_t n = ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM; n <= OPEN_TRIANGLE; n++)
    {
        printf("%" PRId32 ", ", lengths[n - ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM]);
    }
    printf("};\n");

    #define NUM_DONUT_DRUMS 5
    percussionNote_t donutDrums[NUM_DONUT_DRUMS]
        = {ACOUSTIC_BASS_DRUM_OR_LOW_BASS_DRUM, HIGH_MID_TOM, LOW_BONGO, SHORT_WHISTLE, LONG_WHISTLE};

    int32_t donutLengths[NUM_DONUT_DRUMS] = {0};

    for (int32_t nIdx = 0; nIdx < NUM_DONUT_DRUMS; nIdx++)
    {
        percussionNote_t n = donutDrums[nIdx];

        int32_t idx         = 0;
        bool done           = false;
        uint32_t scratch[4] = {0};
        printf("static const int16_t DONUT_%d_SAMPLES[] = {\n", nIdx);
        while (!done)
        {
            int16_t sample = donutDrumkitFunc(n, idx, &done, scratch, NULL);
            if (!done)
            {
                printf("%" PRId8 ", ", sample);
                idx++;
            }
        }
        donutLengths[nIdx] = idx;
        printf("};\n");
    }

    printf("const int16_t* bakedDonutDrums[] = {\n");
    for (int32_t nIdx = 0; nIdx < NUM_DONUT_DRUMS; nIdx++)
    {
        printf("DONUT_%d_SAMPLES,", nIdx);
    }
    printf("};\n");

    printf("const int32_t bakedDonutDrumsLens[] = {\n");
    for (int32_t nIdx = 0; nIdx < NUM_DONUT_DRUMS; nIdx++)
    {
        printf("%" PRId32 ", ", donutLengths[nIdx]);
    }
    printf("};\n");
}

#endif
