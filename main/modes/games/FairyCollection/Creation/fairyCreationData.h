#pragma once

//==============================================================================
// Define
//==============================================================================

#include "fairyCollectionData.h"
#include "wsg.h"

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    int optionSelection;
    int options[FC_OPT_COUNT];
    fairy_t* fairy;
    wsg_t fImage;
    profileCard_t* card;
    bool displayFairy;
} fcCreationData_t;