#ifndef BEANCATCH_TABLES_INCLUDED
#define BEANCATCH_TABLES_INCLUDED

//==============================================================================
// Includes
//==============================================================================
#include <inttypes.h>
#include "cnfs_image.h"

//==============================================================================
// Constants
//==============================================================================
#define BC_SEGMENTS_SIZE             44
#define BC_DIFFICULTY_MAX_BEANS_SIZE 17

//==============================================================================
// Macros
//==============================================================================

//==============================================================================
// Typedefs
//==============================================================================

//==============================================================================
// Structs
//==============================================================================

// typedef struct
// {
//     int32_t size;
//     vec_t collisionPoints[];
// } mg_EntityTileCollisionPointList_t;

// typedef struct
// {
//     const mg_EntityTileCollisionPointList_t* bottomEdge;
//     const mg_EntityTileCollisionPointList_t* topEdge;
//     const mg_EntityTileCollisionPointList_t* rightEdge;
//     const mg_EntityTileCollisionPointList_t* leftEdge;
// } mg_EntityTileCollider_t;

typedef struct
{
    uint16_t wsgIndex;
    uint32_t x;
    uint32_t y;
} bc_LcdSegment_t;

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    BC_ST_NULL,
    BC_ST_ACL,
    BC_ST_CLOCK,
    BC_ST_GAME,
    BC_ST_MISS,
    BC_ST_MISS_CLEAR,
    BC_ST_GAME_OVER,
    BC_ST_PAUSE
} bc_gameStateEnum_t;

typedef enum
{
    BC_GAME_LEVEL_NULL,
    BC_GAME_LEVEL_A,
    BC_GAME_LEVEL_B
} bc_gameLevelIndex_t;

typedef enum
{
    BC_WSG_BEAN_UL_00,
    BC_WSG_BEAN_UL_01,
    BC_WSG_BEAN_UL_02,
    BC_WSG_BEAN_UL_03,
    BC_WSG_BEAN_UL_04,
    BC_WSG_BEAN_DL_00,
    BC_WSG_BEAN_DL_01,
    BC_WSG_BEAN_DL_02,
    BC_WSG_BEAN_DL_03,
    BC_WSG_BEAN_DL_04,
    BC_WSG_BEAN_UR_00,
    BC_WSG_BEAN_UR_01,
    BC_WSG_BEAN_UR_02,
    BC_WSG_BEAN_UR_03,
    BC_WSG_BEAN_UR_04,
    BC_WSG_BEAN_DR_00,
    BC_WSG_BEAN_DR_01,
    BC_WSG_BEAN_DR_02,
    BC_WSG_BEAN_DR_03,
    BC_WSG_BEAN_DR_04,
    BC_WSG_BEAN_DROP_L,
    BC_WSG_BEAN_DROP_R,
    BC_WSG_PLAYER_UL,
    BC_WSG_PLAYER_DL,
    BC_WSG_PLAYER_UR,
    BC_WSG_PLAYER_DR,
    BC_WSG_BEANBERT_L,
    BC_WSG_BEANBERT_R,
    BC_WSG_SWEARING,
    BC_WSG_BUBBLE_PTR_L,
    BC_WSG_BUBBLE_PTR_R,
    BC_WSG_EGGY_DEVITO,
    BC_WSG_STRIKE_LBL,
    BC_WSG_STRIKE_ICON,
    BC_WSG_GAME_A_LBL,
    BC_WSG_GAME_B_LBL,
    BC_WSG_AM_LABEL,
    BC_WSG_PM_LABEL,
    BC_WSG_ALARM_ICON,
    BC_WSG_ALARM_ANIM_1,
    BC_WSG_ALARM_ANIN_2,
    BC_WSG_HOURS_SEP,
    BC_WSG_BEAN_CATCH_BG,
    BC_WSG_BOTTOM_LBL,
    BC_WSG_TOP_LABEL,
    BC_WSG_SIZE
} bc_wsgIndex_t;

typedef enum
{
    BC_SEG_BEAN_UL_00,
    BC_SEG_BEAN_UL_01,
    BC_SEG_BEAN_UL_02,
    BC_SEG_BEAN_UL_03,
    BC_SEG_BEAN_UL_04,
    BC_SEG_BEAN_DL_00,
    BC_SEG_BEAN_DL_01,
    BC_SEG_BEAN_DL_02,
    BC_SEG_BEAN_DL_03,
    BC_SEG_BEAN_DL_04,
    BC_SEG_BEAN_UR_00,
    BC_SEG_BEAN_UR_01,
    BC_SEG_BEAN_UR_02,
    BC_SEG_BEAN_UR_03,
    BC_SEG_BEAN_UR_04,
    BC_SEG_BEAN_DR_00,
    BC_SEG_BEAN_DR_01,
    BC_SEG_BEAN_DR_02,
    BC_SEG_BEAN_DR_03,
    BC_SEG_BEAN_DR_04,
    BC_SEG_BEAN_DROP_L,
    BC_SEG_BEAN_DROP_R,
    BC_SEG_PLAYER_UL,
    BC_SEG_PLAYER_DL,
    BC_SEG_PLAYER_UR,
    BC_SEG_PLAYER_DR,
    BC_SEG_BEANBERT_L,
    BC_SEG_BEANBERT_R,
    BC_SEG_SWEARING,
    BC_SEG_BUBBLE_PTR_L,
    BC_SEG_BUBBLE_PTR_R,
    BC_SEG_EGGY_DEVITO,
    BC_SEG_STRIKE_LBL,
    BC_SEG_STRIKE_ICON_00,
    BC_SEG_STRIKE_ICON_01,
    BC_SEG_STRIKE_ICON_02,
    BC_SEG_GAME_A_LBL,
    BC_SEG_GAME_B_LBL,
    BC_SEG_AM_LABEL,
    BC_SEG_PM_LABEL,
    BC_SEG_ALARM_ICON,
    BC_SEG_ALARM_ANIM_1,
    BC_SEG_ALARM_ANIN_2,
    BC_SEG_HOURS_SEP,
    BC_SEG_BEAN_CATCH_BG,
    BC_SEG_BOTTOM_LBL,
    BC_SEG_TOP_LABEL
} bc_segmentIndex_t;

typedef enum
{
    BC_CONVEYOR_NULL = -1,
    BC_CONVEYOR_LU,
    BC_CONVEYOR_RU,
    BC_CONVEYOR_LD,
    BC_CONVEYOR_RD,
    BC_CONVEYOR_SIZE
} bc_conveyorIndex_t;

typedef enum
{
    BC_SOUND_BEEP_CONVEYOR_LU_CHORD_A,
    BC_SOUND_BEEP_CONVEYOR_RU_CHORD_A,
    BC_SOUND_BEEP_CONVEYOR_LD_CHORD_A,
    BC_SOUND_BEEP_CONVEYOR_RD_CHORD_A,
    BC_SOUND_BEEP_CONVEYOR_LU_CHORD_B,
    BC_SOUND_BEEP_CONVEYOR_LD_CHORD_B,
    BC_SOUND_BEEP_CONVEYOR_LU_CHORD_C,
    BC_SOUND_BEEP_CONVEYOR_LD_CHORD_C,
    BC_SOUND_BEEP_CONVEYOR_LU_CHORD_D,
    BC_SOUND_BEEP_CONVEYOR_LD_CHORD_E,
    BC_SOUND_BEEP_CONVEYOR_RU_CHORD_F,
    BC_SOUND_BEEP_CONVEYOR_LU_CHORD_I,
    BC_SOUND_SCORE_POINT,
    BC_SOUND_STRIKE,
    BC_SOUND_INDEX_MAX
} bc_soundIndex_t;

//==============================================================================
// Extern Variables
//==============================================================================

extern const cnfsFileIdx_t BC_WSGS[];
extern const bc_LcdSegment_t BC_LCD_SEGMENTS[BC_SEGMENTS_SIZE];
extern const uint16_t BC_DIFFICULTY_MAX_BEANS[BC_DIFFICULTY_MAX_BEANS_SIZE];
extern const cnfsFileIdx_t BC_SOUND_MAP[];
extern const bc_soundIndex_t BC_SOUND_CHORDS[10][4];

#endif