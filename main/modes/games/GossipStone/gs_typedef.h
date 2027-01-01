#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <wsg.h>
#include <vector2d.h>

#define DECIMAL_BITS      4
#define NUM_ASSETS        GS_NO_ASSET      // The number of gs_asset_t
#define NUM_PALETTES      GS_COUNT_PALETTE // The number of wsgPalette_t
#define MAX_LERP_AMOUNT   30000
#define TILE_FIELD_WIDTH  266 // matches the level wsg graphic width
#define TILE_FIELD_HEIGHT 226 // matches the level wsg graphic height

extern const char gs_key_attendeesMisery[];
extern const char gs_key_gossipProgress[];

typedef struct gs_entity_t gs_entity_t;
typedef struct gs_gameData_t gs_gameData_t;
typedef struct gs_tilemap_t gs_tilemap_t;
typedef struct gs_hitInfo_t gs_hitInfo_t;
typedef struct gs_tileInfo_t gs_tileInfo_t;

typedef void (*gs_callbackFunction_t)(gs_entity_t* self);

typedef enum __attribute__((packed))
{
    GS_SKY_GRADIENT_ASSET,
    GS_HILL_ASSET,
    GS_MOON_ASSET,
    GS_GOSSIP_STONE_TINY_ASSET,
    GS_GOSSIP_STONE_SIXTEENTH_ASSET,
    GS_GOSSIP_STONE_EIGHTH_ASSET,
    GS_GOSSIP_STONE_QUARTER_ASSET,
    GS_GOSSIP_STONE_HALF_ASSET,
    GS_GOSSIP_STONE_ASSET,
    GS_GOSSIP_STONE_DOUBLE_ASSET,
    GS_FLAME_TINY_ASSET,
    GS_FLAME_EIGHTH_ASSET,
    GS_FLAME_QUARTER_ASSET,
    GS_FLAME_HALF_ASSET,
    GS_FLAME_ASSET,
    GS_FLAME_DOUBLE_ASSET,
    GS_MOON_TILE_ASSET,
    GS_STAR_ASSET,
    GS_SPACE_GRADIENT_ASSET,
    GS_HI_RES_MOON_ASSET,
    GS_BLUE_MOON_ASSET,
    GS_LANDING_ASSET,
    GS_WAVE_ASSET,
    GS_CRYSTAL_ASSET,
    GS_GRASS_A_ASSET,
    GS_GRASS_B_ASSET,
    GS_GRASS_C_ASSET,
    GS_SNOW_ASSET,
    GS_RAIN_ASSET,
    GS_SUN_ASSET,
    GS_PULPIT_ASSET,
    GS_BEAN_ASSET,
    GS_SHIELD_ASSET,
    GS_CRUMBLE_ASSET,
    GS_RUNES_ASSET,
    GS_NO_ASSET, // Keep this one at the end of the enum. Used for entities with no wsgs.
} gs_assetIdx_t;

typedef enum __attribute((packed))
{
    THE_PROPHECY_TROPH,
    THE_MOON_TROPH,
    THE_COLD_TROPH,
    THE_TURKEY_TROPH,
    THE_DLC_TROPH,
    THE_RUNESTONES_TROPH,
    THE_CRYSTAL_TROPH,
    THE_LAST_PULPIT_TROPH,
    GS_TROPHY_COUNT,
} gs_trophy_t;

typedef enum __attribute__((packed))
{
    GS_ONESHOT_ANIMATION,
    GS_LOOPING_ANIMATION,
    GS_NO_ANIMATION,
} gs_animationType_t;

typedef enum __attribute__((packed))
{
    GS_UNTOUCHED_PALETTE,
    GS_BLUE_PALETTE,
    GS_RED_PALETTE,
    GS_COUNT_PALETTE, // Keep this at the end to keep count of the number of palettes.
} gs_paletteIdx_t;

typedef struct __attribute__((packed))
{
    uint8_t originX;   // A point inside the sprite measured in pixels from the top left of the sprite
    uint8_t originY;   // A point inside the sprite measured in pixels from the top left of the sprite
    uint8_t numFrames; // Just use 1 for no animation
    wsg_t* frames;     // Can hold 1 or more pointers to wsg's
    bool allocated;    // Whether the frames are allocated.
} gs_asset_t;

typedef enum __attribute__((packed))
{
    GS_NO_COLLIDER,
    GS_POINT,
    GS_CIRCLE,
    GS_AABB,
} gs_colliderType_t;

typedef enum __attribute__((packed))
{
    GS_NO_TILE,
    GS_ASTRO_1,
    GS_ASTRO_2,
    GS_ASTRO_3,
    GS_ASTRO_4,
    GS_ASTRO_5,
    GS_ASTRO_6,
    GS_ASTRO_7,
    GS_ASTRO_8,
    GS_ASTRO_9,
    GS_ASTRO_10,
    GS_ASTRO_11,
    GS_ASTRO_12,
    GS_WALL_FORE_GROUND,
    GS_WALL_FORE,
    GS_WALL_BACK,
    GS_NO_TILE_VIP, // The VIP tiles can't be overwritten in the generation phase. But become normal at the end of
                    // generation.
    GS_ASTRO_1_VIP,
    GS_ASTRO_2_VIP,
    GS_ASTRO_3_VIP,
    GS_ASTRO_4_VIP,
    GS_ASTRO_5_VIP,
    GS_ASTRO_6_VIP,
    GS_ASTRO_7_VIP,
    GS_ASTRO_8_VIP,
    GS_ASTRO_9_VIP,
    GS_ASTRO_10_VIP,
    GS_ASTRO_11_VIP,
    GS_ASTRO_12_VIP,
    GS_WALL_FORE_GROUND_VIP,
    GS_WALL_FORE_VIP,
    GS_WALL_BACK_VIP,
    GS_MINER_A,
    GS_MINER_B,
} gs_tileType_t;

typedef struct
{
    vec_t pos;
    vec_t vel;
} gs_camera_t;

typedef struct
{
    uint16_t radius;
} gs_circle_t;

typedef struct
{
    uint16_t halfWidth;
    uint16_t halfHeight;
} gs_AABB_t;

typedef union
{
    gs_circle_t circle;
    gs_AABB_t AABB;
} gs_collider_u;