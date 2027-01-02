//==============================================================================
// Includes
//==============================================================================

#include "ray_instrument.h"
#include "ray_script.h"
#include "ray_player.h"
#include "ray_map.h"
#include "ray_object.h"

//==============================================================================
// Const data
//==============================================================================

const paletteColor_t noteColors[] = {c500, c530, c250, c051, c055, c015, c205, c503};
static const uint32_t noteFreqs[] = {
    262, // C4
    294, // D4
    330, // E4
    349, // F4
    392, // G4
    440, // A4
    494, // B4
    523, // C5
};

const char str_sing[]                  = "Sing Tomi!";
const char str_listen[]                = "Listen Tomi!";
const char str_repeat[]                = "Repeat Tomi!";
const char str_lullaby[]               = "Doria's Lullaby";
const char str_saints[]                = "When the Saints Go Marching In";
const char str_34518[]                 = "34518";
const char str_flintstones[]           = "Meet the Flintstones";
const char str_hot_cross_buns[]        = "Hot Cross Buns";
const char str_ring_around_the_rosie[] = "Ring Around the Rosie";
const char str_shave_and_a_haircut[]   = "Shave and a Haircut";
const char str_zeldas_lullaby[]        = "Zelda's Lullaby";

//==============================================================================
// Functions Prototypes
//==============================================================================

static void handleRayInstrument(ray_t* ray, const linearTouch_t* touch, int8_t* lastTouchZone, uint32_t noteOffset,
                                synthOscillator_t* osc);
static void rayAutoPlayInstrumentNextNote(ray_t* ray);
static void songOver(void);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Check for button input while showing instrument and either show the next part of the instrument or return to
 * the game loop
 *
 * @param ray The entire game state
 */
void rayInstrumentCheckButtons(ray_t* ray)
{
    // Check the button queue
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (evt.down)
        {
            if (!ray->instrumentTutorial && !ray->instrumentSongPlaying)
            {
                // Any button returns to the game if the tutorial isn't happening
                raySwitchToScreen(RAY_GAME);
                globalMidiPlayerResumeAll();
            }
            return;
        }
    }

    if (!ray->instrumentTutorialAutoPlay)
    {
        // Read touchpads
        linearTouch_t touches[2] = {0};
        getTouchLinear(touches, ARRAY_SIZE(touches));
        // Handle instrument inputs
        handleRayInstrument(ray, &touches[0], &ray->is.lTouchZone, 0, &ray->lOsc);
        handleRayInstrument(ray, &touches[1], &ray->is.rTouchZone, 4, &ray->rOsc);
    }
}

/**
 * @brief Handle touches for the instrument
 *
 * @param ray The entire game state
 * @param touch The touch to handle
 * @param lastTouchZone The last zone touched, to check if the zone changed
 * @param noteOffset The note offset (the second touch strip is offset by 4)
 * @param osc The oscillator to play notes with
 */
static void handleRayInstrument(ray_t* ray, const linearTouch_t* touch, int8_t* lastTouchZone, uint32_t noteOffset,
                                synthOscillator_t* osc)
{
    // Song after input is playing, just return
    if (ray->is.lastPlayedSong)
    {
        return;
    }

    // If there was a left touch
    if (touch->touched)
    {
        // Find the touch zone
        int32_t touchZone = CLAMP(touch->position / (1024 / 4), 0, 3);

        // If the zone changed
        if (touchZone != *lastTouchZone)
        {
            // Save the new zone
            *lastTouchZone = touchZone;

            // Get the note index
            uint8_t noteIdx = touchZone + noteOffset;

            // Play the note
            swSynthSetFreq(osc, noteFreqs[noteIdx]);
            swSynthSetVolume(osc, 255);

            // Set the bit for display
            ray->is.notesActive &= (0 == noteOffset ? 0xF0 : 0x0F);
            ray->is.notesActive |= (1 << noteIdx);
        }
    }
    else if (*lastTouchZone >= 0)
    {
        // Check for played songs if it's not auto-playing
        if (!ray->instrumentTutorialAutoPlay)
        {
            uint32_t freq   = swSynthGetFreq(osc);
            int32_t noteIdx = -1;
            for (int32_t nfIdx = 0; nfIdx < ARRAY_SIZE(noteFreqs); nfIdx++)
            {
                if (noteFreqs[nfIdx] == freq)
                {
                    noteIdx = nfIdx;
                    break;
                }
            }

            if (-1 != noteIdx)
            {
                // Queue the note for song checking
                ray->is.noteHistory <<= 4;
                ray->is.noteHistory |= noteIdx;

                // Check for songs played
                if (0x0744045 == (ray->is.noteHistory & 0x0FFFFFFF))
                {
                    // Used for scripts
                    ray->is.lastPlayedSong = str_lullaby;
                }
                else if (0x02340234 == (ray->is.noteHistory & 0xFFFFFFFF))
                {
                    // Used for scripts
                    ray->is.lastPlayedSong = str_saints;
                }
                else if (0x23407 == (ray->is.noteHistory & 0x000FFFFF))
                {
                    ray->is.lastPlayedSong = str_34518;
                }
                else if (0x407540 == (ray->is.noteHistory & 0x00FFFFFF))
                {
                    ray->is.lastPlayedSong = str_flintstones;
                }
                else if (0x210210 == (ray->is.noteHistory & 0x00FFFFFF))
                {
                    ray->is.lastPlayedSong = str_hot_cross_buns;
                }
                else if (0x442542 == (ray->is.noteHistory & 0x00FFFFFF))
                {
                    ray->is.lastPlayedSong = str_ring_around_the_rosie;
                }
                else if (0x7445467 == (ray->is.noteHistory & 0x0FFFFFFF))
                {
                    ray->is.lastPlayedSong = str_shave_and_a_haircut;
                }
                else if (0x57434574 == (ray->is.noteHistory & 0xFFFFFFFF))
                {
                    ray->is.lastPlayedSong = str_zeldas_lullaby;
                }
                else
                {
                    ray->is.lastPlayedSong = NULL;
                    ray->is.reprisePlaying = false;
                }

                // Only accept the lullaby when in the tutorial
                if (ray->instrumentTutorial && ray->is.lastPlayedSong != str_lullaby)
                {
                    ray->is.lastPlayedSong = NULL;
                    ray->is.reprisePlaying = false;
                }

                // Trigger actions
                if (NULL != ray->is.lastPlayedSong)
                {
                    // Clear note history
                    ray->is.noteHistory = 0xFFFFFFFF;

                    // Stop tutorial auto-play
                    ray->instrumentTutorialAutoPlay = false;
                    ray->is.notesActive             = 0;

                    // Clear Oscillators
                    swSynthSetVolume(&ray->lOsc, 0);
                    swSynthSetVolume(&ray->rOsc, 0);

                    // Switch back to MIDI output
                    globalMidiPlayerStop(false);
                    rayMode.fnDacCb = NULL;

                    // Play the song
                    ray->instrumentSongPlaying = true;
                    if (ray->instrumentTutorial)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_lullaby_first, MIDI_BGM, songOver);
                    }
                    else if (str_lullaby == ray->is.lastPlayedSong)
                    {
                        // If the player is in town and the lullaby will trigger a script
                        if (10 == ray->p.mapId
                            && checkScriptSong(ray, FROM_FX(ray->p.posX), FROM_FX(ray->p.posY), LULLABY, true, NULL))
                        {
                            // Play the whole reprise
                            globalMidiPlayerPlaySongCb(&ray->song_lullaby_reprise, MIDI_BGM, songOver);
                            ray->is.reprisePlaying = true;
                        }
                        else
                        {
                            // Otherwise play the short version
                            globalMidiPlayerPlaySongCb(&ray->song_lullaby_short, MIDI_BGM, songOver);
                        }
                    }
                    else if (str_saints == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_saints, MIDI_BGM, songOver);
                    }
                    else if (str_34518 == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_34518, MIDI_BGM, songOver);
                    }
                    else if (str_flintstones == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_flintstones, MIDI_BGM, songOver);
                    }
                    else if (str_hot_cross_buns == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_hot_cross_buns, MIDI_BGM, songOver);
                    }
                    else if (str_ring_around_the_rosie == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_ring_around_the_rosie, MIDI_BGM, songOver);
                    }
                    else if (str_shave_and_a_haircut == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_shave_and_a_haircut, MIDI_BGM, songOver);
                    }
                    else if (str_zeldas_lullaby == ray->is.lastPlayedSong)
                    {
                        globalMidiPlayerPlaySongCb(&ray->song_zeldas_lullaby, MIDI_BGM, songOver);
                    }
                    else
                    {
                        songOver();
                    }
                    return;
                }
            }

            // If we're in the tutorial
            if (ray->instrumentTutorial)
            {
                // Count the notes played
                ray->is.numNotesPlayed++;
                // If the player played at least eight notes without a song
                if (8 == ray->is.numNotesPlayed)
                {
                    // Stop playing notes
                    linearTouch_t stop = {
                        .intensity = 0,
                        .position  = 0,
                        .touched   = false,
                    };
                    handleRayInstrument(ray, &stop, &ray->is.lTouchZone, 0, &ray->lOsc);
                    handleRayInstrument(ray, &stop, &ray->is.rTouchZone, 4, &ray->rOsc);

                    // Auto play again
                    ray->instrumentTutorialAutoPlay = true;
                    ray->instrumentAutoPlayIdx      = 0;
                    ray->is.numNotesPlayed          = 0;
                }
            }
        }

        // There's a saved zone, but no touch, so clear it
        swSynthSetVolume(osc, 0);
        ray->is.notesActive &= (0 == noteOffset ? 0xF0 : 0x0F);
        *lastTouchZone = -1;
    }
}

/**
 * @brief Render the current instrument box
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayInstrumentRender(ray_t* ray, uint32_t elapsedUs)
{
    // Animate Tomi
    rayPlayerAnimate(ray, elapsedUs);

    // Run a timer to play demo songs
    if (ray->instrumentTutorialAutoPlay)
    {
        RUN_TIMER_EVERY(ray->instrumentAutoPlayTimer, 100000, elapsedUs, { rayAutoPlayInstrumentNextNote(ray); });
    }

    // Draw blocks for the eight notes, four on each side
    int16_t xOff = 0;
    int16_t yOff = 0;
    const int16_t step = (TFT_HEIGHT / 4);
    if (!ray->is.reprisePlaying)
    {
        for (int i = 0; i < 8; i++)
        {
            // Either draw an outline or fill the box
            if (ray->is.notesActive & (1 << i))
            {
                fillDisplayArea(xOff, yOff, xOff + step, yOff + step, noteColors[i]);
            }
            else
            {
                drawRect(xOff, yOff, xOff + step, yOff + step, noteColors[i]);
            }

            // Step down
            yOff += step;

            // If offscreen, shift right
            if (yOff >= TFT_HEIGHT)
            {
                yOff = 0;
                xOff = TFT_WIDTH - step;
            }
        }
    }

    // Pick the text to draw
    const char* text = str_sing;
    if (ray->is.lastPlayedSong)
    {
        text = ray->is.lastPlayedSong;
    }
    else if (ray->instrumentTutorial)
    {
        if (ray->instrumentTutorialAutoPlay)
        {
            text = str_listen;
        }
        else
        {
            text = str_repeat;
        }
    }

    if (!ray->is.reprisePlaying)
    {
        // Draw the text
        xOff      = step + 1;
        yOff      = 4 + 1;
        font_t* f = ray->renderer->titleFont;
        drawTextWordWrapCentered(f, c000, text, &xOff, &yOff, TFT_WIDTH - step + 1, TFT_HEIGHT + 1);
        xOff = step;
        yOff = 4;
        drawTextWordWrapCentered(f, c555, text, &xOff, &yOff, TFT_WIDTH - step, TFT_HEIGHT);
    }
}

/**
 * @brief This function is called every 100ms, and controls auto-playing the Lullaby
 *
 * @param ray The entire game state
 */
static void rayAutoPlayInstrumentNextNote(ray_t* ray)
{
    // Doria's Lullaby
    const int8_t noteSequence[][2] = {
        {0, -1},  // C4
        {-1, 3},  // C5
        {-1, 0},  // G4
        {-1, 0},  // G4
        {0, -1},  // C4
        {-1, 0},  // G4
        {-1, 1},  // A4
        {-1, -1}, // Rest
    };

    // Static variables aren't great, but I am lazy!
    static uint8_t tick = 0;

    if (0 == tick)
    {
        // Start notes
        linearTouch_t touches[2] = {
            {
                .intensity = 262144,
                .position  = noteSequence[ray->instrumentAutoPlayIdx][0] * 256,
                .touched   = noteSequence[ray->instrumentAutoPlayIdx][0] >= 0,
            },
            {
                .intensity = 262144,
                .position  = noteSequence[ray->instrumentAutoPlayIdx][1] * 256,
                .touched   = noteSequence[ray->instrumentAutoPlayIdx][1] >= 0,
            },
        };
        handleRayInstrument(ray, &touches[0], &ray->is.lTouchZone, 0, &ray->lOsc);
        handleRayInstrument(ray, &touches[1], &ray->is.rTouchZone, 4, &ray->rOsc);

        // And tick
        tick++;
    }
    else if (8 > tick)
    {
        // Keep playing
        tick++;
    }
    else if (8 == tick)
    {
        // Stop notes
        linearTouch_t touches[2] = {
            {
                .intensity = 0,
                .position  = 0,
                .touched   = false,
            },
            {
                .intensity = 0,
                .position  = 0,
                .touched   = false,
            },
        };
        handleRayInstrument(ray, &touches[0], &ray->is.lTouchZone, 0, &ray->lOsc);
        handleRayInstrument(ray, &touches[1], &ray->is.rTouchZone, 4, &ray->rOsc);

        // And tick
        tick++;
    }
    else if (10 > tick)
    {
        // Keep resting
        tick++;
    }
    else if (10 == tick)
    {
        // Increment to next note
        ray->instrumentAutoPlayIdx++;

        // If all notes were played
        if (ARRAY_SIZE(noteSequence) == ray->instrumentAutoPlayIdx)
        {
            // Let the player try to repeat the song
            ray->instrumentTutorialAutoPlay = false;
            ray->instrumentAutoPlayIdx      = 0;
        }

        // Reset tick to play the next note
        tick = 0;
    }
}

/**
 * @brief Callback when the MIDI finishes
 *
 * This is called from core 1, so set up action to happen on core 0
 */
static void songOver(void)
{
    ray_t* ray = getRayState();

    // Play this map's music again (safe on core 1)
    rayPlayMapBgm(ray);

    if (str_lullaby == ray->is.lastPlayedSong)
    {
        ray->songEffect = LULLABY;
    }
    else if (str_saints == ray->is.lastPlayedSong)
    {
        ray->songEffect = SAINTS;
    }
    else if (str_34518 == ray->is.lastPlayedSong)
    {
        ray->songEffect = _34518;
    }
    else if (str_flintstones == ray->is.lastPlayedSong)
    {
        ray->songEffect = FLINTSTONES;
    }
    else if (str_hot_cross_buns == ray->is.lastPlayedSong)
    {
        ray->songEffect = HOT_CROSS_BUNS;
    }
    else if (str_ring_around_the_rosie == ray->is.lastPlayedSong)
    {
        ray->songEffect = RING_AROUND_THE_ROSIE;
    }
    else if (str_shave_and_a_haircut == ray->is.lastPlayedSong)
    {
        ray->songEffect = SHAVE_AND_A_HAIRCUT;
    }
    else if (str_zeldas_lullaby == ray->is.lastPlayedSong)
    {
        ray->songEffect = ZELDAS_LULLABY;
    }
    else
    {
        ray->songEffect = NO_SONG;
    }
}

/**
 * @brief Check for song effects synchronously, after the MIDI finishes
 *
 * @param ray The entire game state
 */
void checkSongEffect(ray_t* ray)
{
    switch (ray->songEffect)
    {
        default:
        case NO_SONG:
        {
            // Nothing to do
            return;
        }
        case LULLABY:
        case SAINTS:
        {
            // Nothing special, but still checks scripts
            break;
        }
        case _34518:
        {
            // Spawn some enemies as punishment
            raySpawnOnScreen(ray, OBJ_ENEMY_ELEPHANT, 1);
            raySpawnOnScreen(ray, OBJ_ENEMY_BAT, 1);
            raySpawnOnScreen(ray, OBJ_ENEMY_GOOSE, 1);
            raySpawnOnScreen(ray, OBJ_ENEMY_CAMEL, 1);
            break;
        }
        case FLINTSTONES:
        {
            // Trophy: "High Quality Video Game Rips"
            trophyUpdate(&rayMode.trophyData->list[3], 1, true);
            break;
        }
        case HOT_CROSS_BUNS:
        {
            // Spawn one heart
            raySpawnOnScreen(ray, OBJ_ITEM_HEART, 1);
            break;
        }
        case RING_AROUND_THE_ROSIE:
        {
            // We all fall DOWN! Ouch.
            rayPlayerDecrementHealth(ray, 1);
            break;
        }
        case SHAVE_AND_A_HAIRCUT:
        {
            // Spawn two Stupees
            raySpawnOnScreen(ray, OBJ_ITEM_MPOINT_1, 2);
            break;
        }
        case ZELDAS_LULLABY:
        {
            // Trophy: "Concerto for Philodendron & Pothos"
            trophyUpdate(&rayMode.trophyData->list[4], 1, true);
            break;
        }
    }

    // If this is the tutorial
    if (ray->instrumentTutorial)
    {
        // Switch back to the cutscene
        raySwitchToScreen(RAY_CUTSCENE);
    }
    else
    {
        // For non-tutorial, switch back to the game
        raySwitchToScreen(RAY_GAME);
    }

    // Check for scripts. This may initiate a cutscene
    checkScriptSong(ray, FROM_FX(ray->p.posX), FROM_FX(ray->p.posY), ray->songEffect, false, NULL);

    // Clear this song
    ray->songEffect            = NO_SONG;
    ray->instrumentSongPlaying = false;
}
