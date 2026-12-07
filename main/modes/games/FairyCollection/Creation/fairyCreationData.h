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
    int optionSelection;
    int options[FC_OPT_COUNT];
    fairyWsg_t f;
    profileCard_t* card;
    bool displayFairy;
} fcCreationData_t;