#pragma once

#include "cnfs.h"

#define PM_NUM_IMAGES  4
#define PM_NUM_MODES   6
#define PM_NUM_HOBBIES 4

typedef struct
{
    char* name;
    char* username;
    char* modes[PM_NUM_MODES];
    char* modeRoles[PM_NUM_MODES];
    char* hobbies[PM_NUM_HOBBIES];
    char* desc;
    char* quote;
    char* song;
    char* sMedia;
    paletteColor_t bgCol;
    paletteColor_t textHighlight;
    paletteColor_t textCol;
    // 3 pictures of the dev + 1 pic later (pets?)
    cnfsFileIdx_t img[PM_NUM_IMAGES];
} profile_t;
