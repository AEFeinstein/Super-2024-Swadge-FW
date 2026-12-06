//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"

//==============================================================================
// Consts
//==============================================================================

const int fairyMaxList[FC_OPT_COUNT] = {
    FC_NUM_YEAR_OPTIONS, FC_AT_COUNT,  FC_CARD_COUNT, FC_NONE,       FC_SHAPE_COUNT, FC_CHARM_COUNT,
    FC_DECO_COUNT,       FC_PED_COUNT, FC_COL_COUNT,  FC_WING_COUNT, FC_BALL_COUNT,  FC_AURA_COUNT,
};
const char* const nvsStrs[] = {
    "fairy-col", "user-fairy", "user-card", "spp-saved", "spp-nextIdx",
};
const char* const fcOptionTypes[] = {
    "Years Attended:", "Type of Attendee:", "Card Background:",  "Team:",
    "Bottle shape:",   "Bottle Charm:",     "Bottle filling:",   "Bottle Pedestal:",
    "Fairy Colors:",   "Fairy Wing Shape:", "Fairy Ball Shape:", "Fairy Aura:",
};
const char* const fcAttendeeText[] = {
    "Attendee",     "Staff", "Volunteer", "Guest",  "Performer", "Cosplayer", "Maker", "Panelist",
    "Photographer", "Gamer", "Developer", "Artist", "Musician",  "Partier",   "Furry", "Pinball Wizard",
};
const char* const fcCardText[] = {
    "Scrolls", "Pac-Man", "Sheet Music", "Unused1", "Unused2", "Unused3", "Unused4", "Unused5",
    "Red",     "Orange",  "Yellow",      "Green",   "Blue",    "Indigo",  "Violet",  "White",
};
const char* const fcTeamText[] = {
    "Blue",
    "Red",
    "Yellow",
    "Unset",
};
const char* const fcShapeText[] = {
    "Cat", "Cube", "Erlenmeyer", "Hourglass", "Jug", "Perfume", "Round", "Star",
};
const char* const fcCharmText[] = {
    "Donut", "Fairy", "Frog", "Heart", "Huh", "Hyut", "Stupie", "Skull"
};
const char* const fcDecoText[] = {
    "No decoration", "AV Cables", "Beans", "Dice", "Grass", "Marbles", "Mushrooms", "Paint Supplies",
};
const char* const fcPedestalText[] = {
    "Book", "Mat", "Mushroom", "Parchment", "Stone", "Summoning circle", "Tea Plate", "Wood",
};
const char* const fcColorsText[] = {
    "Pink", "Red", "Blue", "Green", "Yellow", "Purple", "Gray", "Orange",
};
const char* const fcWingText[] = {
    "No Wings", "Bat", "Classic", "Crystal", "Dragon", "Feather", "Monarch", "Small",
};
const char* const fcBallText[] = {
    "Circular", "Oval", "Two segments", "Tomi", "Teardrop", "UNUSED1", "UNUSED2", "UNUSED3",
};
const char* const fcAuraText[] = {
    "No Aura", "Bubbly", "Ghoulish", "Lovely", "Autumnal", "Musical", "Stinky", "Sudsy",
};