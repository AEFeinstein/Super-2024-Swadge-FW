#pragma once

//==============================================================================
// Includes
//==============================================================================

#include <inttypes.h>
#include <stdbool.h>

#include "trophy.h"
#include "font.h"
#include "cnfs_image.h"

//==============================================================================
// Defines
//==============================================================================

#define FC_MAX_NUM_FAIRIES  300
#define FC_NUM_YEAR_OPTIONS 16

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    FC_NAMESPACE,
    FC_USER_FAIRY,
    FC_USER_CARD,
    FC_SPP_SAVED,
    FC_SPP_NEXT_IDX,
    FC_BG,
} fcNvsKeys_t;

typedef enum
{
    FC_OPT_SHAPE,
    FC_OPT_PEDESTAL,
    FC_OPT_DECO,
    FC_OPT_CHARM,
    FC_OPT_BODY,
    FC_OPT_COLOR,
    FC_OPT_WING,
    FC_OPT_AURA,
    FC_OPT_ATTENDEE,
    FC_OPT_YEAR,
    FC_OPT_CARD,
    FC_OPT_TEAM,
    FC_OPT_COUNT
} fcOptionTypes_t;

typedef enum
{
    FC_BG_GREENHOUSE,
    FC_BG_FOREST,
    FC_BG_BOOKSHELF,
    FC_BG_LAB,
} fcBGOptionsEnum;

typedef enum
{
    FC_AT_ATTENDEE,
    FC_AT_STAFF,
    FC_AT_VOLUNTEER,
    FC_AT_GUEST,
    FC_AT_PERFORMER,
    FC_AT_COSPLAYER,
    FC_AT_MAKER,
    FC_AT_PANELIST,
    FC_AT_PHOTOGRAPHER,
    FC_AT_GAMER,
    FC_AT_DEVELOPER,
    FC_AT_ARTIST,
    FC_AT_MUSICIAN,
    FC_AT_PARTIER,
    FC_AT_FURRY,
    FC_AT_PINBALL_WIZARD,
    FC_AT_COUNT
} fcAttendeeType_t;

typedef enum
{ // FIXME: Add proper card names here
    FC_CARD_ROULETTE,
    FC_CARD_BIG_BUG,
    FC_CARD_PROPHECY,
    FC_CARD_ZELDAMAP,
    FC_CARD_FRUIT,
    FC_CARD_NATURE,
    FC_CARD_URINAL,
    FC_CARD_BEAN_CATCH,
    FC_CARD_BOMBADEETLE,
    FC_CARD_ORANGE,
    FC_CARD_YELLOW,
    FC_CARD_GREEN,
    FC_CARD_BLUE,
    FC_CARD_INDIGO,
    FC_CARD_VIOLET,
    FC_CARD_WHITE,
    FC_CARD_COUNT
} fcProfileCards_t;

typedef enum
{
    FC_UNSET,
    FC_BLUE,
    FC_RED,
    FC_YELLOW,
    // FC_NONE // Count + unset
} fcTeams_t;

typedef enum
{
    FC_SHAPE_CAT,
    FC_SHAPE_CUBE,
    FC_SHAPE_ERLENMEYER,
    FC_SHAPE_HOURGLASS,
    FC_SHAPE_JUG,
    FC_SHAPE_PERFUME,
    FC_SHAPE_ROUND,
    FC_SHAPE_STAR,
    FC_SHAPE_COUNT
} fcShape_t;

typedef enum
{
    // FC_CHARM_NONE,
    FC_CHARM_DONUT,
    FC_CHARM_FAIRY,
    FC_CHARM_FROG,
    FC_CHARM_HEART,
    FC_CHARM_HUH,
    FC_CHARM_HYUT,
    // FC_CHARM_MEOWROK,
    // FC_CHARM_NOTES,
    // FC_CHARM_SMILE,
    FC_CHARM_STUPIE,
    // FC_CHARM_SWORD,
    FC_CHARM_SKULL,
    FC_CHARM_COUNT
} fcCharm_t;

typedef enum
{
    FC_DECO_NONE,
    FC_DECO_AV,
    FC_DECO_BEANS,
    // FC_DECO_CRYSTALS,
    FC_DECO_DICE,
    FC_DECO_GRASS,
    FC_DECO_MARBLES,
    FC_DECO_MUSHROOMS,
    FC_DECO_PAINT,
    FC_DECO_COUNT
} fcDecoration_t;

typedef enum
{
    // FC_PED_NONE,
    FC_PED_BOOK,
    // FC_PED_DOILY,
    FC_PED_MAT,
    FC_PED_MUSHROOM,
    FC_PED_PARCHMENT,
    FC_PED_STONE,
    FC_PED_SUMMON,
    FC_PED_PLATE,
    FC_PED_WOOD,
    FC_PED_COUNT
} fcPedestal_t;

typedef enum
{
    FC_COL_PINK,
    FC_COL_RED,
    FC_COL_BLUE,
    FC_COL_GREEN,
    FC_COL_YELLOW,
    FC_COL_PURPLE,
    FC_COL_GRAY,
    FC_COL_ORANGE,
    FC_COL_COUNT
} fcColor_t;

typedef enum
{
    FC_WING_NONE,
    FC_WING_BAT,
    FC_WING_CLASSIC,
    FC_WING_CRYSTAL,
    FC_WING_DRAGON,
    FC_WING_FEATHER,
    FC_WING_MONARCH,
    FC_WING_SMALL,
    FC_WING_COUNT
} fcWing_t;

typedef enum
{
    FC_BODY_BISECT,
    FC_BODY_HEART,
    FC_BODY_OVAL,
    FC_BODY_ROUND,
    FC_BODY_SQUARE,
    // FC_BODY_STAR,
    FC_BODY_TEARDROP,
    FC_BODY_TOMI,
    FC_BODY_TRIANGLE,
    FC_BODY_COUNT
} fcBody_t;

typedef enum
{
    FC_AURA_NONE,
    // FC_AURA_BAT,
    FC_AURA_BUBBLES,
    FC_AURA_GHOULISH,
    FC_AURA_HEART,
    FC_AURA_LEAVES,
    FC_AURA_NOTES,
    FC_AURA_STINK,
    FC_AURA_SUDS,
    FC_AURA_COUNT
} fcAura_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct __attribute__((packed))
{
    uint8_t shape    : 3;
    uint8_t charm    : 3;
    uint8_t filling  : 3;
    uint8_t pedestal : 3;
    uint8_t color    : 3;
    uint8_t wing     : 3;
    uint8_t body     : 3;
    uint8_t aura     : 3;
} fairy_t;

typedef struct __attribute__((packed))
{
    uint8_t years        : 4; // 1-15, 15+
    uint8_t attendeeType : 4;
    uint8_t cardBG       : 4;
    uint8_t team         : 2;
    bool initialized     : 1; // If fairy is initialized
    bool favorite        : 1;
} profileCard_t;

typedef struct __attribute__((packed))
{
    int32_t packedName;
    uint32_t timeOfPacket;
    packedTrophy_t pt;
    uint8_t mac[3];
    uint8_t timesSeen;
    uint16_t totalScore;
    fairy_t fairy;
    profileCard_t pCard;
} savedProfile_t;

//==============================================================================
// Consts
//==============================================================================

// TODO: Clean up unused text and images
// extern const int fairyMaxList[];
extern const char* const nvsStrs[];
extern const char* const fcAttendeeText[];
/* extern const char* const fcOptionTypes[];
extern const char* const fcCardText[];
extern const char* const fcTeamText[];
extern const char* const fcShapeText[];
extern const char* const fcCharmText[];
extern const char* const fcDecoText[];
extern const char* const fcPedestalText[];
extern const char* const fcColorsText[];
extern const char* const fcWingText[];
extern const char* const fcBodyText[];
extern const char* const fcAuraText[]; */

extern const cnfsFileIdx_t fcJarImages[];
extern const cnfsFileIdx_t fcCharmImages[];
extern const cnfsFileIdx_t fcDecoImages[];
extern const cnfsFileIdx_t fcPedestalImages[];
extern const cnfsFileIdx_t fcWingImages[];
extern const cnfsFileIdx_t fcBodyImage[];
extern const cnfsFileIdx_t fcAuraImages[];
extern const cnfsFileIdx_t fcCardImages[];