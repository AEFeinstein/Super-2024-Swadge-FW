#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"
#include "fairyDraw.h"
#include "wsg.h"

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    savedProfile_t spFairies[FC_MAX_NUM_FAIRIES];
    fairyWsg_t f[FC_MAX_NUM_FAIRIES];
    wsg_t* bgImgs;
    wsg_t cursor;
    int xPos, yPos;
    int cursorX, cursorY;
    int pageNum;
    int fairyIndex;
    bool drawCard;
} fcspField_t;

//==============================================================================
// Function definitions
//==============================================================================

bool fcRunSPField(fcspField_t* fcspf);

void fcDrawSPField(fcspField_t* fcspf, font_t* font, int64_t elapsedUs);