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

#define FAIRY_WIDTH   48
#define FAIRY_HEIGHT  48
#define JAR_WIDTH     64
#define BOTTLE_OFFSET 10
#define PED_OFFSET    6
#define JAR_HEIGHT    (64 + BOTTLE_OFFSET + PED_OFFSET)

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    fairy_t* fairy;
    wsg_t imgs[3];
} fairyWsg_t;

//==============================================================================
// Function Definitions
//==============================================================================

void fcGenerateFairyBGImage(fairy_t* fairy, wsg_t* wsg);

void fcGenerateFairyImage(fairy_t* fairy, wsg_t* wsg);

void fcGenerateBottleImage(fairy_t* fairy, wsg_t* wsg);

void fcDrawFairy(fairyWsg_t* f, int x, int y, int fx, int fy, int scale, bool regenerate);

void fcDrawFairyCard(profileCard_t* card, fairy_t* fairy, nameData_t* nd, font_t* font);
