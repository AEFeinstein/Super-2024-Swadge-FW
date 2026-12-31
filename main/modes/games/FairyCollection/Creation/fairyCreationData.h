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
    CS_NAME = 8,
    CS_ATTENDEE,
    CS_YEARS,
    CS_CARD,
    CS_SAVE,
    CS_QUIT,
} CreatorState_t;

//==============================================================================
// Struct
//==============================================================================

typedef struct
{
    CreatorState_t state;
    drawFairy_t df;
    int optionSel;
    int otherSel;
    int options[FC_OPT_COUNT];
    wsg_t* tabImgs;
    wsg_t* optionImgs;
    wsg_t* cardImgs;
    wsg_t pointer;
    wsg_t arrows[2];
    wsg_t background;
    int64_t timer;
    nameData_t* nd;
    bool drawArrows;
    bool touched;
    bool firstTouch;
    bool displayCard;
} fcCreationData_t;