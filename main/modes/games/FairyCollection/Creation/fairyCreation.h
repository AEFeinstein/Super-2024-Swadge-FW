#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCreationData.h"

//==============================================================================
// Functions declarations
//==============================================================================

void fcInitCreation(fcCreationData_t* fcdd, savedProfile_t* sp);

void fcDeInitCreation(fcCreationData_t* fcdd);

bool fcRunCreation(fcCreationData_t* fcdd);

void fcDrawCreation(fcCreationData_t* fcdd, font_t* font, int64_t elapsedUs);