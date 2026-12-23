//==============================================================================
// Includes
//==============================================================================

#include "fairyCollectionData.h"

//==============================================================================
// Consts
//==============================================================================

/* const int fairyMaxList[FC_OPT_COUNT] = {
    FC_NUM_YEAR_OPTIONS, FC_AT_COUNT,  FC_CARD_COUNT, FC_NONE,       FC_SHAPE_COUNT, FC_CHARM_COUNT,
    FC_DECO_COUNT,       FC_PED_COUNT, FC_COL_COUNT,  FC_WING_COUNT, FC_BODY_COUNT,  FC_AURA_COUNT,
}; */
const char* const nvsStrs[] = {
    "fairy-col", "user-fairy", "user-card", "spp-saved", "spp-nextIdx", "fc-bg",
};

// User facing Text
/* const char* const fcOptionTypes[] = {
    "Years Attended:", "Type of Attendee:", "Card Background:",  "Team:",
    "Bottle shape:",   "Bottle Charm:",     "Bottle filling:",   "Bottle Pedestal:",
    "Fairy Colors:",   "Fairy Wing Shape:", "Fairy Ball Shape:", "Fairy Aura:",
}; */
const char* const fcAttendeeText[] = {
    "Attendee",     "Staff", "Volunteer", "Guest",  "Performer", "Cosplayer", "Maker", "Panelist",
    "Photographer", "Gamer", "Developer", "Artist", "Musician",  "Partier",   "Furry", "Pinball Wizard",
};
/* const char* const fcCardText[] = {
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
    "Donut", "Fairy", "Frog", "Heart", "Huh", "Hyut", "Stupie", "Skull",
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
    "No Wings", "Bat", "Classic", "Crystal", "Dragonfly", "Feather", "Monarch", "Small",
};
const char* const fcBodyText[] = {
    "Bisected", "Heart", "Oval", "Round", "Square", "Teardrop", "Tomi", "Triangle",
};
const char* const fcAuraText[] = {
    "No Aura", "Bubbly", "Ghoulish", "Lovely", "Autumnal", "Musical", "Stinky", "Sudsy",
}; */

// Images
const cnfsFileIdx_t fcJarImages[] = {
    FC_JAR_CAT_WSG, FC_JAR_CUBE_WSG,    FC_JAR_ERLENMEYER_WSG, FC_JAR_HOURGLASS_WSG,
    FC_JAR_JUG_WSG, FC_JAR_PERFUME_WSG, FC_JAR_ROUND_WSG,      FC_JAR_STAR_WSG,
};
const cnfsFileIdx_t fcCharmImages[] = {
    FC_CHARM_DONUT_WSG, FC_CHARM_FAIRY_WSG, FC_CHARM_FROG_WSG,   FC_CHARM_HEART_WSG,
    FC_CHARM_HUH_WSG,   FC_CHARM_HYUT_WSG,  FC_CHARM_STUPIE_WSG, FC_CHARM_SKULL_WSG,
};
const cnfsFileIdx_t fcDecoImages[] = {
    FC_NO_IMAGE_WSG,   FC_DECO_AV_WSG,      FC_DECO_BEANS_WSG,     FC_DECO_DICE_WSG,
    FC_DECO_GRASS_WSG, FC_DECO_MARBLES_WSG, FC_DECO_MUSHROOMS_WSG, FC_DECO_PAINTS_WSG,
};
const cnfsFileIdx_t fcPedestalImages[] = {
    FC_PEDESTAL_BOOK_WSG,  FC_PEDESTAL_MAT_WSG,    FC_PEDESTAL_MUSHROOM_WSG, FC_PEDESTAL_PARCHMENT_WSG,
    FC_PEDESTAL_STONE_WSG, FC_PEDESTAL_SUMMON_WSG, FC_PEDESTAL_TEA_WSG,      FC_PEDESTAL_WOOD_WSG,
};
const cnfsFileIdx_t fcWingImages[] = {
    FC_NO_IMAGE_WSG,     FC_WINGS_BAT_WSG,     FC_WINGS_CLASSIC_WSG, FC_WINGS_CRYSTAL_WSG,
    FC_WINGS_DRAGON_WSG, FC_WINGS_FEATHER_WSG, FC_WINGS_MONARCH_WSG, FC_WINGS_SMALL_WSG,
};
const cnfsFileIdx_t fcBodyImage[] = {
    FC_BODY_BISECT_WSG,
    FC_BODY_HEART_WSG,
    FC_BODY_OVAL_WSG,
    FC_BODY_ROUND_WSG,
    FC_BODY_SQUARE_WSG,
    /* FC_BODY_STAR_WSG, */ FC_BODY_TEARDROP_WSG,
    FC_BODY_TOMI_WSG,
    FC_BODY_TRIANGLE_WSG,
};
const cnfsFileIdx_t fcAuraImages[] = {
    FC_NO_IMAGE_WSG,
    /* FC_AURA_BATS_WSG, */ FC_AURA_BUBBLES_WSG,
    FC_AURA_GHOULISH_WSG,
    FC_AURA_HEARTS_WSG,
    FC_AURA_LEAVES_WSG,
    FC_AURA_NOTES_WSG,
    FC_AURA_STINK_WSG,
    FC_AURA_SUDS_WSG,
};
const cnfsFileIdx_t fcCardImages[] = {
    FC_CARD_ROULETTE_WSG,    FC_CARD_BIG_BUG_WSG,  FC_CARD_PROPHECY_WSG, FC_CARD_ZELDAMAP_WSG,
    FC_CARD_FRUIT_WSG,       FC_CARD_NATURE_WSG,   FC_CARD_URINAL_WSG,   FC_CARD_BEAN_CATCH_WSG,
    FC_CARD_BOMBADEETLE_WSG, FC_CARD_TEMPLATE_WSG, FC_CARD_TEMPLATE_WSG, FC_CARD_TEMPLATE_WSG,
    FC_CARD_TEMPLATE_WSG,    FC_CARD_TEMPLATE_WSG, FC_CARD_TEMPLATE_WSG, FC_CARD_TEMPLATE_WSG,
}; // FIXME: Add all cards