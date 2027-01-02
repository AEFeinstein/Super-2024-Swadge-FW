#include "gs_entity.h"
#include "gs_utility.h"
#include "gs_gossip.h"
#include "mainMenu.h"
#include "shapes.h"
#include <linked_list.h>
#include <limits.h>
#include "hdw-tft.h"
#include "nameList.h"
#include "fairyDraw.h"
#include <time.h>
#include <sys/time.h>
#include <math.h>

static const uint8_t LEDsLUT[] = {0, 1, 2, 3, 4, 5, 6, 13, 12, 11, 7, 8, 9, 10};

static vec_t gs_getAssetCenter(const gs_entity_t* entity);
static gs_entity_t* gs_createBean(gs_entity_t* pulpit);
static void gs_updateBean(gs_entity_t* self);
static void gs_updatePulpit(gs_entity_t* self);
static void gs_awardPulpitOnLanding(gs_entity_t* gossipStone);
static void gs_setFuelEmptyGossip(gs_entity_t* gossipStone);
static void gs_updateFuelLeds(const gs_gossipStone_t* gsData, uint32_t clock);

static void gs_drawAttendeeMiseryScoreTable(const char* title, const gs_attendeeMiseryScore_t scores[], wsg_t images[],
                                            bool negative);

void gs_setData(gs_entity_t* self, void* data, gs_dataType_t dataType)
{
    if (self->data != NULL)
    {
        heap_caps_free(self->data);
        self->data = NULL;
    }
    self->data     = data;
    self->dataType = dataType;
}

void* gs_findLastNodeOfType(gs_entity_t* self, gs_dataType_t type)
{
    node_t* cur = self->gameData->entityManager.entities->last;
    while (((gs_entity_t*)cur->val)->dataType != type)
    {
        cur = cur->prev;
        if (!cur)
        {
            return NULL;
        }
    }
    return cur;
}

gs_entity_t* gs_findLastEntityOfType(gs_entity_t* self, gs_dataType_t type)
{
    node_t* node = (node_t*)gs_findLastNodeOfType(self, type);
    if (node)
    {
        return (gs_entity_t*)node->val;
    }
    return NULL;
}

void gs_drawAsset(gs_entity_t* self)
{
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1)
                - self->gameData->assets[self->assetIndex].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1)
                - self->gameData->assets[self->assetIndex].originY;
    if (self->palleteIdx)
    {
        drawWsgPalette(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y,
                       &self->gameData->entityManager.palettes[self->palleteIdx], self->flipped, false,
                       self->rotationDeg);
    }
    else
    {
        drawWsg(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y, self->flipped,
                false, self->rotationDeg);
    }
}

void gs_drawAssetZoomable(gs_entity_t* self)
{
    int8_t zoomShift = DECIMAL_BITS - self->gameData->entityManager.zoom;
    int32_t originX  = ((int32_t)self->gameData->assets[self->assetIndex].originX << DECIMAL_BITS) >> zoomShift;
    int32_t originY  = ((int32_t)self->gameData->assets[self->assetIndex].originY << DECIMAL_BITS) >> zoomShift;
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> zoomShift) + (TFT_WIDTH >> 1) - originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> zoomShift) + (TFT_HEIGHT >> 1) - originY;
    drawWsgSimpleScaled(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y,
                        self->gameData->entityManager.zoom, self->gameData->entityManager.zoom);
}

void gs_drawNothing(gs_entity_t* self)
{
}

void gs_drawSkyGradient(gs_entity_t* self)
{
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1)
                - self->gameData->assets[self->assetIndex].originY;
    drawWsgTile(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], 0, y);
}

void gs_updateGossip(gs_entity_t* self)
{
    gs_gossip_t* data = (gs_gossip_t*)self->data;
    if (data->dialogueFinished || !data->messageList)
    {
        return;
    }
    if (self->gameData->submode == GS_PROPHECY_SUBMODE && data->index == data->arr_size - 1
        && (self->gameData->touchState[0].touched || self->gameData->touchState[1].touched)
        && data->arr_size == PROPHECY_COUNT)
    {
        data->dialogueFinished = true;
        data->onDialogueFinished(self);
    }
    int target = strlen(data->messageList[data->index]) * FRAMES_PER_CHAR;
    if (self->gameData->submode == GS_AMA_SUBMODE && data->talkySnooze)
    {
        target = 70 * FRAMES_PER_CHAR;
    }
    if (data->progress < target)
    {
        data->progress++;
        if (data->progress >= target)
        {
            data->progress                           = target;
            data->gossipStone->currentAnimationFrame = 0;
            data->gossipStone->paused                = true;
        }
    }
    // IMU shake check
#if defined(__XTENSA__) // only on hardware
    else if (checkForShake(&self->gameData->lastOrientation, &self->gameData->shakeHistory, &self->gameData->isShook)
             && !self->gameData->isShook)
#else // only on simulator
    else if (self->gameData->btnDownState & PB_A)
#endif
    {
        switch (self->gameData->submode)
        {
            case GS_GOSSIP_SUBMODE:
            {
                if (data->advanceScene)
                {
                    self->gameData->newSubmode = GS_PROPHECY_SUBMODE;
                }
                if (self->gameData->gossipBuff)
                {
                    self->gameData->gossipBuff = false;
                    // find the first undiscovered gossip
                    for (int i = 1; i < GOSSIP_COUNT; i++)
                    {
                        data->index      = i;
                        uint8_t NVSgroup = data->index / 32;
                        uint8_t NVSbit   = data->index % 32;
                        if (!gs_checkBit(self->gameData->gossipProgress[NVSgroup], NVSbit))
                        {
                            break;
                        }
                    }
                }
                else
                {
                    // get a random gossip
                    data->index = gs_randomInt(1, data->arr_size - 1);
                    if (data->index == 1) // turkey message
                    {
                        trophyUpdate(&(*self->gameData->trophyData)[THE_TURKEY_TROPH], 1, true);
                        self->gameData->curTrack = 3;
                        globalMidiPlayerStop(false);
                        globalMidiPlayerPlaySongCb(&self->gameData->midis[self->gameData->curTrack], MIDI_BGM,
                                                   midiDoneCb);
                    }
                    else if (self->gameData->curTrack == 3)
                    {
                        self->gameData->curTrack = gs_randomInt(0, 2);
                        // Set rain on or off.
                        node_t* cur = self->gameData->entityManager.entities->first;
                        while (cur)
                        {
                            if (((gs_entity_t*)cur->val)->assetIndex == GS_RAIN_ASSET)
                            {
                                ((gs_entity_t*)cur->val)->drawFunction
                                    = (self->gameData->curTrack == 2 && !self->gameData->snowing) ? gs_drawRain : NULL;
                                break;
                            }
                            cur = cur->next;
                        }
                        globalMidiPlayerStop(false);
                        globalMidiPlayerPlaySongCb(&self->gameData->midis[self->gameData->curTrack], MIDI_BGM,
                                                   midiDoneCb);
                    }
                }
                data->gossipStone->paused = false;

                gs_recordProgress(self);
                if (self->gameData->entityManager.entities->length < 320)
                {
                    gs_spawnOneGrass(self);
                }
                break;
            }
            case GS_AMA_SUBMODE:
            {
                // If it's been at least half an hour
                time_t now    = time(NULL);
                data->amaDiff = (int)difftime(now, self->gameData->amaTimeStamp);
                if (data->amaDiff >= 1800)
                {
                    if (data->talkySnooze)
                    {
                        data->talkySnooze = false;
                        data->index       = 0;
                    }
                    else
                    {
                        data->talkySnooze            = false;
                        size_t amaTimeStampSize      = sizeof(self->gameData->amaTimeStamp);
                        self->gameData->amaTimeStamp = now;
                        writeNvsBlob("AMATimeStamp", &self->gameData->amaTimeStamp, amaTimeStampSize);
                        data->index = gs_randomInt(1, data->arr_size - 1);
                    }
                }
                else
                {
                    data->talkySnooze = true;
                }

                data->gossipStone->paused = false;
                break;
            }
            case GS_PROPHECY_SUBMODE:
            case GS_TIPS_SUBMODE:
            case GS_DLC_SUBMODE:
            case GS_MOON_SUBMODE:
            case GS_RUNESTONES_SUBMODE:
            {
                if (data->index < data->arr_size - 1)
                {
                    data->index++;
                    if (data->messageList[data->index][0] == '5' || data->messageList[data->index][0] == '3')
                    {
                        data->gossipStone->palleteIdx = GS_BLUE_PALETTE;
                    }
                    else if (data->messageList[data->index][0] == '1')
                    {
                        data->gossipStone->palleteIdx = GS_RED_PALETTE;
                    }
                    else
                    {
                        data->gossipStone->palleteIdx = GS_UNTOUCHED_PALETTE;
                    }
                    data->gossipStone->paused = false;
                }
                else
                {
                    data->dialogueFinished = true;
                    if (data->onDialogueFinished)
                    {
                        data->onDialogueFinished(self);
                    }
                }
                break;
            }
            default:
            {
                break;
            }
        }
        data->progress = 0;
    }
}

void gs_recordProgress(gs_entity_t* self)
{
    gs_gossip_t* data = (gs_gossip_t*)self->data;

    uint8_t NVSgroup = data->index / 32;
    uint8_t NVSbit   = data->index % 32;
    if (!gs_checkBit(self->gameData->gossipProgress[NVSgroup], NVSbit))
    {
        // make a flashy LED effect
        self->gameData->ledValue = 2170;
        // set that bit to 1
        self->gameData->gossipProgress[NVSgroup] |= ((int32_t)1 << NVSbit);
        // save it to nvs
        char nvsKey[20];
        sprintf(nvsKey, "%s%d", gs_key_gossipProgress, NVSgroup);
        printf("nvsKey = '%s'\n", nvsKey);
        writeNvs32(nvsKey, self->gameData->gossipProgress[NVSgroup]);

        // update the trophy
        int32_t trophyVal = trophyGetSavedValue(&(*self->gameData->trophyData)[THE_PROPHECY_TROPH]) + 1;
        trophyUpdate(&(*self->gameData->trophyData)[THE_PROPHECY_TROPH], trophyVal, true);

        if (trophyVal == GOSSIP_COUNT - 1)
        {
            self->gameData->attendeesMisery++;
            self->gameData->attendeesMisery *= -1; // set the negative bit
            writeNvs32(gs_key_attendeesMisery, self->gameData->attendeesMisery);
            data->advanceScene = true;
        }
    }

    if (self->gameData->attendeesMisery >= 0)
    {
        self->gameData->attendeesMisery++;
        writeNvs32(gs_key_attendeesMisery, self->gameData->attendeesMisery);
    }
}

void gs_drawGossip(gs_entity_t* self)
{
    switch (self->gameData->submode)
    {
        case GS_CRYSTAL_SUBMODE:
        case GS_ATTENDEE_MISERY_SUBMODE:
        case GS_ENLIGHTENED_ATTENDEES_SUBMODE:
        {
            return;
            break;
        }
        default:
        {
            break;
        }
    }
    gs_gossip_t* data = ((gs_gossip_t*)self->data);

    // Get the current time
    struct timeval tv = {0};
    gettimeofday(&tv, NULL);

    time_t epochSec     = tv.tv_sec;
    struct tm* timeInfo = localtime(&epochSec);

    if (data->dialogueFinished)
    {
        return;
    }

    uint16_t typeAmount = data->progress / FRAMES_PER_CHAR;
    char display[typeAmount + 7];
    sprintf(display, "%d:%02d\n", timeInfo->tm_hour, timeInfo->tm_min);
    drawText(&self->gameData->font_gossip, c445, display, 15, 15);

    if (self->gameData->submode == GS_AMA_SUBMODE && data->talkySnooze)
    {
        char temp[75];
        snprintf(temp, sizeof(display), "That took a lot of effort. Why don't you just come back in %02d minutes?",
                 (1800 - data->amaDiff) / 60 + 1);
        strncpy(display, temp, typeAmount);
    }
    else
    {
        strncpy(display, data->messageList[data->index], typeAmount);
    }
    display[typeAmount] = '\0';

    if (typeAmount > 0)
    {
        int16_t textX = 17;
        int16_t textY = 50;
        drawTextWordWrap(&self->gameData->font_gossip, c000, display, &textX, &textY, TFT_WIDTH - textX - 2,
                         TFT_HEIGHT - textY);
        textX = 19;
        textY = 50;
        drawTextWordWrap(&self->gameData->font_gossip, c000, display, &textX, &textY, TFT_WIDTH - textX + 2,
                         TFT_HEIGHT + 1);
        textX = 18;
        textY = 49;
        drawTextWordWrap(&self->gameData->font_gossip, c000, display, &textX, &textY, TFT_WIDTH - textX,
                         TFT_HEIGHT + 1);
        textX = 18;
        textY = 51;
        drawTextWordWrap(&self->gameData->font_gossip, c000, display, &textX, &textY, TFT_WIDTH - textX,
                         TFT_HEIGHT + 2);

        textX = 18;
        textY = 50;
        drawTextWordWrap(&self->gameData->font_gossip, c445, display, &textX, &textY, TFT_WIDTH - textX,
                         TFT_HEIGHT + 1);
    }
}

void gs_drawFlame(gs_entity_t* self)
{
    gs_flame_t* fData = (gs_flame_t*)self->data;
    if (!fData->flameOn)
    {
        return;
    }
    // use the right touch input to draw the sized flame.
    self->currentAnimationFrame
        = (self->gameData->assets[GS_FLAME_ASSET].numFrames) * self->gameData->touchState[1].position / 1023;
    self->currentAnimationFrame = self->gameData->assets[GS_FLAME_ASSET].numFrames - 1 - self->currentAnimationFrame;

    int assetIdx = MAX(self->assetIndex + self->gameData->entityManager.zoom, GS_FLAME_TINY_ASSET);

    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x)
                 >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                + (TFT_WIDTH >> 1) - self->gameData->assets[assetIdx].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y)
                 >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                + (TFT_HEIGHT >> 1) - self->gameData->assets[assetIdx].originY;

    drawWsg(&self->gameData->assets[assetIdx].frames[self->currentAnimationFrame], x, y, gs_randomInt(0, 1), false,
            fData->rotateDeg >> DECIMAL_BITS);

    if (self->gameData->entityManager.zoom < 0)
    {
        return;
    }

    vec_t direction = rotateVec2d((vec_t){0, 1 << DECIMAL_BITS}, fData->rotateDeg >> DECIMAL_BITS);
    vec_t directionScaled
        = mulVec2d(direction, (28 + self->currentAnimationFrame) << self->gameData->entityManager.zoom);

    drawCircleFilled(x + self->gameData->assets[assetIdx].originX + (directionScaled.x >> DECIMAL_BITS),
                     y + self->gameData->assets[assetIdx].originY + (directionScaled.y >> DECIMAL_BITS),
                     (2 + self->currentAnimationFrame + gs_randomInt(-1, 1)) << self->gameData->entityManager.zoom,
                     c530);

    directionScaled = mulVec2d(direction, (24 + self->currentAnimationFrame) << self->gameData->entityManager.zoom);
    drawCircleFilled(
        x + self->gameData->assets[assetIdx].originX + (directionScaled.x >> DECIMAL_BITS) + gs_randomInt(-1, 1),
        y + self->gameData->assets[assetIdx].originY + (directionScaled.y >> DECIMAL_BITS) + gs_randomInt(-1, 1),
        (1 + (self->currentAnimationFrame >> 1)) << self->gameData->entityManager.zoom, c554);
}

bool gs_updatePhysicsObject(gs_entity_t* self)
{
    gs_physics_t* pData = (gs_physics_t*)self->data;

    // gravity
    pData->vel.y += pData->gravity * self->gameData->elapsedUs >> 17;
    self->pos.x += pData->vel.x * self->gameData->elapsedUs >> 20;
    self->pos.y += pData->vel.y * self->gameData->elapsedUs >> 20;

    gs_hitInfo_t hitInfo = {0};
    if (self->gameData->entityManager.tilemap) // Only The Moon level has a tilemap so far
    {
        gs_collisionCheck(self->gameData->entityManager.tilemap, self, &hitInfo);
        if (hitInfo.hit == false)
        {
            return false;
        }
        bool landed = hitInfo.normal.y < 0 && pData->vel.y >= 0;
        self->pos   = mulVec2d(hitInfo.normal, self->collider.circle.radius);
        self->pos.x /= 256;
        self->pos.y /= 256;
        self->pos = addVec2d(hitInfo.pos, self->pos);

        // Reflect the velocity vector along the normal
        // See http://www.sunshine2k.de/articles/coding/vectorreflection/vectorreflection.html
        vec_t velocityBeforeBounce = pData->vel;
        pData->vel = divVec2d(mulVec2d(subVec2d(pData->vel, divVec2d(mulVec2d(divVec2d(hitInfo.normal, 2),
                                                                              dotVec2d(pData->vel, hitInfo.normal)),
                                                                     16384)),
                                       pData->bounceNumerator),
                              pData->bounceDenominator);
        if (self->dataType == GS_GOSSIP_STONE_DATA)
        {
            gs_gossipStone_t* gsData = (gs_gossipStone_t*)self->data;

            float velocityChange = hypotf((float)((int64_t)pData->vel.x - velocityBeforeBounce.x),
                                          (float)((int64_t)pData->vel.y - velocityBeforeBounce.y));
            float fuelCost       = velocityChange; // could multiply or divide here, but it seems balanced as is.
            if (gsData->shieldHealth <= 0 && fuelCost > 600) // a bit of grace for light bumps
            {
                if (fuelCost >= gsData->fuel)
                {
                    gsData->fuel = 0;
                    gs_setFuelEmptyGossip(self);
                    gs_entity_t* crumble = gs_createEntity(&self->gameData->entityManager, 21, GS_ONESHOT_ANIMATION,
                                                           false, GS_CRUMBLE_ASSET, 3, self->pos, self->gameData);
                    if (crumble != NULL)
                    {
                        crumble->rotationDeg = ((gsData->rotateDeg >> DECIMAL_BITS) + 45 + 180) % 360;
                    }

                    // dead
                    self->drawFunction                          = NULL;
                    ((gs_flame_t*)gsData->flame->data)->flameOn = false;
                }
                else
                {
                    gsData->fuel -= (int16_t)fuelCost;
                }
            }
            else if (fuelCost > 800) // a bit of extra grace for light bumps
            {
                gsData->shieldHealth = CLAMP(gsData->shieldHealth - 1, 0, 8);
            }
        }
        return landed;
    }
    return false;
}

void gs_generateMoonTilemap(gs_entity_t* self)
{
    gs_tilemap_t* tData = (gs_tilemap_t*)self->data;
    for (int x = 0; x < TILE_FIELD_WIDTH; x++)
    {
        for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
        {
            tData->tiles[x][y].framePlus1 = GS_WALL_FORE;
        }
    }
    // vertical shaft and boundary
    for (int y = 0; y < 124; y++)
    {
        tData->tiles[131][y].framePlus1 = GS_WALL_FORE_VIP;
        tData->tiles[132][y].framePlus1 = GS_WALL_BACK_VIP;
        tData->tiles[133][y].framePlus1 = GS_WALL_BACK_VIP;
        tData->tiles[134][y].framePlus1 = GS_WALL_FORE_VIP;
    }
    // foyer and boundary
    for (int y = 120; y < 128; y++)
    {
        for (int x = 128; x < 138; x++)
        {
            for (int u = -1; u < 2; u++)
            {
                for (int v = -1; v < 2; v++)
                {
                    if (u == 0 && v == 0)
                    {
                        tData->tiles[x][y].framePlus1 = GS_WALL_BACK_VIP;
                    }
                    else if (tData->tiles[x + u][y + v].framePlus1 == GS_WALL_FORE)
                    {
                        tData->tiles[x + u][y + v].framePlus1 = GS_WALL_FORE_VIP;
                    }
                }
            }
        }
    }

    // tData->tiles[127][124].framePlus1 = GS_WALL_FORE_VIP;
    // tData->tiles[138][124].framePlus1 = GS_WALL_FORE_VIP;

    // space window
    for (int y = 122; y < 126; y++)
    {
        for (int x = 130; x < 136; x++)
        {
            tData->tiles[x][y].framePlus1 = GS_NO_TILE_VIP;
        }
    }
    vec_t astroPosits[12]
        = {(vec_t){148, 128}, (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){0, 0},
           (vec_t){0, 0},     (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){0, 0}, (vec_t){118, 128}};

    bool crossesEntry = false;

    int curEdges[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    int newEdges[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    int minEdges[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    do
    {
        crossesEntry = false;
        // clear any astro tiles from the last failed generation
        for (int x = 0; x < TILE_FIELD_WIDTH; x++)
        {
            for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
            {
                if (tData->tiles[x][y].framePlus1 >= GS_ASTRO_1_VIP && tData->tiles[x][y].framePlus1 <= GS_ASTRO_12_VIP)
                {
                    tData->tiles[x][y].framePlus1 = GS_WALL_FORE;
                }
            }
        }
        // place 10 astros in random positions
        for (int month = 1; month < 11; month++)
        {
            // find a random positions that's not VIP
            vec_t pos;
            do
            {
                pos.x = gs_randomInt(2, TILE_FIELD_WIDTH - 3);
                pos.y = gs_randomInt(2, TILE_FIELD_HEIGHT - 3);
            } while (tData->tiles[pos.x][pos.y].framePlus1 >= GS_NO_TILE_VIP
                     || (pos.x > 118 && pos.x < 149 && (pos.y == 125 || pos.y == 126))
                     || (pos.y > 118 && pos.y < 128 && ((pos.x > 142 && pos.x < 154) || (pos.x > 112 && pos.x < 124))));
            astroPosits[month] = pos;
        }
        for (int i = 0; i < sizeof(astroPosits) / sizeof(astroPosits[0]); i++)
        {
            tData->tiles[astroPosits[i].x][astroPosits[i].y].framePlus1 = GS_ASTRO_1_VIP + i;
        }
        //////////////////////////////
        // Begin simulated annealing//
        //////////////////////////////
        // calculate loop length
        int minLength = 0;
        for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
        {
            minLength
                += sqrt(sqMagVec2d(subVec2d((vec_t){astroPosits[curEdges[i]].x << 2, astroPosits[curEdges[i]].y << 2},
                                            (vec_t){astroPosits[i == 0 ? 0 : curEdges[i - 1]].x << 2,
                                                    astroPosits[i == 0 ? 0 : curEdges[i - 1]].y << 2})));
            if ((astroPosits[curEdges[i]].x > 132 && astroPosits[curEdges[i]].y <= 128
                 && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132)
                || (astroPosits[curEdges[i]].x <= 132 && astroPosits[curEdges[i]].y <= 128
                    && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132)
                || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132
                    && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x <= 132)
                || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132
                    && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x > 132))
            {
                // punish edges that cross over the entry shaft/foyer
                minLength += 20000 << 2;
            }
        }
        int temperature = 100 << DECIMAL_BITS; // 100% hot
        while (temperature > 16)               // while temp is above 1%
        {
            for (int iteration = 0; iteration < 100; iteration++)
            {
                int curLength = 0;
                for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
                {
                    curLength += sqrt(
                        sqMagVec2d(subVec2d((vec_t){astroPosits[curEdges[i]].x << 2, astroPosits[curEdges[i]].y << 2},
                                            (vec_t){astroPosits[i == 0 ? 0 : curEdges[i - 1]].x << 2,
                                                    astroPosits[i == 0 ? 0 : curEdges[i - 1]].y << 2})));
                    if ((astroPosits[curEdges[i]].x > 132 && astroPosits[curEdges[i]].y <= 128
                         && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132)
                        || (astroPosits[curEdges[i]].x <= 132 && astroPosits[curEdges[i]].y <= 128
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132)
                        || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x <= 132)
                        || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x > 132))
                    {
                        // punish edges that cross over the entry shaft/foyer
                        curLength += 20000 << 2;
                    }
                }
                if (curLength < minLength)
                {
                    minLength = curLength;
                    for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
                    {
                        minEdges[i] = curEdges[i];
                    }
                }
                for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
                {
                    newEdges[i] = curEdges[i];
                }
                // swap 2 edges at random
                int edge1       = gs_randomInt(0, 9);
                int edge2       = gs_randomInt(0, 9);
                int tmp         = newEdges[edge1];
                newEdges[edge1] = newEdges[edge2];
                newEdges[edge2] = tmp;

                int newLength = 0;
                for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
                {
                    newLength += sqrt(
                        sqMagVec2d(subVec2d((vec_t){astroPosits[curEdges[i]].x << 2, astroPosits[curEdges[i]].y << 2},
                                            (vec_t){astroPosits[i == 0 ? 0 : curEdges[i - 1]].x << 2,
                                                    astroPosits[i == 0 ? 0 : curEdges[i - 1]].y << 2})));
                    if ((astroPosits[curEdges[i]].x > 132 && astroPosits[curEdges[i]].y <= 128
                         && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132)
                        || (astroPosits[curEdges[i]].x <= 132 && astroPosits[curEdges[i]].y <= 128
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132)
                        || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x > 132
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x <= 132)
                        || (astroPosits[i == 0 ? 0 : curEdges[i - 1]].x <= 132
                            && astroPosits[i == 0 ? 0 : curEdges[i - 1]].y <= 128 && astroPosits[curEdges[i]].x > 132))
                    {
                        // punish edges that cross over the entry shaft/foyer
                        newLength += 20000 << 2;
                    }
                }

                if (exp((curLength - newLength) / (double)temperature) > gs_randomInt(0, 100000) / (double)100000)
                {
                    for (int i = 0; i < sizeof(curEdges) / sizeof(curEdges[0]); i++)
                    {
                        curEdges[i] = newEdges[i];
                    }
                }
            }
            // temperature decays
            temperature = 99 * temperature / 100;
        }
        /////////////////////////////
        // end simmulated annealing//
        /////////////////////////////

        for (int i = 0; i < sizeof(minEdges) / sizeof(minEdges[0]); i++)
        {
            if ((astroPosits[minEdges[i]].x > 132 && astroPosits[minEdges[i]].y <= 128
                 && astroPosits[i == 0 ? 0 : minEdges[i - 1]].x <= 132)
                || (astroPosits[minEdges[i]].x <= 132 && astroPosits[minEdges[i]].y <= 128
                    && astroPosits[i == 0 ? 0 : minEdges[i - 1]].x > 132)
                || (astroPosits[i == 0 ? 0 : minEdges[i - 1]].x > 132
                    && astroPosits[i == 0 ? 0 : minEdges[i - 1]].y <= 128 && astroPosits[minEdges[i]].x <= 132)
                || (astroPosits[i == 0 ? 0 : minEdges[i - 1]].x <= 132
                    && astroPosits[i == 0 ? 0 : minEdges[i - 1]].y <= 128 && astroPosits[minEdges[i]].x > 132))
            {
                crossesEntry = true;
                break;
            }
        }
    } while (crossesEntry);

    for (int i = 0; i < sizeof(minEdges) / sizeof(minEdges[0]); i++)
    {
        // set up boundaries for 2 miners
        vec_t bottomLeft = astroPosits[i == 0 ? 0 : minEdges[i - 1]];
        vec_t topRight   = astroPosits[minEdges[i]];
        bottomLeft.y--;
        topRight.y--;
        if (bottomLeft.x > topRight.x)
        {
            int tmp      = bottomLeft.x;
            bottomLeft.x = topRight.x;
            topRight.x   = tmp;
        }
        if (bottomLeft.y < topRight.y)
        {
            int tmp      = bottomLeft.y;
            bottomLeft.y = topRight.y;
            topRight.y   = tmp;
        }
        bottomLeft.x--;
        topRight.x++;
        vec_t minerA = astroPosits[i == 0 ? 0 : minEdges[i - 1]];
        vec_t minerB = astroPosits[minEdges[i]];
        minerA.y--;
        minerB.y--;
        while (true)
        {
            if (tData->tiles[minerA.x][minerA.y].framePlus1 == GS_MINER_B
                || tData->tiles[minerB.x][minerB.y].framePlus1 == GS_MINER_A)
            {
                break;
            }
            tData->tiles[minerA.x][minerA.y].framePlus1 = GS_MINER_A;
            tData->tiles[minerB.x][minerB.y].framePlus1 = GS_MINER_B;
            vec_t newAPos                               = minerA;
            vec_t newBPos                               = minerB;
            switch (gs_randomInt(0, 3))
            {
                case 0:
                {
                    newAPos.x--;
                    break;
                }
                case 1:
                {
                    newAPos.x++;
                    break;
                }
                case 2:
                {
                    newAPos.y--;
                    break;
                }
                default:
                {
                    newAPos.y++;
                    break;
                }
            }
            switch (gs_randomInt(0, 3))
            {
                case 0:
                {
                    newBPos.x--;
                    break;
                }
                case 1:
                {
                    newBPos.x++;
                    break;
                }
                case 2:
                {
                    newBPos.y--;
                    break;
                }
                default:
                {
                    newBPos.y++;
                    break;
                }
            }
            if (newAPos.x >= bottomLeft.x && newAPos.x <= topRight.x && newAPos.y >= topRight.y
                && newAPos.y <= bottomLeft.y
                && !(tData->tiles[newAPos.x][newAPos.y].framePlus1 >= GS_NO_TILE_VIP
                     && tData->tiles[newAPos.x][newAPos.y].framePlus1 <= GS_WALL_BACK_VIP))
            {
                minerA = newAPos;
            }
            if (newBPos.x >= bottomLeft.x && newBPos.x <= topRight.x && newBPos.y >= topRight.y
                && newBPos.y <= bottomLeft.y
                && !(tData->tiles[newBPos.x][newBPos.y].framePlus1 >= GS_NO_TILE_VIP
                     && tData->tiles[newBPos.x][newBPos.y].framePlus1 <= GS_WALL_BACK_VIP))
            {
                minerB = newBPos;
            }
        }
        for (int x = bottomLeft.x; x <= topRight.x; x++)
        {
            for (int y = topRight.y; y <= bottomLeft.y; y++)
            {
                if (tData->tiles[x][y].framePlus1 == GS_MINER_A || tData->tiles[x][y].framePlus1 == GS_MINER_B)
                {
                    tData->tiles[x][y].framePlus1 = GS_WALL_BACK;
                }
            }
        }
    }

    // horizontal hallway to the right room
    for (int x = 138; x < 143; x++)
    {
        tData->tiles[x][125].framePlus1 = GS_WALL_BACK;
        tData->tiles[x][126].framePlus1 = GS_WALL_BACK;
    }

    for (int y = 118; y < 128; y++)
    {
        // left room
        for (int x = 113; x < 124; x++)
        {
            tData->tiles[x][y].framePlus1 = GS_WALL_BACK;
        }
        // right room
        for (int x = 143; x < 154; x++)
        {
            tData->tiles[x][y].framePlus1 = GS_WALL_BACK;
        }
    }

    // un-VIP any tiles.
    for (int x = 0; x < TILE_FIELD_WIDTH; x++)
    {
        for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
        {
            tData->tiles[x][y].framePlus1 %= GS_NO_TILE_VIP; // The last enum before VIP enums.
        }
    }

    // drop astro tiles down to the ground
    for (int x = 0; x < TILE_FIELD_WIDTH; x++)
    {
        for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
        {
            tData->tiles[x][y].framePlus1 %= GS_NO_TILE_VIP; // The last enum before VIP enums.
            gs_tileType_t tileType = tData->tiles[x][y].framePlus1;
            if (tileType >= GS_ASTRO_1 && tileType <= GS_ASTRO_12)
            {
                vec_t pos = (vec_t){x, y};
                // No connection to ground in 4 cardinal checks
                while ((tData->tiles[pos.x - 1][pos.y].framePlus1 == GS_NO_TILE
                        || tData->tiles[pos.x - 1][pos.y].framePlus1 == GS_WALL_BACK)
                       && (tData->tiles[pos.x][pos.y - 1].framePlus1 == GS_NO_TILE
                           || tData->tiles[pos.x][pos.y - 1].framePlus1 == GS_WALL_BACK)
                       && (tData->tiles[pos.x + 1][pos.y].framePlus1 == GS_NO_TILE
                           || tData->tiles[pos.x + 1][pos.y].framePlus1 == GS_WALL_BACK)
                       && (tData->tiles[pos.x][pos.y + 1].framePlus1 == GS_NO_TILE
                           || tData->tiles[pos.x][pos.y + 1].framePlus1 == GS_WALL_BACK))
                {
                    tData->tiles[x][y].framePlus1 = GS_WALL_BACK;
                    pos.y++;
                }
                tData->tiles[pos.x][pos.y].framePlus1 = tileType;

                // create the pulpit
                gs_entity_t* pulpit = gs_createEntityBefore(
                    self->gameData->entityManager.gossipStoneNode, &self->gameData->entityManager, 1, GS_NO_ANIMATION,
                    true, GS_PULPIT_ASSET, 1,
                    (vec_t){(pos.x * 64 + 32 - TILE_FIELD_WIDTH * 32) * (1 << DECIMAL_BITS),
                            ((pos.y - 1) * 64 + 35 - TILE_FIELD_HEIGHT * 32) * (1 << DECIMAL_BITS)},
                    self->gameData);
                if (pulpit == NULL)
                {
                    return;
                }
                pulpit->data = heap_caps_calloc(1, sizeof(gs_pulpit_t), MALLOC_CAP_SPIRAM);
                if (pulpit->data == NULL)
                {
                    pulpit->destroyFlag = true;
                    switchToSwadgeMode(&mainMenuMode);
                    return;
                }
                pulpit->dataType                         = GS_PULPIT_DATA;
                pulpit->drawFunction                     = gs_drawAssetZoomable;
                pulpit->updateFunction                   = gs_updatePulpit;
                ((gs_pulpit_t*)pulpit->data)->lastPulpit = (tileType == GS_ASTRO_12);
                switch (tileType)
                {
                    case GS_ASTRO_1:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "Stuck the landing! Now use the d-pad to zoom the camera out or in and carefully plan "
                              "your next trip. I'll stop yapping if you shake me.";
                        break;
                    }
                    case GS_ASTRO_2:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "So you've noticed the thruster drains the LED lights. So does extreme change in "
                              "velocity from a bounce. Landing near a pulpit restores fuel. As shown by the blue LEDs, "
                              "each bean collected grants four bounces that won't consume fuel.";
                        break;
                    }
                    case GS_ASTRO_3:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "The moon is procedurally generated. You can try a different level by backing out with "
                              "'B' and reentering.";
                        break;
                    }
                    case GS_ASTRO_4:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "The windows to other star systems let the moon's gravity escape.";
                        break;
                    }
                    case GS_ASTRO_5:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "The LED light pattern is taken from the 2025 swadge game, Big Bug. And the timing of "
                              "the red flashes is now improved to use the timer directly.";
                        break;
                    }
                    case GS_ASTRO_6:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "I've got a lot to say, yeah. Those beans can top off a secret bounce shield if you are "
                              "already at max fuel! Bouncing with a shield won't cost any fuel.";
                        break;
                    }
                    case GS_ASTRO_7:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "It is true that you could put a few of the Talky Rocky submodes into the freezer until "
                              "the device drops below 66.2 degrees to make it snow in game. To stop the snow, exit and "
                              "enter the game again.";
                        break;
                    }
                    case GS_ASTRO_8:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "If you shake the device four times in the Talky Rocky menu, you will get runestones. "
                              "Everybody has runestones specifically for them. So compare them with a friend.";
                        break;
                    }
                    case GS_ASTRO_9:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message = "She who controls the beans controls the universe.";
                        break;
                    }
                    case GS_ASTRO_10:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message = "moon's haunted";
                        break;
                    }
                    case GS_ASTRO_11:
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "*loading pistol and getting back on the rocket-ship* moon's haunted";
                        break;
                    }
                    default: // 12
                    {
                        ((gs_pulpit_t*)pulpit->data)->message
                            = "CONGLATURATION !!! YOU HAVE COMPLETED A GREAT GAME. AND PROOVED THE JUSTICE OF OUR "
                              "CULTURE. NOW GO AND REST OUR HEROES !";
                        break;
                    }
                }
            }
            else if (tileType == GS_WALL_FORE)
            {
                if (y > 0
                    && (tData->tiles[x][y - 1].framePlus1 == GS_NO_TILE
                        || tData->tiles[x][y - 1].framePlus1 == GS_WALL_BACK))
                {
                    tData->tiles[x][y].framePlus1 = GS_WALL_FORE_GROUND;
                }
            }
        }
    }

    // add 3 circular space windows
    const vec_t windowCenters[] = {(vec_t){133, 225}, (vec_t){66, 100}, (vec_t){200, 100}};
    const int32_t windowRadii[] = {95, 30, 30};
    for (int x = 0; x < TILE_FIELD_WIDTH; x++)
    {
        for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
        {
            if (tData->tiles[x][y].framePlus1 != GS_WALL_BACK)
            {
                continue;
            }
            for (int i = 0; i < sizeof(windowCenters) / sizeof(windowCenters[0]); i++)
            {
                int32_t dx     = x - windowCenters[i].x;
                int32_t dy     = y - windowCenters[i].y;
                int32_t radius = windowRadii[i];
                if (dx * dx + dy * dy <= radius * radius)
                {
                    tData->tiles[x][y].framePlus1 = GS_NO_TILE;
                    break;
                }
            }
        }
    }
}

void gs_clearMoonTilemap(gs_entity_t* self)
{
    gs_tilemap_t* tData = (gs_tilemap_t*)self->data;
    for (int x = 0; x < TILE_FIELD_WIDTH; x++)
    {
        for (int y = 0; y < TILE_FIELD_HEIGHT; y++)
        {
            tData->tiles[x][y].framePlus1 = 0;
        }
    }
}

void gs_drawTileMap(gs_entity_t* self)
{
    gs_tilemap_t* tData = (gs_tilemap_t*)self->data;

    int8_t shiftBy = 6 + self->gameData->entityManager.zoom;

    int topLeftCamPixelX
        = (self->gameData->entityManager.camera.pos.x >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
          - (TFT_WIDTH >> 1);
    int topLeftCamPixelY
        = (self->gameData->entityManager.camera.pos.y >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
          - (TFT_HEIGHT >> 1);
    int newFieldPixelWidth  = TILE_FIELD_WIDTH << shiftBy;
    int newFieldPixelHeight = TILE_FIELD_HEIGHT << shiftBy;

    vec_t tilemapPixelOffset;
    if (self->gameData->entityManager.zoom <= 0)
    {
        tilemapPixelOffset = (vec_t){-((TILE_FIELD_WIDTH * 64) >> (-self->gameData->entityManager.zoom + 1)),
                                     -((TILE_FIELD_HEIGHT * 64) >> (-self->gameData->entityManager.zoom + 1))};
    }
    else
    {
        tilemapPixelOffset = (vec_t){-((TILE_FIELD_WIDTH * 64) << (self->gameData->entityManager.zoom - 1)),
                                     -((TILE_FIELD_HEIGHT * 64) << (self->gameData->entityManager.zoom - 1))};
    }
    int tileYIdx = topLeftCamPixelY / (1 << shiftBy) + (TILE_FIELD_HEIGHT >> 1);
    if (tileYIdx <= TILE_FIELD_HEIGHT >> 1)
    {
        tileYIdx--;
    }

    while (-(newFieldPixelHeight >> 1) + tileYIdx * (1 << shiftBy) < topLeftCamPixelY + TFT_HEIGHT)
    {
        int tileXIdx = topLeftCamPixelX / (1 << shiftBy) + (TILE_FIELD_WIDTH >> 1);
        if (tileXIdx <= TILE_FIELD_WIDTH >> 1)
        {
            tileXIdx--;
        }
        while (-(newFieldPixelWidth >> 1) + tileXIdx * (1 << shiftBy) < topLeftCamPixelX + TFT_WIDTH)
        {
            if (tileXIdx >= 0 && tileYIdx >= 0 && tileXIdx < TILE_FIELD_WIDTH && tileYIdx < TILE_FIELD_HEIGHT)
            {
                if (tData->tiles[tileXIdx][tileYIdx].framePlus1 != GS_NO_TILE)
                {
                    int drawX = tilemapPixelOffset.x + (tileXIdx << shiftBy) - topLeftCamPixelX;
                    int drawY = tilemapPixelOffset.y + (tileYIdx << shiftBy) - topLeftCamPixelY;
                    drawWsgSimpleScaled(&self->gameData->assets[self->assetIndex]
                                             .frames[tData->tiles[tileXIdx][tileYIdx].framePlus1 - 1],
                                        drawX, drawY, self->gameData->entityManager.zoom,
                                        self->gameData->entityManager.zoom);
                }
            }
            tileXIdx++;
        }
        tileYIdx++;
    }
}

void gs_collisionCheck(gs_entity_t* tilemap, gs_entity_t* ent, gs_hitInfo_t* hitInfo)
{
    if (ent->colliderType != GS_CIRCLE)
    {
        // no hit
        return;
    }
    // subtract half the Tilemap coordinates by bitshifting 1 because it's centered on the world origin.
    // Any bitshifting by 6 goes between a tileIdx and pixel coordinates because tiles are 64x64 pixels.
    // Any bitshifting by DECIMAL_BITS which is 4 goes between pixel coordinates and true coordinates.
    vec_t localPos
        = addVec2d(ent->pos, (vec_t){TILE_FIELD_WIDTH << (5 + DECIMAL_BITS), TILE_FIELD_HEIGHT << (5 + DECIMAL_BITS)});
    // get the bounds for a kernel of nearby Tiles to check
    vec_t topLeftTile     = (vec_t){0, 0};
    vec_t bottomRightTile = (vec_t){0, 0};
    if (localPos.x >= 0)
    {
        if (localPos.x > (TILE_FIELD_WIDTH << (6 + DECIMAL_BITS)))
        {
            topLeftTile.x     = TILE_FIELD_WIDTH - 1;
            bottomRightTile.x = TILE_FIELD_WIDTH - 1;
        }
        else
        {
            topLeftTile.x     = MAX((localPos.x >> (6 + DECIMAL_BITS)) - 1, 0);
            bottomRightTile.x = MIN((localPos.x >> (6 + DECIMAL_BITS)) + 1, TILE_FIELD_WIDTH - 1);
        }
    }
    if (localPos.y >= 0)
    {
        if (localPos.y > (TILE_FIELD_HEIGHT << (6 + DECIMAL_BITS)))
        {
            topLeftTile.y     = TILE_FIELD_HEIGHT - 1;
            bottomRightTile.y = TILE_FIELD_HEIGHT - 1;
        }
        else
        {
            topLeftTile.y     = MAX((localPos.y >> (6 + DECIMAL_BITS)) - 1, 0);
            bottomRightTile.y = MIN((localPos.y >> (6 + DECIMAL_BITS)) + 1, TILE_FIELD_HEIGHT - 1);
        }
    }
    gs_tilemap_t* tmData = (gs_tilemap_t*)tilemap->data;
    // Check tiles in the kernel for a collision
    int32_t closestSqDist      = INT32_MAX;
    const int32_t tileHalfSize = 32 << DECIMAL_BITS;
    // vec_t entityPixelPos = (vec_t){ent->pos.x/(1<<DECIMAL_BITS),ent->pos.y/(1<<DECIMAL_BITS)};
    for (int y = topLeftTile.y; y <= bottomRightTile.y; y++)
    {
        for (int x = topLeftTile.x; x <= bottomRightTile.x; x++)
        {
            // https://gamedev.stackexchange.com/questions/96337/collision-between-aabb-and-circle
            // Add half a tile to get the center point.
            vec_t tilePos = (vec_t){((x << 6) + 32) << DECIMAL_BITS, ((y << 6) + 32) << DECIMAL_BITS};
            tilePos       = subVec2d(
                tilePos, (vec_t){TILE_FIELD_WIDTH << (5 + DECIMAL_BITS), TILE_FIELD_HEIGHT << (5 + DECIMAL_BITS)});
            vec_t distance     = subVec2d(ent->pos, tilePos);
            vec_t clampDst     = (vec_t){CLAMP(distance.x, -tileHalfSize, tileHalfSize),
                                         CLAMP(distance.y, -tileHalfSize, tileHalfSize)};
            vec_t closestPoint = addVec2d(tilePos, clampDst);
            int32_t sqDist     = sqMagVec2d(subVec2d(closestPoint, ent->pos));
            if (tmData->tiles[x][y].framePlus1 != GS_WALL_BACK && tmData->tiles[x][y].framePlus1 != GS_NO_TILE
                && sqDist < closestSqDist && sqDist < ent->collider.circle.radius * ent->collider.circle.radius)
            {
                closestSqDist   = sqDist;
                hitInfo->hit    = true;
                hitInfo->pos    = closestPoint;
                hitInfo->tile_i = x;
                hitInfo->tile_j = y;
                hitInfo->normal = subVec2d(ent->pos, closestPoint);
                if (hitInfo->normal.x == 0 && hitInfo->normal.y == 0)
                {
                    int32_t xFaceDistance = tileHalfSize - (distance.x < 0 ? -distance.x : distance.x);
                    int32_t yFaceDistance = tileHalfSize - (distance.y < 0 ? -distance.y : distance.y);
                    vec_t velocity        = {0};
                    if (ent->dataType == GS_GOSSIP_STONE_DATA)
                    {
                        velocity = ((gs_gossipStone_t*)ent->data)->vel;
                    }
                    else if (ent->dataType == GS_BEAN_DATA)
                    {
                        velocity = ((gs_bean_t*)ent->data)->physics.vel;
                    }

                    if (xFaceDistance <= yFaceDistance)
                    {
                        int32_t direction = distance.x < 0 ? -1 : distance.x > 0 ? 1 : (velocity.x > 0 ? -1 : 1);
                        hitInfo->normal   = (vec_t){direction * (1 << 8), 0};
                        hitInfo->pos      = (vec_t){tilePos.x + direction * tileHalfSize, ent->pos.y};
                    }
                    else
                    {
                        int32_t direction = distance.y < 0 ? -1 : distance.y > 0 ? 1 : (velocity.y > 0 ? -1 : 1);
                        hitInfo->normal   = (vec_t){0, direction * (1 << 8)};
                        hitInfo->pos      = (vec_t){ent->pos.x, tilePos.y + direction * tileHalfSize};
                    }
                }
                else
                {
                    fastNormVec(&hitInfo->normal.x, &hitInfo->normal.y);
                }
            }
        }
    }
}

static vec_t gs_getAssetCenter(const gs_entity_t* entity)
{
    const gs_asset_t* asset = &entity->gameData->assets[entity->assetIndex];
    const wsg_t* frame      = &asset->frames[entity->currentAnimationFrame];
    return (vec_t){
        entity->pos.x - ((int32_t)asset->originX << DECIMAL_BITS) + ((int32_t)frame->w << (DECIMAL_BITS - 1)),
        entity->pos.y - ((int32_t)asset->originY << DECIMAL_BITS) + ((int32_t)frame->h << (DECIMAL_BITS - 1)),
    };
}

static void gs_addFuel(gs_gossipStone_t* gsData, int32_t amount)
{
    int32_t fuel = gsData->fuel + amount;
    gsData->fuel = (int16_t)MIN(fuel, 30000);
}

static void gs_setFuelEmptyGossip(gs_entity_t* gossipStone)
{
    static const char* messageList[] = {"No more juice. Just hit B to give up."};
    gs_gossip_t* gossipData          = (gs_gossip_t*)gossipStone->gameData->entityManager.gossip->data;

    gossipData->messageList        = messageList;
    gossipData->index              = 0;
    gossipData->arr_size           = ARRAY_SIZE(messageList);
    gossipData->progress           = 0;
    gossipData->dialogueFinished   = false;
    gossipData->onDialogueFinished = NULL;
}

static void gs_addShield(gs_gossipStone_t* gsData, int8_t amount)
{
    int8_t shield        = gsData->shieldHealth + amount;
    gsData->shieldHealth = (int8_t)MIN(shield, 8);
}

static void gs_updateFuelLeds(const gs_gossipStone_t* gsData, uint32_t clock)
{
    const int32_t ledChunk      = 10000;
    int32_t fuel                = CLAMP(gsData->fuel, 0, 30000);
    int32_t colorStyle          = MIN(fuel / 10000, 2);
    int32_t stageFuel           = (fuel - colorStyle * 10000) * 6;
    led_t leds[CONFIG_NUM_LEDS] = {0};

    for (uint8_t i = 0; i < 6; i++)
    {
        int32_t ledFuel = stageFuel - i * ledChunk;
        if (ledFuel >= ledChunk)
        {
            leds[i].r = colorStyle == 2 ? 0 : 255;
            leds[i].g = colorStyle == 0 ? 0 : 255;
        }
        else if (ledFuel < 0)
        {
            leds[i].r = colorStyle == 0 ? 0 : 255;
            leds[i].g = colorStyle == 2 ? 255 : 0;
        }
        else
        {
            switch (colorStyle)
            {
                case 0:
                    leds[i].r = (ledFuel * 255) / ledChunk;
                    break;
                case 1:
                    leds[i].r = 255;
                    leds[i].g = (ledFuel * 255) / ledChunk;
                    break;
                default:
                    leds[i].r = 255 - (ledFuel * 255) / ledChunk;
                    leds[i].g = 255;
                    break;
            }
        }
    }

    for (uint8_t i = 6; i < 14; i++)
    {
        if (gsData->shieldHealth + 6 > i)
            leds[LEDsLUT[i]].b = 255;
    }

    if (fuel < 5000 && fuel > 0 && (clock / 30) % 2 == 0)
    {
        for (uint8_t i = 6; i < 14; i++)
        {
            leds[i].r = 255;
        }
    }

    setLeds(leds, CONFIG_NUM_LEDS);
}

static gs_entity_t* gs_createBean(gs_entity_t* pulpit)
{
    gs_gameData_t* gameData = pulpit->gameData;
    gs_asset_t* beanAsset   = &gameData->assets[GS_BEAN_ASSET];
    const wsg_t* beanFrame  = &beanAsset->frames[0];
    vec_t pulpitCenter      = gs_getAssetCenter(pulpit);
    vec_t beanPos           = {
        pulpitCenter.x - ((int32_t)beanFrame->w << (DECIMAL_BITS - 1)) + ((int32_t)beanAsset->originX << DECIMAL_BITS),
        pulpitCenter.y - (32 << DECIMAL_BITS) - ((int32_t)beanFrame->h << (DECIMAL_BITS - 1))
            + ((int32_t)beanAsset->originY << DECIMAL_BITS),
    };

    gs_entity_t* bean = gs_createEntityBefore(gameData->entityManager.gossipStoneNode->next, &gameData->entityManager,
                                              1, GS_NO_ANIMATION, true, GS_BEAN_ASSET, 1, beanPos, gameData);
    if (bean == NULL)
    {
        return NULL;
    }

    gs_bean_t* beanData = heap_caps_calloc(1, sizeof(gs_bean_t), MALLOC_CAP_SPIRAM);
    if (beanData == NULL)
    {
        bean->destroyFlag = true;
        switchToSwadgeMode(&mainMenuMode);
        return NULL;
    }

    beanData->physics.vel               = rotateVec2d((vec_t){-10000, 0}, gs_randomInt(0, 180));
    beanData->physics.bounceNumerator   = 1;
    beanData->physics.bounceDenominator = 1;
    beanData->physics.gravity           = 0;
    bean->data                          = beanData;
    bean->dataType                      = GS_BEAN_DATA;
    bean->updateFunction                = gs_updateBean;
    bean->drawFunction                  = gs_drawAssetZoomable;
    bean->colliderType                  = GS_CIRCLE;
    bean->collider.circle.radius        = 14 << DECIMAL_BITS;
    return bean;
}

static void gs_updateBean(gs_entity_t* self)
{
    gs_bean_t* beanData     = (gs_bean_t*)self->data;
    beanData->physics.vel.x = beanData->physics.vel.x * 39 / 40;
    beanData->physics.vel.y = beanData->physics.vel.y * 39 / 40;
    gs_updatePhysicsObject(self);

    gs_entity_t* gossipStone = self->gameData->entityManager.gossipStone;
    int64_t dx               = (int64_t)self->pos.x - gossipStone->pos.x;
    int64_t dy               = (int64_t)self->pos.y - gossipStone->pos.y;
    int64_t pickupRadius     = self->collider.circle.radius + gossipStone->collider.circle.radius;
    bool overlapping         = dx * dx + dy * dy <= pickupRadius * pickupRadius;
    if (!beanData->leftGossipStone)
    {
        beanData->leftGossipStone = !overlapping;
    }
    else if (overlapping)
    {
        gs_addShield((gs_gossipStone_t*)gossipStone->data, 4);
        self->destroyFlag = true;
    }
}

static void gs_updatePulpit(gs_entity_t* self)
{
    gs_pulpit_t* pulpitData = (gs_pulpit_t*)self->data;
    if (!pulpitData->secondBeanPending)
    {
        return;
    }

    uint32_t elapsedUs = self->gameData->elapsedUs;
    if (elapsedUs < pulpitData->secondBeanDelayUs)
    {
        pulpitData->secondBeanDelayUs -= elapsedUs;
        return;
    }

    pulpitData->secondBeanPending = false;
    gs_createBean(self);
}

static void gs_awardPulpitOnLanding(gs_entity_t* gossipStone)
{
    const int64_t proximity    = (int64_t)64 << DECIMAL_BITS;
    const int64_t proximitySq  = proximity * proximity;
    gs_entity_t* nearestPulpit = NULL;
    int64_t nearestDistanceSq  = proximitySq + 1;
    node_t* curNode            = gossipStone->gameData->entityManager.entities->first;
    while (curNode != NULL)
    {
        gs_entity_t* pulpit = (gs_entity_t*)curNode->val;
        if (pulpit->assetIndex == GS_PULPIT_ASSET)
        {
            vec_t center       = gs_getAssetCenter(pulpit);
            int64_t dx         = (int64_t)gossipStone->pos.x - center.x;
            int64_t dy         = (int64_t)gossipStone->pos.y - center.y;
            int64_t distanceSq = dx * dx + dy * dy;
            if (distanceSq < nearestDistanceSq)
            {
                nearestPulpit     = pulpit;
                nearestDistanceSq = distanceSq;
            }
        }
        curNode = curNode->next;
    }

    if (nearestPulpit == NULL || nearestDistanceSq > proximitySq)
    {
        return;
    }

    gs_pulpit_t* pulpitData = (gs_pulpit_t*)nearestPulpit->data;
    if (pulpitData->activated)
    {
        return;
    }

    if (pulpitData->lastPulpit)
    {
        trophyUpdate(&(*gossipStone->gameData->trophyData)[THE_LAST_PULPIT_TROPH], 1, true);
    }

    gs_gossip_t* gossipData        = (gs_gossip_t*)gossipStone->gameData->entityManager.gossip->data;
    gossipData->messageList        = &pulpitData->message;
    gossipData->index              = 0;
    gossipData->arr_size           = 1;
    gossipData->progress           = 0;
    gossipData->dialogueFinished   = false;
    gossipData->onDialogueFinished = NULL;

    pulpitData->activated = true;
    gs_addFuel((gs_gossipStone_t*)gossipStone->data, 30000);
    if (gs_createBean(nearestPulpit) != NULL)
    {
        pulpitData->secondBeanPending = true;
        pulpitData->secondBeanDelayUs = 250000;
    }
}

void gs_updateGossipStone(gs_entity_t* self)
{
    if (!self->drawFunction) // it is dead
    {
        return;
    }
    gs_gossipStone_t* gsData = (gs_gossipStone_t*)self->data;
    // dynamic gravity on the moon
    if (self->gameData->submode == GS_MOON_SUBMODE)
    {
        gsData->gravity = 100;
        if (self->gameData->entityManager.tilemap)
        {
            vec_t localPos = addVec2d(
                self->pos, (vec_t){TILE_FIELD_WIDTH << (5 + DECIMAL_BITS), TILE_FIELD_HEIGHT << (5 + DECIMAL_BITS)});
            int32_t tileX = localPos.x >> (6 + DECIMAL_BITS);
            int32_t tileY = localPos.y >> (6 + DECIMAL_BITS);
            if (tileX >= 0 && tileX < TILE_FIELD_WIDTH && tileY >= 0 && tileY < TILE_FIELD_HEIGHT
                && ((gs_tilemap_t*)self->gameData->entityManager.tilemap->data)->tiles[tileX][tileY].framePlus1
                       == GS_NO_TILE)
            {
                gsData->gravity = 0;
            }
        }
    }
    // angular physics
    if (self->gameData->touchState[0].touched && self->gameData->previousTouchState[0].touched && gsData->rcsEnabled)
    {
        int32_t touchScroll = self->gameData->previousTouchState[0].position - self->gameData->touchState[0].position;
        gsData->angVel += (touchScroll * self->gameData->elapsedUs) >> 10;
    }
    // angular drag per frame
    gsData->angVel = gsData->angVel * 39 / 40;
    // printf("ang vel: %d\n", gsData->angVel);
    // printf("elapsed trunc: %d\n",self->gameData->elapsedUs>>2);
    // printf("uhhh: %d\n", gsData->angVel * (self->gameData->elapsedUs>>2));
    // printf("heh? %d\n", gsData->angVel * (self->gameData->elapsedUs>>2) / 24);
    gsData->rotateDeg += gsData->angVel * (self->gameData->elapsedUs >> 2) / 1000000;
    gsData->rotateDeg %= 360 << DECIMAL_BITS;
    if (gsData->rotateDeg < 0)
    {
        gsData->rotateDeg += 360 << DECIMAL_BITS;
    }

    gs_flame_t* fData = (gs_flame_t*)gsData->flame->data;
    fData->rotateDeg  = gsData->rotateDeg;

    // translational physics
    int32_t thrust = 1024 - self->gameData->touchState[1].position;
    fData->flameOn = self->gameData->touchState[1].touched && gsData->throttleEnabled && gsData->fuel > 0;
    if (fData->flameOn)
    {
        vec_t rocketForce = rotateVec2d((vec_t){0, 1 << DECIMAL_BITS}, (gsData->rotateDeg >> DECIMAL_BITS) + 180);
        rocketForce       = mulVec2d(rocketForce, thrust * self->gameData->elapsedUs);
        gsData->vel       = addVec2d(gsData->vel, divVec2d(rocketForce, 10000000));

        uint64_t fuelUsed        = (uint64_t)thrust * self->gameData->elapsedUs + gsData->fuelUseRemainder;
        gsData->fuelUseRemainder = fuelUsed % 3000000;
        int32_t fuelToUse        = (int32_t)(fuelUsed / 3000000);
        if (fuelToUse >= gsData->fuel)
        {
            gsData->fuel = 0;
            gs_setFuelEmptyGossip(self);
        }
        else
        {
            gsData->fuel -= (int16_t)fuelToUse;
        }
    }

    if (gs_updatePhysicsObject(self))
    {
        gs_awardPulpitOnLanding(self);
    }

    if (self->gameData->submode == GS_MOON_SUBMODE)
    {
        int shieldTrack = gsData->shieldHealth > 0 ? 5 : 6;
        if (self->gameData->curTrack != shieldTrack)
        {
            self->gameData->curTrack = shieldTrack;
            globalMidiPlayerPlaySongCb(&self->gameData->midis[shieldTrack], MIDI_BGM, midiDoneCb);
        }
    }

    if (gsData->rcsEnabled)
    {
        gs_updateFuelLeds(gsData, self->gameData->clock);
    }

    gsData->flame->pos = self->pos;

    // printf("pos x: %d pos y: %d\n", self->pos.x, self->pos.y);

    self->gameData->entityManager.camera.vel = self->gameData->entityManager.camera.pos;
    if (self->pos.y < 0xFFFF || self->gameData->submode == GS_MOON_SUBMODE)
    {
        self->gameData->entityManager.camera.pos.y = self->pos.y;
    }
    self->gameData->entityManager.camera.pos.x = self->pos.x;
    self->gameData->entityManager.camera.vel
        = subVec2d(self->gameData->entityManager.camera.pos, self->gameData->entityManager.camera.vel);

    // move the shield to follow this.
    gsData->shield->pos = self->pos;
}

void gs_drawGossipStone(gs_entity_t* self)
{
    gs_gossipStone_t* gsData = (gs_gossipStone_t*)self->data;

    int asseteIdx = MAX(self->assetIndex + self->gameData->entityManager.zoom, GS_GOSSIP_STONE_TINY_ASSET);

    int32_t x        = ((self->pos.x - self->gameData->entityManager.camera.pos.x)
                        >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                       + (TFT_WIDTH >> 1) - self->gameData->assets[asseteIdx].originX;
    int32_t y        = ((self->pos.y - self->gameData->entityManager.camera.pos.y)
                        >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                       + (TFT_HEIGHT >> 1) - self->gameData->assets[asseteIdx].originY;
    int32_t finalRot = gsData->rotateDeg >> DECIMAL_BITS;
    finalRot         = (finalRot + 45) % 360;
    if (self->palleteIdx)
    {
        drawWsgPalette(&self->gameData->assets[asseteIdx].frames[self->currentAnimationFrame], x, y,
                       &self->gameData->entityManager.palettes[self->palleteIdx], self->flipped, false, finalRot);
    }
    else
    {
        drawWsg(&self->gameData->assets[asseteIdx].frames[self->currentAnimationFrame], x, y, self->flipped, false,
                finalRot);
    }
    if (gsData->gravity == 0)
    {
        drawText(&self->gameData->font_gossip, c555, "ZERO-G", 220, 5);
    }
}

void gs_randomizeStarData(gs_entity_t* self)
{
    gs_star_t* sData                  = (gs_star_t*)self->data;
    self->gameFramesPerAnimationFrame = gs_randomInt(5, 30);
    sData->linearPlayback             = gs_randomInt(0, 1);
    sData->startFrame                 = gs_randomInt(0, self->gameData->assets[self->assetIndex].numFrames - 1);
    uint8_t endFrame                  = sData->startFrame;
    if (gs_randomInt(0, 1) && sData->startFrame < self->gameData->assets[self->assetIndex].numFrames - 1)
    {
        endFrame = gs_randomInt(sData->startFrame + 1, self->gameData->assets[self->assetIndex].numFrames - 1);
    }
    sData->frameCount           = endFrame - sData->startFrame; // it's actually the frame count minus 1.
    self->currentAnimationFrame = sData->startFrame;
}

void gs_updateStar(gs_entity_t* self)
{
    // fake movement during talking cutscene moment, approaching moon
    if (self->gameData->entityManager.gossipStone->updateFunction == NULL)
    {
        self->pos = subVec2d(self->pos, self->gameData->entityManager.camera.vel);
    }
}

void gs_updateFarStar(gs_entity_t* self)
{
    if (self->gameData->entityManager.camera.vel.x == 0 && self->gameData->entityManager.camera.vel.y == 0)
    {
        return;
    }
    gs_randomizeStarData(self);

    uint32_t longOdds = TFT_WIDTH * abs(self->gameData->entityManager.camera.vel.y);

    uint32_t total = longOdds + TFT_HEIGHT * abs(self->gameData->entityManager.camera.vel.x);
    uint32_t roll  = gs_randomInt(0, total);

    if (roll <= longOdds) // it warps to a long edge
    {
        if (self->gameData->entityManager.camera.vel.y < 0)
        {
            self->pos.x = self->gameData->entityManager.camera.pos.x
                          + gs_randomInt(-(TFT_WIDTH << (DECIMAL_BITS - 1)), TFT_WIDTH << (DECIMAL_BITS - 1));
            self->pos.y = self->gameData->entityManager.camera.pos.y - (TFT_HEIGHT << (DECIMAL_BITS - 1))
                          - (16 << DECIMAL_BITS);
        }
        else
        {
            self->pos.x = self->gameData->entityManager.camera.pos.x
                          + gs_randomInt(-(TFT_WIDTH << (DECIMAL_BITS - 1)), TFT_WIDTH << (DECIMAL_BITS - 1));
            self->pos.y = self->gameData->entityManager.camera.pos.y + (TFT_HEIGHT << (DECIMAL_BITS - 1))
                          + (16 << DECIMAL_BITS);
        }
    }
    else // it warps to a short edge
    {
        if (self->gameData->entityManager.camera.vel.x < 0)
        {
            self->pos.x
                = self->gameData->entityManager.camera.pos.x - (TFT_WIDTH << (DECIMAL_BITS - 1)) - (16 << DECIMAL_BITS);
            self->pos.y = self->gameData->entityManager.camera.pos.y
                          + gs_randomInt(-(TFT_HEIGHT << (DECIMAL_BITS - 1)), TFT_HEIGHT << (DECIMAL_BITS - 1));
        }
        else
        {
            self->pos.x
                = self->gameData->entityManager.camera.pos.x + (TFT_WIDTH << (DECIMAL_BITS - 1)) + (16 << DECIMAL_BITS);
            self->pos.y = self->gameData->entityManager.camera.pos.y
                          + gs_randomInt(-(TFT_HEIGHT << (DECIMAL_BITS - 1)), TFT_HEIGHT << (DECIMAL_BITS - 1));
        }
    }
}

void gs_drawStar(gs_entity_t* self)
{
    gs_star_t* sData = (gs_star_t*)self->data;
    self->animationTimer++;
    if (self->animationTimer >= self->gameFramesPerAnimationFrame)
    {
        self->animationTimer = 0;

        if (sData->linearPlayback)
        {
            self->currentAnimationFrame++;
            if (self->currentAnimationFrame >= sData->startFrame + sData->frameCount)
                self->currentAnimationFrame = 0;
        }
        else
        {
            self->currentAnimationFrame = gs_randomInt(sData->startFrame, sData->startFrame + sData->frameCount);
        }
    }

    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x)
                 >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                + (TFT_WIDTH >> 1) - self->gameData->assets[self->assetIndex].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y)
                 >> (DECIMAL_BITS - self->gameData->entityManager.zoom))
                + (TFT_HEIGHT >> 1) - self->gameData->assets[self->assetIndex].originY;
    drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y);
}

void gs_enableFlightControls(gs_entity_t* self)
{
    gs_entity_t* gossipStone           = ((gs_gossip_t*)self->data)->gossipStone;
    gossipStone->currentAnimationFrame = 0;
    gossipStone->paused                = true;
    gs_gossipStone_t* gsData           = (gs_gossipStone_t*)gossipStone->data;
    gsData->rcsEnabled                 = true;
    gsData->throttleEnabled            = true;
}

void gs_updateMoon(gs_entity_t* self)
{
    // Just doing some prophecy scene management with the little moon that happens to be present for the scene.
    if (self->gameData->entityManager.gossipStone->pos.y < 30000)
    {
        self->updateFunction                                                                  = NULL;
        ((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->throttleEnabled = false;
        ((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->gravity         = 0;
        ((gs_flame_t*)((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->flame->data)->flameOn
            = false;
        gs_gossip_t* gData         = (gs_gossip_t*)self->gameData->entityManager.gossip->data;
        gData->gossipStone->paused = false;
        gData->messageList         = prophecyEndSceneList;
        gData->arr_size            = PROPHECY_END_SCENE_COUNT;
        gData->dialogueFinished    = false;
        gData->onDialogueFinished  = gs_spawnBigMoon;
        gData->index               = 0;
        gData->progress            = 0;
    }
}

void gs_delayBigMoon(gs_entity_t* self)
{
    gs_bigMoon_t* bmData = (gs_bigMoon_t*)self->data;
    bmData->deltaScale++;
    // bmData->scale = (bmData->deltaScale * 64 / 1000);
    q24_8 increaseBy = gs_lerp(1, bmData->deltaScale, bmData->scale);
    if (bmData->deltaScale % MAX(1, ((1000 / 40) - (bmData->scale / 40))) == 0)
    {
        bmData->scale += increaseBy;
    }
    if (bmData->deltaScale > 1000)
    {
        bmData->deltaScale   = 0;
        self->updateFunction = gs_updateBigMoon;
    }
}

void gs_updateBigMoon(gs_entity_t* self)
{
    // The big moon pulls the gossip stone in.
    gs_entity_t* gs = self->gameData->entityManager.gossipStone;
    vec_t gsVec     = subVec2d(gs->pos, self->pos);
    gsVec           = divVec2d(mulVec2d(gsVec, 199), 200);
    gs->pos         = addVec2d(self->pos, gsVec);

    if (sqMagVec2d(gsVec) > 17000000)
    {
        return;
    }
    gs_bigMoon_t* bmData = (gs_bigMoon_t*)self->data;
    bmData->deltaScale++;
    q24_8 increaseBy = gs_lerp(512, bmData->deltaScale >> 1, bmData->scale);
    bmData->scale += (increaseBy >> 9);
    // printf("scale %d\n", bmData->scale);
    if (self->assetIndex == GS_LANDING_ASSET && bmData->scale > 200 && bmData->scale % 100 == 0
        && self->gameData->entityManager.zoom > -5)
    {
        self->gameData->entityManager.zoom--;
    }
    if (bmData->scale > bmData->targetScale)
    {
        // update the trophy
        trophyUpdate(&(*self->gameData->trophyData)[THE_MOON_TROPH], 1, true);
        self->updateFunction = NULL;
        if (bmData->callback)
        {
            bmData->callback(self);
        }
    }
}

void gs_drawBigMoon(gs_entity_t* self)
{
    gs_bigMoon_t* bmData = (gs_bigMoon_t*)self->data;
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1);
    x -= FROM_FX_QN(
        MUL_FX_QN(TO_FX_QN(self->gameData->assets[self->assetIndex].originX, FRAC_BITS), bmData->scale, FRAC_BITS),
        FRAC_BITS);
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1);
    y -= FROM_FX_QN(
        MUL_FX_QN(TO_FX_QN(self->gameData->assets[self->assetIndex].originY, FRAC_BITS), bmData->scale, FRAC_BITS),
        FRAC_BITS);
    drawWsgSmoothScaled(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y,
                        bmData->scale, bmData->scale);
}

void gs_spawnBigMoon(gs_entity_t* self)
{
    self->gameData->entityManager.gossipStone->updateFunction                 = gs_updateGossipStone;
    ((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->vel = (vec_t){0, 0};
    // Where the moon is spawning relative to the GossipStone.
    vec_t moonOffset = mulVec2d(
        (vec_t){self->gameData->entityManager.camera.vel.x / 16, self->gameData->entityManager.camera.vel.y / 16}, 200);
    // if it is so close that it would pop on screen
    if (sqMagVec2d(moonOffset) < 140 * 140)
    {
        // make the offset be the length of half the tft width.
        vec_t norm = (vec_t){self->gameData->entityManager.camera.vel.x, self->gameData->entityManager.camera.vel.y};
        fastNormVec(&norm.x, &norm.y);
        norm       = divVec2d(norm, 64);
        moonOffset = mulVec2d(norm, 140);
    }
    moonOffset.x *= 16;
    moonOffset.y *= 16;

    node_t* gStoneNode = gs_findLastNodeOfType(self, GS_GOSSIP_STONE_DATA);
    gs_entity_t* moon  = gs_createEntityBefore(
        gStoneNode, &self->gameData->entityManager, 1, GS_NO_ANIMATION, false, GS_HI_RES_MOON_ASSET, 1,
        addVec2d(self->gameData->entityManager.gossipStone->pos, moonOffset), self->gameData);
    moon->updateFunction                     = gs_delayBigMoon;
    moon->drawFunction                       = gs_drawBigMoon;
    moon->data                               = heap_caps_calloc(1, sizeof(gs_bigMoon_t), MALLOC_CAP_SPIRAM);
    moon->dataType                           = GS_BIG_MOON_DATA;
    ((gs_bigMoon_t*)moon->data)->scale       = 1;
    ((gs_bigMoon_t*)moon->data)->callback    = gs_spawnLanding;
    ((gs_bigMoon_t*)moon->data)->targetScale = 700;
    gs_entity_t* blueMoon                    = gs_createEntityBefore(
        gStoneNode, &self->gameData->entityManager, 1, GS_NO_ANIMATION, false, GS_BLUE_MOON_ASSET, 1,
        addVec2d(self->gameData->entityManager.gossipStone->pos, moonOffset), self->gameData);
    blueMoon->updateFunction                     = gs_updateBigMoon;
    blueMoon->drawFunction                       = gs_drawBigMoon;
    blueMoon->data                               = heap_caps_calloc(1, sizeof(gs_bigMoon_t), MALLOC_CAP_SPIRAM);
    blueMoon->dataType                           = GS_BIG_MOON_DATA;
    ((gs_bigMoon_t*)blueMoon->data)->scale       = 1; // q24_8 for 0.125
    ((gs_bigMoon_t*)blueMoon->data)->targetScale = 800;
}

void gs_destroySelf(gs_entity_t* self)
{
    self->destroyFlag = true;
}

void gs_spawnLanding(gs_entity_t* self)
{
    self->destroyFlag = true;
    node_t* cur       = self->gameData->entityManager.entities->first;
    while (cur)
    {
        gs_entity_t* star = (gs_entity_t*)cur->val;
        if (star->assetIndex == GS_STAR_ASSET)
        {
            star->pos = self->gameData->entityManager.camera.pos;
        }
        cur = cur->next;
    }
    gs_entity_t* landing = gs_createEntityBefore(
        gs_findLastNodeOfType(self, GS_GOSSIP_STONE_DATA), &self->gameData->entityManager, 1, GS_NO_ANIMATION, false,
        GS_LANDING_ASSET, 1, self->gameData->entityManager.gossipStone->pos, self->gameData);
    landing->updateFunction                     = gs_updateBigMoon;
    landing->drawFunction                       = gs_drawBigMoon;
    landing->data                               = heap_caps_calloc(1, sizeof(gs_bigMoon_t), MALLOC_CAP_SPIRAM);
    landing->dataType                           = GS_BIG_MOON_DATA;
    ((gs_bigMoon_t*)landing->data)->scale       = 1;
    ((gs_bigMoon_t*)landing->data)->callback    = gs_switchMoonSubmode;
    ((gs_bigMoon_t*)landing->data)->targetScale = 800;
}

void gs_positionWave(gs_entity_t* self)
{
    gs_wave_t* wData            = (gs_wave_t*)self->data;
    wData->reverseAnim          = false;
    self->currentAnimationFrame = 0;
    self->animationTimer        = 0;
    self->pos.x                 = self->gameData->entityManager.camera.pos.x
                                  + gs_randomInt(-(TFT_WIDTH << (DECIMAL_BITS - 1)), TFT_WIDTH << (DECIMAL_BITS - 1));
    self->pos.y                 = 0xFFFF + gs_randomInt(92 << DECIMAL_BITS, 103 << DECIMAL_BITS);
    self->pos.y += wData->fore * (11 << DECIMAL_BITS);
    wData->velX = gs_randomInt(20, 30);
}

void gs_randomizeWaveData(gs_entity_t* self)
{
    self->currentAnimationFrame           = gs_randomInt(0, 4);
    self->gameFramesPerAnimationFrame     = self->currentAnimationFrame * 3 + 3;
    self->animationTimer                  = gs_randomInt(0, (self->currentAnimationFrame - 1) * 3 + 3);
    ((gs_wave_t*)self->data)->reverseAnim = gs_randomInt(0, 1);
}

void gs_updateFarWave(gs_entity_t* self)
{
    gs_randomizeWaveData(self);
    gs_positionWave(self);
    if (self->gameData->entityManager.camera.vel.x < 0)
    {
        self->pos.x
            = self->gameData->entityManager.camera.pos.x - (TFT_WIDTH << (DECIMAL_BITS - 1)) - (19 << DECIMAL_BITS);
    }
    else
    {
        self->pos.x
            = self->gameData->entityManager.camera.pos.x + (TFT_WIDTH << (DECIMAL_BITS - 1)) + (19 << DECIMAL_BITS);
    }
}

void gs_updateWave(gs_entity_t* self)
{
    int parallax = ((self->pos.y - (self->gameData->entityManager.camera.pos.y - (TFT_HEIGHT << (DECIMAL_BITS - 1))))
                    >> DECIMAL_BITS)
                   - 223;
    parallax *= -1;
    // printf("parallax %d\n", parallax);
    self->pos.x += ((gs_wave_t*)self->data)->velX * self->gameData->elapsedUs >> 17;
    int denominator = 120;
    if (denominator != 0)
    {
        self->pos.x += self->gameData->entityManager.camera.vel.x * (parallax - 5) / 24;
    }
}

void gs_drawWave(gs_entity_t* self)
{
    gs_wave_t* wData = (gs_wave_t*)self->data;
    self->animationTimer++;
    if (self->animationTimer >= self->gameFramesPerAnimationFrame)
    {
        self->animationTimer = 0;
        if (!wData->reverseAnim)
        {
            self->currentAnimationFrame++;
            self->gameFramesPerAnimationFrame += 3;
            if (self->currentAnimationFrame == self->gameData->assets[self->assetIndex].numFrames - 1)
            {
                wData->reverseAnim = true;
            }
        }
        else
        {
            self->currentAnimationFrame--;
            self->gameFramesPerAnimationFrame -= 3;
            if (self->currentAnimationFrame == 0)
            {
                wData->reverseAnim = false;
                gs_positionWave(self);
            }
        }
        self->currentAnimationFrame
            = CLAMP(self->currentAnimationFrame, 0, self->gameData->assets[self->assetIndex].numFrames - 1);
    }

    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1)
                - self->gameData->assets[self->assetIndex].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1)
                - self->gameData->assets[self->assetIndex].originY;

    drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y);
}

void gs_drawOcean(gs_entity_t* self)
{
    // printf("cam y %d\n", self->gameData->entityManager.camera.pos.y);
    // if(self->gameData->entityManager.camera.pos.y < ?)
    //  {
    //      return;
    //  }
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1);
    drawRectFilled(0, y, TFT_WIDTH, y + 16, c011);
}

// Sorts the player where it needs to be for rendering.
void gs_updateOcean(gs_entity_t* self)
{
    // resort for rendering order
    gs_ocean_t* oData    = (gs_ocean_t*)self->data;
    bool stoneAboveOcean = self->gameData->entityManager.gossipStone->pos.x < 62015
                           || self->gameData->entityManager.gossipStone->pos.x > 69055;
    if (stoneAboveOcean != oData->stoneAboveOcean)
    {
        oData->stoneAboveOcean = stoneAboveOcean;
        gs_entity_t* flame
            = removeEntry(self->gameData->entityManager.entities, self->gameData->entityManager.gossipStoneNode->next);
        removeEntry(self->gameData->entityManager.entities, self->gameData->entityManager.gossipStoneNode);
        if (stoneAboveOcean)
        {
            // add it before the ocean
            node_t* curNode = self->gameData->entityManager.entities->first;
            while (curNode != NULL)
            {
                if (((gs_entity_t*)curNode->val)->dataType == GS_OCEAN_DATA)
                {
                    addBefore(self->gameData->entityManager.entities, self->gameData->entityManager.gossipStone,
                              curNode);
                    break;
                }
                curNode = curNode->next;
            }
        }
        else
        {
            // add it after the hill
            node_t* curNode = self->gameData->entityManager.entities->first;
            while (curNode != NULL)
            {
                if (((gs_entity_t*)curNode->val)->assetIndex == GS_HILL_ASSET)
                {
                    addAfter(self->gameData->entityManager.entities, self->gameData->entityManager.gossipStone,
                             curNode);
                    break;
                }
                curNode = curNode->next;
            }
        }
        // add the flame after the gossip stone
        self->gameData->entityManager.gossipStoneNode = gs_findLastNodeOfType(self, GS_GOSSIP_STONE_DATA);
        addAfter(self->gameData->entityManager.entities, flame, self->gameData->entityManager.gossipStoneNode);
    }

    gs_entity_t* gossipStone = self->gameData->entityManager.gossipStone;
    gs_gossipStone_t* gsData = (gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data;
    // ground and water physics for the player. (bouancy, drag)
    //  ground collision
    if (gossipStone->pos.y > 0x1059F) // 0xFFFF + (82 << DECIMAL_BITS))
    {
        if (!stoneAboveOcean)
        {
            gossipStone->pos.y = 0x1059F;
            gsData->vel.y      = 0;
        }
        else
        {
            int32_t height = (gossipStone->pos.y - 0xFFFF) >> DECIMAL_BITS;
            gsData->vel.y -= (int32_t)(pow(height, 1.13) * self->gameData->elapsedUs) >> 18;
            gsData->vel = divVec2d(mulVec2d(gsData->vel, 99), 100);

            // create water particles
            int32_t threshold = MAX(height, 0);
            for (uint8_t i = 0; i < 50 + MIN((abs(gsData->vel.y) >> 4), 100); i++)
            {
                if (gs_randomInt(100, 132) < threshold)
                {
                    continue;
                }
                node_t* curNode = self->gameData->entityManager.entities->last;
                while (curNode != NULL)
                {
                    gs_entity_t* curEntity = (gs_entity_t*)curNode->val;
                    bool tooFar            = false;
                    if (curEntity->dataType == GS_FLAME_DATA)
                    {
                        curEntity = (gs_entity_t*)curNode->next->next->val;
                        tooFar    = true; // just steal an active particle at this point.
                    }
                    if (curEntity->dataType == GS_PARTICLE_DATA && (curEntity->updateFunction == NULL || tooFar))
                    {
                        // inactive particle found!
                        curEntity->updateFunction = gs_updateParticle;
                        curEntity->drawFunction   = gs_drawParticle;
                        curEntity->pos            = (vec_t){gossipStone->pos.x + gs_randomInt(-512, 512), 0x1069F};
                        ((gs_particle_t*)curEntity->data)->vel
                            = (vec_t){gs_randomInt(-(abs(gsData->vel.x) >> 1), abs(gsData->vel.x)) + gsData->vel.x,
                                      -1 * abs(gsData->vel.y) + gs_randomInt(-abs(gsData->vel.y), abs(gsData->vel.y))};
                        ((gs_particle_t*)curEntity->data)->despawnAtY
                            = 0x1069F + gs_randomInt(0, abs(gsData->vel.y) >> DECIMAL_BITS);
                        break;
                    }
                    curNode = curNode->prev;
                }
            }
        }
    }
}

void gs_drawHill(gs_entity_t* self)
{
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1)
                - self->gameData->assets[self->assetIndex].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1)
                - self->gameData->assets[self->assetIndex].originY;
    if (self->gameData->snowing)
    {
        drawWsgPaletteSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y,
                             &self->gameData->snowPal);
    }
    else
    {
        drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y);
    }
}

void gs_drawGrass(gs_entity_t* self)
{
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1)
                - self->gameData->assets[self->assetIndex].originX;
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1)
                - self->gameData->assets[self->assetIndex].originY;
    if (self->gameData->snowing)
    {
        drawWsgPaletteSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y,
                             &self->gameData->snowPal);
    }
    else
    {
        drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y);
    }
}

void gs_drawRain(gs_entity_t* self)
{
    int8_t offsetY = -((self->gameData->entityManager.camera.pos.y >> DECIMAL_BITS)
                       % self->gameData->assets[self->assetIndex].frames[0].h);
    int8_t offset  = -((self->gameData->entityManager.camera.pos.x >> DECIMAL_BITS)
                       % self->gameData->assets[self->assetIndex].frames[0].w);
    if (self->gameData->entityManager.camera.pos.y < 0)
    {
        offset -= self->gameData->assets[self->assetIndex].frames[0].h;
    }
    if (self->gameData->entityManager.camera.pos.x < 0)
    {
        offset -= self->gameData->assets[self->assetIndex].frames[0].w;
    }
    for (int i = 0; i < TFT_WIDTH / self->gameData->assets[self->assetIndex].frames[0].w + 1; i++)
    {
        for (int j = 0; j < TFT_WIDTH / self->gameData->assets[self->assetIndex].frames[0].h + 1; j++)
        {
            int32_t x = i * self->gameData->assets[self->assetIndex].frames[0].w + offset;
            int32_t y = j * self->gameData->assets[self->assetIndex].frames[0].h + offsetY;
            drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[self->currentAnimationFrame], x, y);
        }
    }
}

void gs_updateSnow(gs_entity_t* self)
{
#if defined(__XTENSA__) // only on hardware
    if (readTemperatureSensor() < 19)
    {
        if (!self->gameData->snowing)
        {
            self->gameData->snowing = true;
            trophyUpdate(&(*self->gameData->trophyData)[THE_COLD_TROPH], 1, true);
        }
        // Set rain off.
        node_t* cur = self->gameData->entityManager.entities->first;
        while (cur)
        {
            if (((gs_entity_t*)cur->val)->assetIndex == GS_RAIN_ASSET)
            {
                ((gs_entity_t*)cur->val)->drawFunction = NULL;
                break;
            }
            cur = cur->next;
        }
    }
#endif
    return;
}

void gs_drawSnow(gs_entity_t* self)
{
    if (!self->gameData->snowing)
    {
        return;
    }
    gs_drawRain(self);
}

void gs_updateParticle(gs_entity_t* self)
{
    gs_particle_t* pData = (gs_particle_t*)self->data;
    // gravity
    pData->vel.y
        += ((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->gravity * self->gameData->elapsedUs
           >> 17;
    // drag
    pData->vel = divVec2d(mulVec2d(pData->vel, 99), 100);
    self->pos.x += pData->vel.x * self->gameData->elapsedUs >> 20;
    self->pos.y += pData->vel.y * self->gameData->elapsedUs >> 20;
    if (self->pos.y > pData->despawnAtY)
    {
        self->updateFunction = NULL;
        self->drawFunction   = NULL;
    }
}

void gs_drawParticle(gs_entity_t* self)
{
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1);
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1);
    setPxTft(x, y, c344);
}

void gs_updateCrystalBall(gs_entity_t* self)
{
    if ((self->gameData->touchState[0].touched && !self->gameData->previousTouchState[0].touched)
        || (self->gameData->touchState[1].touched && !self->gameData->previousTouchState[1].touched))
    {
        trophyUpdate(&(*self->gameData->trophyData)[THE_CRYSTAL_TROPH], 1, true);
    }
    if (self->gameData->touchState[0].touched)
    {
        ((gs_crystalBall_t*)self->data)->colorScaling = (1023 - self->gameData->touchState[0].position) / 10;
    }
    if (self->gameData->touchState[1].touched)
    {
        ((gs_crystalBall_t*)self->data)->radiusShift = (1023 - self->gameData->touchState[1].position) / 171 + 3;
    }
}

void gs_drawCrystalBall(gs_entity_t* self)
{
    gs_crystalBall_t* cbData = (gs_crystalBall_t*)self->data;

    // checks time approximately once per second for limiting useage time of difftime
    if (!self->gameData->gossipBuff && gs_randomInt(-58, 1))
    {
        // If it has been at least 20 minutes and the clock is on 25-30 or 55-60 minutes, grant one 100% shake
        // prevents cheaters from constantly changing the system time to get buffs.

        // Get the current time
        struct timeval tv = {0};
        gettimeofday(&tv, NULL);

        time_t epochSec     = tv.tv_sec;
        struct tm* timeInfo = localtime(&epochSec);

        if ((int)difftime(epochSec, self->gameData->buffTimeStamp) > 1200
            && ((timeInfo->tm_min >= 25 && timeInfo->tm_min < 30) || (timeInfo->tm_min >= 55 && timeInfo->tm_min < 60)))
        {
            self->gameData->gossipBuff    = true;
            size_t buffTimeStampSize      = sizeof(self->gameData->buffTimeStamp);
            self->gameData->buffTimeStamp = epochSec;
            writeNvsBlob("buffTimeStamp", &self->gameData->buffTimeStamp, buffTimeStampSize);
        }
    }

    int w               = 128;
    int h               = 128;
    int halfW           = w >> 1;
    int halfH           = h >> 1;
    uint64_t clock      = self->gameData->clock;
    int16_t clockAngle1 = (clock * 114591U / 100000U) % 360;
    int16_t clockAngle2 = (clock * 57295U / 100000U) % 360;
    int16_t clockAngle3 = (clock * 85943U / 100000U) % 360;
    int16_t clockAngle4 = (clock * 20053U / 100000U) % 360;

    // Get a pointer to the framebuffer for fast pixel setting
    paletteColor_t* fb = &getPxTftFramebuffer()[TFT_WIDTH * 3 + 76];

    // we can skip the bottom 5 pixels which would be behind the globe holder
    for (int y = 0, bar = -halfH; y < 123; y++, bar++)
    {
        for (int x = 0, foo = -halfW; x < w; x++, foo++)
        {
            // don't draw outside the crystal ball (circle check)
            if (sqMagVec2d(subVec2d((vec_t){x, y}, (vec_t){64, 64})) > 4090)
            {
                fb++;
                continue;
            }

            // https://lodev.org/cgtutor/plasma.html
            int32_t color = getSin1024((int16_t)((((x * 358) >> 7) + clockAngle1) % 360));
            color += getSin1024((int16_t)((((y * 179) >> 7) + clockAngle2) % 360));
            uint32_t radiusSquared = (uint32_t)(foo * foo + bar * bar);
            int16_t centerRadiusAngle
                = (int16_t)((((int32_t)integerSquareRoot(radiusSquared) * 764) >> cbData->radiusShift) + clockAngle3)
                  % 360;
            color += radiusSquared << 1;
            radiusSquared = (uint32_t)(x * x + y * y);
            int16_t originRadiusAngle
                = (int16_t)((((int32_t)integerSquareRoot(radiusSquared) * 764) >> 7) + clockAngle4) % 360;
            color += getSin1024(centerRadiusAngle) + getSin1024(originRadiusAngle);

            // We've added four sine waves, so -4 thru 4 must become 0 thru 216 (number of colors)
            color = ((color + 4096) * cbData->colorScaling) >> 12;
            if (color > cTransparent)
            {
                color = cTransparent;
            }
            *(fb++) = (paletteColor_t)color;
        }
        fb += 152; // TFT_WIDTH - w
    }

    drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[0], 7, 122);
    drawWsg(&self->gameData->assets[self->assetIndex].frames[0], 140, 122, true, false, 0);
    drawWsg(&self->gameData->assets[self->assetIndex].frames[1], 76, 3, false, false, 0);

    if (self->gameData->attendeesMisery >= 0)
    {
        if (self->gameData->gossipBuff)
        {
            if (cbData->colorScaling < cTransparent)
            {
                int denominator = GOSSIP_COUNT - 1;
                float numerator
                    = (float)(denominator - trophyGetSavedValue(&(*self->gameData->trophyData)[THE_PROPHECY_TROPH]));
                cbData->colorScaling = (int)(cTransparent * numerator / denominator);
                cbData->colorScaling += cbData->buff;
                cbData->buff         = CLAMP(cbData->buff, 0, cTransparent);
                cbData->colorScaling = CLAMP(cbData->colorScaling, 0, cTransparent);
                if (gs_randomInt(-58, 1))
                {
                    cbData->buff++;
                }
                sprintf(cbData->dynamicText, "%.1f%%\n", cbData->colorScaling * (float)100 / cTransparent);
            }
        }
        else
        {
            cbData->buff = 0;
        }
        int16_t xOff = 10;
        int16_t yOff = 50;
        drawTextWordWrapCentered(&self->gameData->font_big, c555, cbData->dynamicText, &xOff, &yOff, 270, yOff + 80);
        xOff = 10;
        yOff = 50;
        drawTextWordWrapCentered(&self->gameData->font_big_outline, c532, cbData->dynamicText, &xOff, &yOff, 270,
                                 yOff + 80);
        xOff = 10;
        yOff = 204;
        drawTextWordWrapCentered(&self->gameData->font_gossip, c543,
                                 self->gameData->gossipBuff ? "Your next shake is guaranteed to roll new gossip."
                                                            : "chance to hear new gossip",
                                 &xOff, &yOff, 270, TFT_HEIGHT + 1);
    }
    else
    {
        int16_t xOff = 10;
        int16_t yOff = 204;
        drawTextWordWrapCentered(&self->gameData->font_gossip, c543, cbData->dynamicText, &xOff, &yOff, 270,
                                 TFT_HEIGHT + 1);
    }
}

void gs_switchMoonSubmode(gs_entity_t* self)
{
    self->gameData->newSubmode = GS_MOON_SUBMODE;
}

void gs_updateWind(gs_entity_t* self)
{
    gs_wind_t* wData = (gs_wind_t*)self->data;
    self->pos.x += 3000 * self->gameData->elapsedUs >> 20;
    self->pos.y += wData->yvel * self->gameData->elapsedUs >> 20;
    if (self->pos.x > self->gameData->entityManager.camera.pos.x + (300 << DECIMAL_BITS))
    {
        self->pos.x = self->gameData->entityManager.camera.pos.x - (280 << DECIMAL_BITS);
        self->pos.y = self->gameData->entityManager.camera.pos.y
                      + gs_randomInt(0, 200 << DECIMAL_BITS) * (gs_randomInt(0, 1) == 0 ? 1 : -1);
        wData->yvel = gs_randomInt(-3000, 3000);
    }
    node_t* cur = self->gameData->entityManager.entities->first;
    while (cur)
    {
        gs_entity_t* grass = (gs_entity_t*)cur->val;
        if (grass->assetIndex >= GS_GRASS_A_ASSET && grass->assetIndex <= GS_GRASS_C_ASSET)
        {
            int32_t sqDist = sqMagVec2d(subVec2d(grass->pos, self->pos));
            if (sqDist < 6553600)
            {
                //-nan is outside the range of representable values of type 'int'
                grass->gameFramesPerAnimationFrame = CLAMP((((int)sqrt((double)sqDist)) >> 6), 5, 255);
                grass->paused                      = false;
            }
            else
            {
                // grass->gameFramesPerAnimationFrame = gs_randomInt(240,255);
                // grass->animationTimer = gs_randomInt(0,255);
                grass->paused = true;
            }
        }
        cur = cur->next;
    }
}

void gs_drawWindDebug(gs_entity_t* self)
{
    int32_t x = ((self->pos.x - self->gameData->entityManager.camera.pos.x) >> DECIMAL_BITS) + (TFT_WIDTH >> 1);
    int32_t y = ((self->pos.y - self->gameData->entityManager.camera.pos.y) >> DECIMAL_BITS) + (TFT_HEIGHT >> 1);
    drawCircle(x, y, 160, c500);
}

void gs_spawnOneGrass(gs_entity_t* self)
{
    vec_t screenPos = (vec_t){gs_randomInt(-140, 140), 0};
    int16_t sine    = getSin1024((screenPos.x + 270) % 359);
    screenPos.y     = gs_randomInt(85 + sine / 130, 120);
    gs_entity_t* grass;
    if (screenPos.y > 104)
    {
        grass = gs_createEntity(
            &self->gameData->entityManager, 4, GS_LOOPING_ANIMATION, false, GS_GRASS_A_ASSET + gs_randomInt(0, 2),
            gs_randomInt(240, 255),
            addVec2d(self->gameData->entityManager.camera.pos, (vec_t){screenPos.x * 16, screenPos.y * 16}),
            self->gameData);
    }
    else
    {
        node_t* gossipStoneNode
            = gs_findLastNodeOfType(self->gameData->entityManager.gossipStone, GS_GOSSIP_STONE_DATA);
        grass = gs_createEntityBefore(
            gossipStoneNode, &self->gameData->entityManager, 4, GS_LOOPING_ANIMATION, false,
            GS_GRASS_A_ASSET + gs_randomInt(0, 2), gs_randomInt(240, 255),
            addVec2d(self->gameData->entityManager.camera.pos, (vec_t){screenPos.x * 16, screenPos.y * 16}),
            self->gameData);
    }
    grass->drawFunction          = gs_drawGrass;
    grass->currentAnimationFrame = gs_randomInt(0, 3);
    grass->animationTimer        = gs_randomInt(0, 255);
}

void gs_drawScorePage(gs_entity_t* self)
{
    if (self->gameData->submode == GS_ATTENDEE_MISERY_SUBMODE)
    {
        gs_drawAttendeeMiseryScoreTable("Attendees' Misery", self->gameData->attendeeMiseryHighScores,
                                        self->gameData->attendeeMiseryHighScoreImages, false);
    }
    else
    {
        gs_drawAttendeeMiseryScoreTable("Enlightened Attendees", self->gameData->enlightenedAttendeesHighScores,
                                        self->gameData->enlightenedAttendeesHighScoreImages, true);
    }
}

static void gs_drawAttendeeMiseryScoreTable(const char* title, const gs_attendeeMiseryScore_t scores[], wsg_t images[],
                                            bool negative)
{
    drawShinyText(getSysFont(), c143, c254, c355, title, (TFT_WIDTH - textWidth(getSysFont(), title)) / 2, 5);

    int16_t yOff            = 27;
    paletteColor_t colors[] = {c555, c455, c355, c354, c254, c244, c243, c143, c043, c042};
    for (int i = 0; i < GS_ATTENDEE_MISERY_HIGH_SCORE_COUNT; i++)
    {
        int32_t score = scores[i].score;
        if ((negative && score >= 0) || (!negative && score <= 0))
        {
            continue;
        }

        // names flicker to different names if user isn't false.
        nameData_t name = {.user = false};
        setUsernameFrom32(&name, scores[i].packedName);
        if (yOff < TFT_HEIGHT)
        {
            if (images[i].w == 0)
            {
                fairy_t fairy = scores[i].fairy;
                fcGenerateFairyImage(&fairy, &images[i]);
            }
            drawWsgSimple(&images[i], -4, yOff - 16);
        }
        char scoreBuffer[16];
        snprintf(scoreBuffer, sizeof(scoreBuffer), "%" PRId32, score);
        int colIdx = i;
        colIdx     = CLAMP(colIdx, 0, 9);
        drawTextEllipsize(getSysFont(), colors[colIdx], name.nameBuffer, 37, yOff,
                          TFT_WIDTH - textWidth(getSysFont(), scoreBuffer) - 55, false);
        int16_t scoreWidth = textWidth(getSysFont(), scoreBuffer);
        drawText(getSysFont(), c355, scoreBuffer, TFT_WIDTH - scoreWidth - 18, yOff);
        yOff += getSysFont()->height + 15;
    }
}

void gs_drawShield(gs_entity_t* self)
{
    if (((gs_gossipStone_t*)self->gameData->entityManager.gossipStone->data)->shieldHealth < 1)
    {
        return;
    }
    gs_drawAssetZoomable(self);
}

void gs_drawRunes(gs_entity_t* self)
{
    gs_runes_t* rData = (gs_runes_t*)self->data;
    int x             = (TFT_WIDTH >> 2) - self->gameData->assets[self->assetIndex].originX;
    int y             = TFT_HEIGHT - (TFT_HEIGHT >> 2) - self->gameData->assets[self->assetIndex].originY;
    drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[rData->runeA], x, y);
    x = TFT_WIDTH - (TFT_WIDTH >> 2) - self->gameData->assets[self->assetIndex].originX;
    drawWsgSimple(&self->gameData->assets[self->assetIndex].frames[rData->runeB], x, y);
}