#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"
#include "wsg.h"

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    savedProfile_t spFairies[FC_MAX_NUM_FAIRIES];
    wsg_t jars [FC_MAX_NUM_FAIRIES];
    wsg_t fairies [FC_MAX_NUM_FAIRIES];
    int fairyIndex;
    bool drawingFairy;
} fcspField_t;

//==============================================================================
// Function definitions
//==============================================================================

bool fcRunSPField(fcspField_t* fcspf);

void fcDrawSPField(fcspField_t* fcspf, font_t* font, int64_t elapsedUs);