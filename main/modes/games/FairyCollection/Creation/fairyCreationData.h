#pragma once

//==============================================================================
// Define
//==============================================================================

#include "fairyCollectionData.h"
#include "fairyDraw.h"
#include "wsg.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    CS_FAIRY,
    CS_NAME,
    CS_YEARS,
    CS_ATTENDEE,
    CS_SAVE,
    CS_CARD,
} CreatorState_t;

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    CreatorState_t state;
    drawFairy_t df;
    int optionSel;
    int options[FC_OPT_COUNT];
    wsg_t* tabImgs;
    wsg_t* optionImgs;
    wsg_t pointer;
    wsg_t arrows[2];
    int64_t timer;
    bool drawArrows;
    bool touched1;
    bool touched2;
    bool firstTouch;
} fcCreationData_t;