#pragma once

#include "swadge.h"

typedef struct
{
    const char* name;
    const int16_t table[256];
} thereminWaveform_t;

extern const thereminWaveform_t thereminWaveforms[5];
