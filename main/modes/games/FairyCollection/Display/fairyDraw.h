#pragma once

//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"

#include "nameList.h"
#include "wsg.h"

//==============================================================================
// Defines
//==============================================================================

#define FAIRY_WIDTH    48
#define FAIRY_HEIGHT   48
#define JAR_WIDTH      64
#define BOTTLE_OFFSET  10
#define PED_OFFSET     BOTTLE_OFFSET + 56
#define PED_MAX_HEIGHT 28
#define JAR_HEIGHT     (64 + BOTTLE_OFFSET + PED_MAX_HEIGHT)

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    savedProfile_t* fsp;
    wsg_t imgs[3];
    wsg_t cardImg;
    // Animation
    int x, y;               // Position
    int xMax, yMax;         // Max deviation
    int xAng, yAng;         // Current angle
    int64_t xStep, yStep;   // Rate of change
    int64_t xAccum, yAccum; // step accumulators
    bool animInit;          // If animations are initialized
} drawFairy_t;

//==============================================================================
// Function Definitions
//==============================================================================

/// @brief Generates the back layer of the jar
/// @param f fairy data
/// @param wsg WSG to save to
void fcGenerateFairyBGImage(fairy_t* fairy, wsg_t* wsg);

/// @brief Generates only the fairy if required
/// @param f fairy data
/// @param wsg WSG to save to
void fcGenerateFairyImage(fairy_t* fairy, wsg_t* wsg);

/// @brief Generates the front layer of the jar
/// @param f fairy data
/// @param wsg WSG to save to
void fcGenerateBottleImage(fairy_t* fairy, wsg_t* wsg);

/// @brief Generates all fairy images and the ID card bg
/// @param f fairy data
void fcGenerateFairy(drawFairy_t* f);

/// @brief Generates a randomize fairy
/// @param df Fairy Data
void fcGenerateRandomFairy(drawFairy_t* df);

/// @brief Frees all generated images
/// @param f fairy data
void fcFreeFairyImgs(drawFairy_t* f);

/// @brief Runs the animation code on the fairy
/// @param f fairy data
/// @param elapsedUs time since last frame in us
void fcFairyAnimate(drawFairy_t* f, int64_t elapsedUs);

/// @brief Draws the fairy at the specified location
/// @param f Fairy data
/// @param x x coord
/// @param y y coord
/// @param scale Scale to draw at
/// @param regenerate If the images should be re-rendered. Use if the fairy is updating
void fcDrawFairy(drawFairy_t* f, int x, int y, int scale, bool regenerate);

/// @brief Draws the profile card
/// @param f fairy data
/// @param font font to use
/// @param nd Name data
/// @param elapsedUs Time since last frame
void fcDrawFairyCard(drawFairy_t* f, font_t* font, nameData_t* nd, int64_t elapsedUs);
