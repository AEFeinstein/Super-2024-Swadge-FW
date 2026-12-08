#pragma once

//==============================================================================
// Define
//==============================================================================

#include "fairyCollectionData.h"
#include "fairyDraw.h"
#include "wsg.h"

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    int selection;
    int optionSel;
    int options[FC_OPT_COUNT];
    wsg_t* tabImgs;
    fairyWsg_t f;
    profileCard_t* card;
} fcCreationData_t;