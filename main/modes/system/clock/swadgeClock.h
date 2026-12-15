#pragma once

#include "swadge.h"

extern swadgeMode_t clockMode;

void setDefaultTime(void);
void beginClockTutorial(void);
void endClockTutorial(void);
bool clockTutorialIsComplete(void);
