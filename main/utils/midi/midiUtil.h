#pragma once

#include <stdint.h>
#include "fp_math.h"
#include "midiPlayer.h"

/**
 * @brief Calculate the frequency of a MIDI note bent by a pitch wheel setting
 *
 * @param noteId The MIDI note ID to bend
 * @param pitchWheel The 14-bit MIDI pitch wheel value
 * @return uq16_16 The note frequency as a UQ16.16 value
 */
uq16_16 bendPitchWheel(uint8_t noteId, uint16_t pitchWheel);

/**
 * @brief Calculate the new note frequency resulting from a pitch bend
 *
 * @param freq The frequency, in Hertz, of the note
 * @param bendCents The number of cents to bend the note, between -100 and 100 inclusive
 * @return uq16_16 The note frequency as a UQ16.16 value
 */
uq16_16 bendPitchFreq(uq16_16 freq, int32_t bendCents);

/**
 * @brief Returns the center frequency for a given MIDI note
 *
 * @param note The MIDI note ID
 * @return uq16_16 The note frequency in a fixed point with 16 bits of decimal precision
 */
uq16_16 getNoteFreq(int note);


/**
 * @brief Returns the constant name of the percussion value assigned to the given MIDI note
 *
 * @param n A value from percussionNote_t or a MIDI note ID
 * @return const char* A pointer to a string containing name of the percussion value
 */
const char* getDrumName(percussionNote_t n);
