#pragma once

#include "swadge.h"

extern swadgeMode_t clockMode;

void setDefaultTime(void);
bool initClockTutorialHandoff(void);
bool beginClockTutorial(int32_t stepIndex);
bool completeClockTutorial(void);
bool getClockTutorialStepIndex(int32_t* stepIndex);
bool clockTutorialIsComplete(void);
bool endClockTutorial(void);
