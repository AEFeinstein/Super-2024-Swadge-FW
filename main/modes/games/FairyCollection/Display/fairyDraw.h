#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"

#include "nameList.h"
#include "wsg.h"

//==============================================================================
// Defines
//==============================================================================

#define FAIRY_WIDTH    48
#define FAIRY_HEIGHT   48
#define JAR_WIDTH      64
#define BOTTLE_OFFSET  10
#define PED_OFFSET     BOTTLE_OFFSET + 56
#define PED_MAX_HEIGHT 28
#define JAR_HEIGHT     (64 + BOTTLE_OFFSET + PED_MAX_HEIGHT)

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    fairy_t* fairy;
    wsg_t imgs[3];
    // Animation
    int x, y;               // Position
    int xMax, yMax;         // Max deviation
    int xAng, yAng;         // Current angle
    int64_t xStep, yStep;   // Rate of change
    int64_t xAccum, yAccum; // step accumulators
    bool animInit;          // If animations are initialized
} fairyWsg_t;

//==============================================================================
// Function Definitions
//==============================================================================

void fcGenerateFairyBGImage(fairy_t* fairy, wsg_t* wsg);

void fcGenerateFairyImage(fairy_t* fairy, wsg_t* wsg);

void fcGenerateBottleImage(fairy_t* fairy, wsg_t* wsg);

void fcFairyAnimate(fairyWsg_t* f, int64_t elapsedUs);

void fcDrawFairy(fairyWsg_t* f, int x, int y, int scale, bool regenerate);

void fcDrawFairyCard(profileCard_t* card, fairy_t* fairy, nameData_t* nd, font_t* font);
