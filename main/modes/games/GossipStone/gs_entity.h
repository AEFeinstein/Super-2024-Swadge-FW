#pragma once
//==============================================================================
// Includes
//==============================================================================

#include "gossipStone.h"
#include "gs_entityManager.h"
#include "gs_typedef.h"

// how many game frames elapse for each character to type on screen
#define FRAMES_PER_CHAR           2
#define GS_SNOW_TEMPERATURE_COUNT 30

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    GS_NULL_DATA,
    GS_TILEMAP_DATA,
    GS_GOSSIP_DATA,
    GS_FLAME_DATA,
    GS_GOSSIP_STONE_DATA,
    GS_BIG_MOON_DATA,
    GS_OCEAN_DATA,
    GS_PARTICLE_DATA,
    GS_HILL_DATA,
    GS_WIND_DATA,
    GS_SNOW_DATA,
    GS_PULPIT_DATA,
    GS_BEAN_DATA,
} gs_dataType_t;

//==============================================================================
// Typedefs
//==============================================================================
typedef void (*gs_updateFunction_t)(gs_entity_t* self);
typedef void (*gs_updateFarFunction_t)(gs_entity_t* self);
typedef void (*gs_drawFunction_t)(gs_entity_t* self);

//==============================================================================
// Structs
//==============================================================================
struct gs_entity_t
{
    void* data;
    gs_dataType_t dataType;
    gs_updateFunction_t updateFunction; // Only set for entities that need update logic
    gs_updateFarFunction_t
        updateFarFunction; // Only set for entities to trigger something when they are reaesonably off screen.
    bool flipped;          // draw flipped
    int32_t rotationDeg;
    gs_drawFunction_t drawFunction; // Only set for entities such as Garbotnik that need custom drawing logic
    bool destroyFlag;               // Entity will be destroyed after engine updating and before engine drawing.
    vec_t pos;
    gs_colliderType_t colliderType;
    gs_collider_u collider; // it's a union so whichever internal variable was saved last uses the space.
    gs_animationType_t type;
    bool paused;
    gs_paletteIdx_t palleteIdx;
    gs_assetIdx_t assetIndex;
    uint16_t animationTimer;
    uint8_t gameFramesPerAnimationFrame;
    uint8_t currentAnimationFrame;
    gs_gameData_t* gameData;
};

struct gs_tileInfo_t // child class
{
    uint16_t pos;      // bitpacked x,y,z
                       // x is bits 0 through 6
                       // y is bits 7 through 14
                       // z is bit 15
                       // x and y are indices in the tilemap. z is true for foreground false for midground.
    int8_t framePlus1; // 0 is air, 1-12 are zodiac signs, 13 is floor, 14 is wall, 15 is midground wall
};

struct gs_tilemap_t
{
    gs_tileInfo_t* tiles[TILE_FIELD_WIDTH]; ///< The array of tiles.
};

struct gs_hitInfo_t
{
    bool hit;
    vec_t pos; // the precise hit point somewhere on an edge of a tile.
    vec_t normal;
    int32_t tile_i;
    int32_t tile_j;
};

typedef struct
{
    const char** messageList;
    const char* runestoneMessages[4];
    uint16_t index;    // The message being displayed
    uint16_t arr_size; // The size of the message list
    uint16_t progress; // From 0 to TYPING_FRAMES the words are typing. If it is TYPING_FRAMES, then shakes are no
                       // longer ignored.
    gs_entity_t* gossipStone; // Reference to make it start and stop animating.
    bool dialogueFinished;
    gs_callbackFunction_t onDialogueFinished;
    bool advanceScene; // When true, changes the scene upon the next shake.
    bool talkySnooze;  // True when Talky complains about giving fortunes.
    int amaDiff;       // The diff between an AMA attempt and the last AMAtimeStamp
} gs_gossip_t;

typedef struct // parent class
{
    vec_t vel;               // velocity
    uint8_t bounceNumerator; // numerator and denominator are used to control bounciness. 1/1 reflects velocity with the
                             // same magnitude. 1/4 absorbs 75% velocity on a bounce. 2/1 would be looney toons physics.
    uint8_t bounceDenominator;
    uint16_t gravity;
} gs_physics_t;

typedef struct // child class
{
    vec_t vel;
    uint8_t bounceNumerator; // numerator and denominator are used to control bounciness. 1/1 reflects velocity with the
                             // same magnitude. 1/4 absorbs 75% velocity on a bounce. 2/1 would be looney toons physics.
    uint8_t bounceDenominator;
    uint16_t gravity;
    // child data
    bool throttleEnabled;
    bool rcsEnabled;
    vec_t accel;       // acceleration
    vec_t previousPos; // position from the previous frame
    bool grounded;
    int32_t rotateDeg;
    int16_t angVel; // angular velocity
    gs_entity_t* flame;
    int16_t fuel; // Remaining fuel.
    uint32_t fuelUseRemainder;
    int8_t shieldHealth;
    gs_entity_t* shield;
} gs_gossipStone_t;

typedef struct
{
    bool activated;
    bool lastPulpit;
    const char* message;
    bool secondBeanPending;
    uint32_t secondBeanDelayUs;
} gs_pulpit_t;

typedef struct
{
    gs_physics_t physics;
    bool leftGossipStone;
} gs_bean_t;

typedef struct
{
    bool flameOn;
    int32_t rotateDeg;
} gs_flame_t;

typedef struct
{
    uint8_t startFrame;
    uint8_t frameCount;
    bool linearPlayback;
} gs_star_t;

typedef struct
{
    q24_8 deltaScale;
    q24_8 scale;
    q24_8 targetScale;
    gs_callbackFunction_t callback; // fires when scale greater than targetScale.
} gs_bigMoon_t;

typedef struct
{
    bool reverseAnim;
    int32_t velX;
    bool fore;
} gs_wave_t;

typedef struct
{
    bool stoneAboveOcean;
} gs_ocean_t;

typedef struct
{
    vec_t vel;
    int32_t despawnAtY;
} gs_particle_t;

typedef struct
{
    char dynamicText[60];
    uint8_t colorScaling;
    uint8_t radiusShift;
    uint16_t buff;
} gs_crystalBall_t;

typedef struct
{
    int16_t yvel;
} gs_wind_t;

typedef struct
{
    bool snowing;
} gs_snow_t;

typedef struct
{
    uint8_t runeA;
    uint8_t runeB;
    uint8_t month;
} gs_runes_t;

//==============================================================================
// Prototypes
//==============================================================================
void gs_setData(gs_entity_t* self, void* data, gs_dataType_t dataType);
void* gs_findLastNodeOfType(gs_entity_t* self, gs_dataType_t type);
gs_entity_t* gs_findLastEntityOfType(gs_entity_t* self, gs_dataType_t type);
void gs_drawAsset(gs_entity_t* self);
void gs_drawAssetZoomable(gs_entity_t* self);
void gs_drawNothing(gs_entity_t* self);
// GS entities
void gs_drawSkyGradient(gs_entity_t* self);
void gs_updateGossip(gs_entity_t* self);
void gs_recordProgress(gs_entity_t* self);
void gs_drawGossip(gs_entity_t* self);
void gs_drawFlame(gs_entity_t* self);
bool gs_updatePhysicsObject(gs_entity_t* self);
void gs_generateMoonTilemap(gs_entity_t* self);
void gs_clearMoonTilemap(gs_entity_t* self);
void gs_drawTileMap(gs_entity_t* self);
void gs_collisionCheck(gs_entity_t* tilemap, gs_entity_t* ent, gs_hitInfo_t* hitInfo);
void gs_updateGossipStone(gs_entity_t* self);
void gs_drawGossipStone(gs_entity_t* self);
void gs_randomizeStarData(gs_entity_t* self);
void gs_updateStar(gs_entity_t* self);
void gs_updateFarStar(gs_entity_t* self);
void gs_drawStar(gs_entity_t* self);
void gs_enableFlightControls(gs_entity_t* self);
void gs_updateMoon(gs_entity_t* self);
void gs_delayBigMoon(gs_entity_t* self);
void gs_updateBigMoon(gs_entity_t* self);
void gs_drawBigMoon(gs_entity_t* self);
void gs_spawnBigMoon(gs_entity_t* self);
void gs_destroySelf(gs_entity_t* self);
void gs_spawnLanding(gs_entity_t* self);
void gs_positionWave(gs_entity_t* self);
void gs_randomizeWaveData(gs_entity_t* self);
void gs_updateWave(gs_entity_t* self);
void gs_updateFarWave(gs_entity_t* self);
void gs_drawWave(gs_entity_t* self);
void gs_drawOcean(gs_entity_t* self);
void gs_updateOcean(gs_entity_t* self);
void gs_drawHill(gs_entity_t* self);
void gs_drawGrass(gs_entity_t* self);
void gs_updateParticle(gs_entity_t* self);
void gs_drawParticle(gs_entity_t* self);
void gs_updateCrystalBall(gs_entity_t* self);
void gs_drawCrystalBall(gs_entity_t* self);
void gs_switchMoonSubmode(gs_entity_t* self);
void gs_updateWind(gs_entity_t* self);
void gs_drawWindDebug(gs_entity_t* self);
void gs_spawnOneGrass(gs_entity_t* self);
void gs_drawRain(gs_entity_t* self);
void gs_updateSnow(gs_entity_t* self);
void gs_drawSnow(gs_entity_t* self);
void gs_drawScorePage(gs_entity_t* self);
void gs_drawShield(gs_entity_t* self);
void gs_drawRunes(gs_entity_t* self);
