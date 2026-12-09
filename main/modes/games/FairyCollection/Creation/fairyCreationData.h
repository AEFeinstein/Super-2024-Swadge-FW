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
    wsg_t* optionImgs;
    wsg_t pointer;
    fairyWsg_t f;
    profileCard_t* card;
    bool touched;
    bool firstTouch;
} fcCreationData_t;