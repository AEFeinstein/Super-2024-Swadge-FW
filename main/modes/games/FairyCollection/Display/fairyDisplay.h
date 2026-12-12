#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"
#include "fairyDraw.h"
#include "wsg.h"
#include "geometry.h"

//==============================================================================
// Defines
//==============================================================================

#define NUM_PER_PAGE 20

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    drawFairy_t f[FC_MAX_NUM_FAIRIES];
    rectangle_t jarRects[NUM_PER_PAGE];
    rectangle_t cursorRect;
    rectangle_t buttons[2];
    wsg_t* bgImgs;
    wsg_t* mgImgs;
    wsg_t cursor;
    wsg_t arrow[2];
    int xPos, yPos;
    int cursorX, cursorY;
    int pageNum;
    int fairyIndex;
    int scale;
    bool drawCard;
} fcspField_t;

//==============================================================================
// Function definitions
//==============================================================================

void fcInitSPField(fcspField_t* fcspf, savedProfile_t sps[], int settingVal, bool night);

void fcDeInitSPField(fcspField_t* fcspf);

bool fcRunSPField(fcspField_t* fcspf);

void fcDrawSPField(fcspField_t* fcspf, font_t* font, font_t* halfFont, font_t* smallFont, int64_t elapsedUs);