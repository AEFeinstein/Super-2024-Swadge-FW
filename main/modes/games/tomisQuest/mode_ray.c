//==============================================================================
// Includes
//==============================================================================

#include <esp_heap_caps.h>
#include "mainMenu.h"
#include "mode_ray.h"
#include "ray_map.h"
#include "ray_object.h"
#include "ray_tex_manager.h"
#include "ray_player.h"
#include "ray_dialog.h"
#include "ray_pause.h"
#include "ray_script.h"
#include "ray_warp_screen.h"
#include "ray_death_screen.h"
#include "ray_credits.h"
#include "ray_instrument.h"
#include "2d_renderer.h"
#include "ray_shop_dialog.h"
#include "ray_turntable.h"
#include "ray_cutscene.h"
#include "ray_splash_screen.h"
#include "ray_leds.h"

//==============================================================================
// Function Prototypes
//==============================================================================

static void rayEnterMode(void);
static void rayExitMode(void);
static void rayMainLoop(int64_t elapsedUs);
static void rayBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static bool rayMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu);
static void rayInitMenu(void);
static void rayInstrumentDacCallback(int16_t* samples, int16_t len);

//==============================================================================
// Const Variables
//==============================================================================

const char rayName[]       = "Tomi's Quest";
const char rayPlayStr[]    = "Play";
const char rayResetStr[]   = "Reset Data";
const char rayConfirmStr[] = "Really Reset Data";
const char rayCreditsStr[] = "Credits";
const char rayExitStr[]    = "Exit";

/// @brief The NVS key to save and load player data
const char RAY_NVS_KEY[] = "ray";

/**
 * @brief Metadata for each map including name, BGM, and NVS key for visited tiles
 *
 * Map IDs for quick reference:
 * 0  Tomi's House
 * 1  Fairy Glen
 * 2  Secluded Woods
 * 3  The Clearing
 * 4  The Great DeJay Tree
 * 5  Gaylordia Field
 * 6  Dungeon 1
 * 7  Dungeon 2
 * 8  Dungeon 3
 * 9  Dungeon 4
 * 10 Town Square
 * 11 Fredward's Item Shop
 * 12 Mayor's House
 * 13 Shrine of the Great Fairies
 */
const rayMapMetadata_t mapMetadata[] = {
    {
        .name       = "Tomi's House",
        .visitedKey = "tqvth",
        .style      = MS_FOREST,
        .bgmFile    = TQM_OVERTURE_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = TOMIS_HOUSE_RMH,
    },
    {
        .name       = "Fairy Glen",
        .visitedKey = "tqvfg",
        .style      = MS_FOREST,
        .bgmFile    = TQM_FAIRY_GLEN_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = FAIRY_GLEN_RMH,
    },
    {
        .name       = "Secluded Woods",
        .visitedKey = "tqvsw",
        .style      = MS_FOREST,
        .bgmFile    = TQM_SECLUDED_FOREST_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = SECLUDED_WOODS_RMH,
    },
    {
        .name       = "The Clearing",
        .visitedKey = "tqvtc",
        .style      = MS_FOREST,
        .bgmFile    = TQM_SECLUDED_FOREST_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = THE_CLEARING_RMH,
    },
    {
        .name       = "The Great DeJay Tree",
        .visitedKey = "tqvdj",
        .style      = MS_FOREST,
        .bgmFile    = TQM_GREAT_DEJAY_TREE_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = THE_GREAT_DEJAY_TREE_RMH,
    },
    {
        .name       = "Gaylordia Field",
        .visitedKey = "tqvgf",
        .style      = MS_FIELD,
        .bgmFile    = TQM_ADVENTURE_AWAITS_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = GAYLORDIA_FIELD_RMH,
    },
    {
        .name       = "Dungeon 1",
        .visitedKey = "tqvd1",
        .style      = MS_DUNGEON,
        .bgmFile    = TQM_DUNGEON_INTRO_MID,
        .bgmFile2   = TQM_DUNGEON_LOOP_1_MID,
        .mapFile    = DUNGEON_1_RMH,
    },
    {
        .name       = "Dungeon 2",
        .visitedKey = "tqvd2",
        .style      = MS_DUNGEON,
        .bgmFile    = TQM_DUNGEON_INTRO_MID,
        .bgmFile2   = TQM_DUNGEON_LOOP_2_MID,
        .mapFile    = DUNGEON_2_RMH,
    },
    {
        .name       = "Dungeon 3",
        .visitedKey = "tqvd3",
        .style      = MS_DUNGEON,
        .bgmFile    = TQM_DUNGEON_INTRO_MID,
        .bgmFile2   = TQM_DUNGEON_LOOP_3_MID,
        .mapFile    = DUNGEON_3_RMH,
    },
    {
        .name       = "Dungeon 4",
        .visitedKey = "tqvd4",
        .style      = MS_DUNGEON,
        .bgmFile    = TQM_DUNGEON_INTRO_MID,
        .bgmFile2   = TQM_CRYPT_MID,
        .mapFile    = DUNGEON_4_RMH,
    },
    {
        .name       = "Town Square",
        .visitedKey = "tqvts",
        .style      = MS_TOWN,
        .bgmFile    = TQM_GAYLORDIA_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = TOWN_SQUARE_RMH,
    },
    {
        .name       = "Fredward's Item Shop",
        .visitedKey = "tqvis",
        .style      = MS_BUILDING,
        .bgmFile    = TQM_FREDWARD_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = FREDWARDS_ITEM_SHOP_RMH,
    },
    {
        .name       = "Mayor's House",
        .visitedKey = "tqvmh",
        .style      = MS_BUILDING,
        .bgmFile    = TQM_MAYORS_HOUSE_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = MAYORS_HOUSE_RMH,
    },
    {
        .name       = "Shrine of the Great Fairies",
        .visitedKey = "tqvsg",
        .style      = MS_DUNGEON,
        .bgmFile    = TQM_HANK_WADDLEDORF_MID,
        .bgmFile2   = CNFS_NUM_FILES,
        .mapFile    = SHRINE_OF_THE_GREAT_FAIRIES_RMH,
    },
};

const char TOMIS_QUEST_FINISHED[] = "tq_finished";

// Modify the following with your trophies
const trophyData_t tqTrophies[] = {
    {
        .title       = "You've Made Your Point",
        .description = "Show the Great DeJay Tree you're serious",
        .image       = SILVER_TROPHY_WSG,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_MEDIUM,
        .maxVal      = 1,
    },
    {
        .title       = "Bad Influence",
        .description = "He's just gonna buy synths, isn't he",
        .image       = GOLD_TROPHY_WSG,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_HARD,
        .maxVal      = 1,
    },
    {
        .title       = "You did it!",
        .description = "Complete the Great Fairy Trials",
        .image       = WINGED_TROPHY_WSG,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EXTREME,
        .maxVal      = 1,
    },
    {
        .title       = "High Quality Rips",
        .description = "SilvaGunner, is that you?",
        .image       = BRONZE_TROPHY_WSG,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
    {
        .title       = "17 USC 107",
        .description = "Philodendron & Pothos too!",
        .image       = BRONZE_TROPHY_WSG,
        .type        = TROPHY_TYPE_TRIGGER,
        .difficulty  = TROPHY_DIFF_EASY,
        .maxVal      = 1,
    },
};

// Individual mode settings
const trophySettings_t tqTrophySettings = {
    .drawFromBottom   = false,
    .staticDurationUs = DRAW_STATIC_US * 6,
    .slideDurationUs  = DRAW_SLIDE_US,
    .namespaceKey     = rayName,
};

// This is passed to the swadgeMode_t
const trophyDataList_t tqTrophyData = {
    .settings = &tqTrophySettings,
    .list     = tqTrophies,
    .length   = ARRAY_SIZE(tqTrophies),
};

//==============================================================================
// Variables
//==============================================================================

swadgeMode_t rayMode = {
    .modeName                 = rayName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = true, // Not actually doing anything, just don't init USB
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = rayEnterMode,
    .fnExitMode               = rayExitMode,
    .fnMainLoop               = rayMainLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = rayBackgroundDrawCallback,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
    .fnDacCb                  = NULL,
    .fnAddToSwadgePassPacket  = NULL,
    .trophyData               = &tqTrophyData,
};

ray_t* ray;

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Enter the Ray mode and initialize everything
 */
static void rayEnterMode(void)
{
    // Allocate memory
    ray = heap_caps_calloc(1, sizeof(ray_t), MALLOC_CAP_8BIT);

    // Initialize the menu
    rayInitMenu();

    // Initialize texture manager and environment textures
    loadEnvTextures(ray);

    // Use general MIDI
    midiGmOn(globalMidiPlayerGet(MIDI_BGM));
    midiGmOn(globalMidiPlayerGet(MIDI_SFX));

    // Set BGM to loop
    globalMidiPlayerGet(MIDI_BGM)->loop = true;

    // Load SFX
    loadMidiFile(TQM_DOOR_OPEN_MID, &ray->sfx_door_open, false);
    loadMidiFile(R_E_DAMAGE_MID, &ray->sfx_e_damage, false);
    loadMidiFile(R_E_DEAD_MID, &ray->sfx_e_dead, false);
    loadMidiFile(R_P_DAMAGE_MID, &ray->sfx_p_damage, false);
    loadMidiFile(R_P_ICE_MID, &ray->sfx_p_arrow, false);
    loadMidiFile(R_P_MISSILE_MID, &ray->sfx_p_bomb, false);
    loadMidiFile(R_P_XRAY_MID, &ray->sfx_p_boomerang, false);
    loadMidiFile(TQM_TREASURE_GET_MID, &ray->sfx_item_get, false);
    loadMidiFile(R_GAME_OVER_MID, &ray->sfx_game_over, false);
    loadMidiFile(TQM_STUPEE_GET_MID, &ray->sfx_stupee, false);
    loadMidiFile(TQM_HEART_GET_MID, &ray->sfx_heart, false);
    loadMidiFile(TQM_GEM_HIT_MID, &ray->sfx_gem_hit, false);
    // R_E_BLOCK_MID
    // R_E_FREEZE_MID
    // R_HEALTH_MID
    // R_ITEM_GET_MID
    // R_LAVA_DMG_MID
    // R_P_CHARGE_MID
    // R_P_CHARGE_START_MID
    // R_P_SHOOT_MID
    // R_WARP_MID

    // Load Tomi's Songs
    loadMidiFile(TQM_DORIAS_LULLABY_FIRST_MID, &ray->song_lullaby_first, false);
    loadMidiFile(TQM_DORIAS_LULLABY_SHORT_MID, &ray->song_lullaby_short, false);
    loadMidiFile(TQM_DORIAS_LULLABY_REPRISE_MID, &ray->song_lullaby_reprise, false);
    loadMidiFile(TQM_SAINTS_MID, &ray->song_saints, false);
    loadMidiFile(TQM_34518_MID, &ray->song_34518, false);
    loadMidiFile(TQM_FLINTSTONES_MID, &ray->song_flintstones, false);
    loadMidiFile(TQM_HOT_CROSS_BUNS_MID, &ray->song_hot_cross_buns, false);
    loadMidiFile(TQM_RING_AROUND_THE_ROSIE_MID, &ray->song_ring_around_the_rosie, false);
    loadMidiFile(TQM_SHAVE_AND_A_HAIRCUT_MID, &ray->song_shave_and_a_haircut, false);
    loadMidiFile(TQM_ZELDAS_LULLABY_MID, &ray->song_zeldas_lullaby, false);

    // Load BGM
    loadMidiFile(TQM_ADVENTURE_AWAITS_MID, &ray->bgm_adventure_awaits, false);
    loadMidiFile(TQM_COMBAT_MID, &ray->bgm_combat, false);
    loadMidiFile(TQM_CRYPT_MID, &ray->bgm_crypt, false);
    loadMidiFile(TQM_DORIAS_THEME_MID, &ray->bgm_dorias_theme, false);
    loadMidiFile(TQM_DREAM_1_MID, &ray->bgm_dream_1, false);
    loadMidiFile(TQM_DREAM_2_MID, &ray->bgm_dream_2, false);
    loadMidiFile(TQM_DREAM_3_MID, &ray->bgm_dream_3, false);
    loadMidiFile(TQM_DREAM_DENIED_MID, &ray->bgm_dream_denied, false);
    loadMidiFile(TQM_DUNGEON_CLEAR_MID, &ray->bgm_dungeon_clear, false);
    loadMidiFile(TQM_DUNGEON_INTRO_MID, &ray->bgm_dungeon_intro, false);
    loadMidiFile(TQM_DUNGEON_LOOP_1_MID, &ray->bgm_dungeon_loop_1, false);
    loadMidiFile(TQM_DUNGEON_LOOP_2_MID, &ray->bgm_dungeon_loop_2, false);
    loadMidiFile(TQM_DUNGEON_LOOP_3_MID, &ray->bgm_dungeon_loop_3, false);
    loadMidiFile(TQM_FAIRY_GLEN_MID, &ray->bgm_fairy_glen, false);
    loadMidiFile(TQM_FREDWARD_MID, &ray->bgm_fredward, false);
    loadMidiFile(TQM_GAYLORDIA_MID, &ray->bgm_gaylordia, false);
    loadMidiFile(TQM_GREAT_DEJAY_TREE_MID, &ray->bgm_great_dejay_tree, false);
    loadMidiFile(TQM_GREAT_FAIRIES_MID, &ray->bgm_great_fairies, false);
    loadMidiFile(TQM_HANK_WADDLEDORF_MID, &ray->bgm_hank_waddledorf, false);
    loadMidiFile(TQM_HYUT_ENCOUNTER_MID, &ray->bgm_hyut_encounter, false);
    loadMidiFile(TQM_LOOT_MID, &ray->bgm_loot, false);
    loadMidiFile(TQM_MAYORS_HOUSE_MID, &ray->bgm_mayors_house, false);
    loadMidiFile(TQM_OVERTURE_MID, &ray->bgm_overture, false);
    loadMidiFile(TQM_SECLUDED_FOREST_MID, &ray->bgm_secluded_forest, false);

    loadFont(RODIN_EB_FONT, &ray->rodin, true);

    // Set the menu as the screen
    rayShowSplashScreen(ray, TQ_HEADPHONE_NOTICE_WSG);

    // Start a blink for dialog and pause and such
    ray->blinkTimer = BLINK_US;

    // Initialize instrument oscillators
    swSynthInitOscillator(&ray->lOsc, SHAPE_SQUARE, 440, 0);
    swSynthInitOscillator(&ray->rOsc, SHAPE_SQUARE, 440, 0);
    ray->oscillators[0] = &ray->lOsc;
    ray->oscillators[1] = &ray->rOsc;

    // Turn off LEDs
    led_t leds[CONFIG_NUM_LEDS] = {0};
    setLeds(leds, CONFIG_NUM_LEDS);

    // Set frame rate to 50 FPS
    setFrameRateUs(1000000 / 50);

    // Check if a custom level should be loaded from NVS (a local file)
    size_t fLen = 0;
    if (cnfsGetFile(CNFS_NUM_FILES, &fLen) && fLen > 0)
    {
        // Immediately start the game if a custom level is provided
        rayStartGame();
    }
}

/**
 * @brief Exit the ray mode and free all allocated memory
 */
static void rayExitMode(void)
{
    // Free menu
    deinitMenu(ray->menu);
    deinitMenuZorldoRenderer(ray->renderer);

    // Free map, scripts, enemies, scenery, bullets, etc.
    rayFreeCurrentState(ray);

    // Free the textures
    freeAllTex(ray);

    // Free SFX
    unloadMidiFile(&ray->sfx_door_open);
    unloadMidiFile(&ray->sfx_e_damage);
    unloadMidiFile(&ray->sfx_e_dead);
    unloadMidiFile(&ray->sfx_p_damage);
    unloadMidiFile(&ray->sfx_p_arrow);
    unloadMidiFile(&ray->sfx_p_bomb);
    unloadMidiFile(&ray->sfx_p_boomerang);
    unloadMidiFile(&ray->sfx_item_get);
    unloadMidiFile(&ray->sfx_game_over);
    unloadMidiFile(&ray->sfx_stupee);
    unloadMidiFile(&ray->sfx_heart);
    unloadMidiFile(&ray->sfx_gem_hit);

    unloadMidiFile(&ray->song_lullaby_first);
    unloadMidiFile(&ray->song_lullaby_short);
    unloadMidiFile(&ray->song_lullaby_reprise);
    unloadMidiFile(&ray->song_saints);
    unloadMidiFile(&ray->song_34518);
    unloadMidiFile(&ray->song_flintstones);
    unloadMidiFile(&ray->song_hot_cross_buns);
    unloadMidiFile(&ray->song_ring_around_the_rosie);
    unloadMidiFile(&ray->song_shave_and_a_haircut);
    unloadMidiFile(&ray->song_zeldas_lullaby);

    unloadMidiFile(&ray->bgm_adventure_awaits);
    unloadMidiFile(&ray->bgm_combat);
    unloadMidiFile(&ray->bgm_crypt);
    unloadMidiFile(&ray->bgm_dorias_theme);
    unloadMidiFile(&ray->bgm_dream_1);
    unloadMidiFile(&ray->bgm_dream_2);
    unloadMidiFile(&ray->bgm_dream_3);
    unloadMidiFile(&ray->bgm_dream_denied);
    unloadMidiFile(&ray->bgm_dungeon_clear);
    unloadMidiFile(&ray->bgm_dungeon_intro);
    unloadMidiFile(&ray->bgm_dungeon_loop_1);
    unloadMidiFile(&ray->bgm_dungeon_loop_2);
    unloadMidiFile(&ray->bgm_dungeon_loop_3);
    unloadMidiFile(&ray->bgm_fairy_glen);
    unloadMidiFile(&ray->bgm_fredward);
    unloadMidiFile(&ray->bgm_gaylordia);
    unloadMidiFile(&ray->bgm_great_dejay_tree);
    unloadMidiFile(&ray->bgm_great_fairies);
    unloadMidiFile(&ray->bgm_hank_waddledorf);
    unloadMidiFile(&ray->bgm_hyut_encounter);
    unloadMidiFile(&ray->bgm_loot);
    unloadMidiFile(&ray->bgm_mayors_house);
    unloadMidiFile(&ray->bgm_overture);
    unloadMidiFile(&ray->bgm_secluded_forest);

    freeFont(&ray->rodin);

    // Free the game state
    heap_caps_free(ray);
}

/**
 * @brief Free allocated memory for the current state, but not assets like textures, fonts, or songs
 *
 * @param cRay The entire game state
 */
void rayFreeCurrentState(ray_t* cRay)
{
    // Zero and NULL the door timer
    ray->doorTimer = 0;

    // Dialog variables
    ray->dialogText     = NULL;
    ray->nextDialogText = NULL;
    ray->dialogPortrait = NULL;

    ray->btnLockoutUs = 0;

    // Pause menu variables
    ray->blinkTimer = 0;
    ray->blink      = false;

    // Script variables
    ray->scriptTimer       = 0;
    ray->secondsSinceStart = 0;
    ray->forceExecute      = false;
    ray->spawnToExecute    = NULL;

    // Instrument Variables
    ray->instrumentTutorial         = false;
    ray->instrumentTutorialAutoPlay = false;
    ray->instrumentAutoPlayTimer    = 0;
    ray->instrumentAutoPlayIdx      = 0;
    memset(&ray->is, 0, sizeof(ray->is));
    ray->is.lTouchZone         = -1;
    ray->is.rTouchZone         = -1;
    ray->instrumentSongPlaying = false;

    // Shop variables
    if (ray->shopDialog)
    {
        deinitDialogBox(ray->shopDialog);
        ray->shopDialog = NULL;
    }
    ray->shopCost = 0;
    ray->shopObj  = EMPTY;
    if (ray->shopDescription)
    {
        heap_caps_free(ray->shopDescription);
        ray->shopDescription = NULL;
    }

    // Death text
    ray->deathText = NULL;

    // Cutscene
    if (ray->cutscene)
    {
        deinitCutscene(ray->cutscene);
        ray->cutscene = NULL;
    }
    ray->cutsceneBtnState = 0;
    ray->cutsceneDone     = false;

    // Turntable
    memset(&ray->ts, 0, sizeof(ray->ts));

    // Splash Screen
    ray->splashScreenTimer = 0;
    freeWsg(&ray->splashScreen);

    // Warp variables
    ray->warpTimerUs = 0;

    // Credits variable
    ray->shouldShowCredits = false;

    // Set invalid IDs for all bullets
    memset(&ray->bullets, 0, sizeof(ray->bullets));
    for (uint16_t objIdx = 0; objIdx < MAX_RAY_BULLETS; objIdx++)
    {
        ray->bullets[objIdx].c.id = -1;
    }

    // Empty all lists
    rayEmptyLists(cRay, true);

    // Free the scripts
    freeScripts(cRay);
    // Free the map
    freeRayMap(&cRay->map);
}

/**
 * @brief Remove all entries marked for removal from lists
 *
 * @param force true to remove entries not marked for removal as well
 */
void rayEmptyLists(ray_t* cRay, bool force)
{
    // Remove enemies
    {
        node_t* eNode = cRay->enemies.first;
        while (eNode)
        {
            // Save the next node first, in case of deletion
            node_t* nextNode = eNode->next;

            // Get the value from the node and check for deletion
            rayEnemy_t* e = eNode->val;
            if (force || e->c.shouldDelete)
            {
                // Remove node from the list
                removeEntry(&cRay->enemies, eNode);
                // Free memory
                if (e->state)
                {
                    heap_caps_free(e->state);
                }
                heap_caps_free(e);
            }
            // Iterate
            eNode = nextNode;
        }
    }

    // Remove items
    {
        node_t* iNode = cRay->items.first;
        while (iNode)
        {
            // Save the next node first, in case of deletion
            node_t* nextNode = iNode->next;

            // Get the value from the node and check for deletion
            rayObjCommon_t* i = iNode->val;
            if (force || i->shouldDelete)
            {
                // Remove node from the list
                removeEntry(&cRay->items, iNode);
                // Free memory
                heap_caps_free(i);
            }
            // Iterate
            iNode = nextNode;
        }
    }

    // Remove Scenery
    {
        node_t* cNode = cRay->scenery.first;
        while (cNode)
        {
            // Save the next node first, in case of deletion
            node_t* nextNode = cNode->next;

            // Get the value from the node and check for deletion
            rayObjCommon_t* c = cNode->val;
            if (force || c->shouldDelete)
            {
                // Remove node from the list
                removeEntry(&cRay->scenery, cNode);
                // Free memory
                heap_caps_free(c);
            }
            // Iterate
            cNode = nextNode;
        }
    }
}

/**
 * @brief This function is called from the main loop. It does everything
 *
 * @param elapsedUs The time elapsed since the last time this function was called.
 */
static void rayMainLoop(int64_t elapsedUs)
{
    // Run a button lockout, regardless of mode
    if (0 < ray->btnLockoutUs)
    {
        ray->btnLockoutUs -= elapsedUs;
        if (0 >= ray->btnLockoutUs)
        {
            ray->btnLockoutUs = 0;
            // Restart blinks when the lockout ends
            ray->blink      = true;
            ray->blinkTimer = BLINK_US;
        }
    }

    // Run a timer to blink things
    ray->blinkTimer -= elapsedUs;
    while (0 >= ray->blinkTimer)
    {
        ray->blink = !ray->blink;
        ray->blinkTimer += BLINK_US;
    }

    if (RAY_MENU != ray->screen)
    {
        // Animate LEDs regardless of screen
        rayAnimateLeds(ray, elapsedUs);
    }

    switch (ray->screen)
    {
        case RAY_MENU:
        {
            // Check buttons
            buttonEvt_t evt = {0};
            while (checkButtonQueueWrapper(&evt))
            {
                ray->menu = menuButton(ray->menu, evt);
                if (ray->wasReset)
                {
                    ray->wasReset = false;
                    // Return up one level
                    ray->menu = ray->menu->parentMenu;
                }
            }
            // Draw the menu
            drawMenuZorldo(ray->menu, ray->renderer, elapsedUs);
            break;
        }
        case RAY_GAME:
        {
            // Draw foreground first to line up with background
            drawForeground2d(ray);

            // If the camera is not scripted, follow the player
            if (false == ray->p.cameraScripted)
            {
                rayCenterCameraOnPlayer(ray);

                // If the current tile hasn't been visited in free-camera mode, mark the screen as visited
                // This handles the case where the player enters a new map
                if (NOT_VISITED == ray->map.visitedTiles[FROM_FX(ray->p.posY) * ray->map.w + FROM_FX(ray->p.posX)])
                {
                    markScreenVisited(ray);
                }
            }
            else
            {
                // Otherwise move the camera to the target
                update2dCamera(ray, elapsedUs);
            }

            // Only run this code when the camera is settled
            if (ray->camera.x == ray->p.cameraTarget.x && ray->camera.y == ray->p.cameraTarget.y)
            {
                // Check buttons for the player and save button state
                rayPlayerCheckButtons(ray, elapsedUs);

                // Check the touch strips and save touch state
                rayPlayerCheckTouch(ray, elapsedUs);

                // Move the player in the game
                rayPlayerMove(ray, elapsedUs);

                // Update timers for the player
                rayPlayerRunTimers(ray, elapsedUs);

                // Animate the player
                rayPlayerAnimate(ray, elapsedUs);

                // Move objects including enemies and bullets
                moveRayObjects(ray, elapsedUs);

                // Check for collisions between the moved player, enemies, and bullets
                checkRayCollisions(ray);

                // Check for time-based scripts
                checkScriptTime(ray, elapsedUs);

                // Clear lists which have nodes marked for deletion
                rayEmptyLists(ray, false);

                // If the player has died
                if (0 >= ray->p.health)
                {
                    // load the last save
                    rayStartGame();

                    // Show the death screen
                    rayShowDeathScreen(ray);
                }
                // If the warp timer is active
                else if (ray->warpTimerUs > 0)
                {
                    // Switch to showing the warp screen
                    raySwitchToScreen(RAY_WARP_SCREEN);
                }
                // Show credits if it's in the game state and it should
                // It may switch to the dialog state while credits are pending
                else if ((RAY_GAME == ray->screen) && (ray->shouldShowCredits))
                {
                    ray->shouldShowCredits = false;
                    rayShowCredits(ray);
                }
            }
            break;
        }
        case RAY_INSTRUMENT:
        {
            // Check buttons
            rayInstrumentCheckButtons(ray);
            // Draw game foreground
            drawForeground2d(ray);
            update2dCamera(ray, elapsedUs);
            // Draw instrument UI on top of that
            rayInstrumentRender(ray, elapsedUs);
            // Check for song effects
            checkSongEffect(ray);
            // Clear lists which have nodes marked for deletion
            rayEmptyLists(ray, false);
            break;
        }
        case RAY_TURNTABLE:
        {
            // Check buttons
            rayTurntableCheckButtons(ray);

            // Draw game foreground
            drawForeground2d(ray);
            update2dCamera(ray, elapsedUs);

            // Draw instrument UI on top of that
            rayTurntableRender(ray, elapsedUs);
            // Clear lists which have nodes marked for deletion
            rayEmptyLists(ray, false);
            break;
        }
        case RAY_SHOP_DIALOG:
        {
            // Draw game foreground
            drawForeground2d(ray);
            update2dCamera(ray, elapsedUs);
            // Render dialog on top of that
            rayShopDialogRender(ray, elapsedUs);
            // Check buttons
            rayShopDialogCheckButtons(ray);
            // Clear lists which have nodes marked for deletion
            rayEmptyLists(ray, false);
            break;
        }
        case RAY_DIALOG:
        {
            // Render first
            rayDialogRender(ray, elapsedUs);
            // Then check buttons
            rayDialogCheckButtons(ray);
            break;
        }
        case RAY_CUTSCENE:
        {
            // Check buttons first
            rayCutsceneCheckButtons(ray);

            // Draw normal foreground
            drawForeground2d(ray);
            update2dCamera(ray, elapsedUs);

            // Draw cutscene on opt
            rayCutsceneRender(ray, elapsedUs);
            // Clear lists which have nodes marked for deletion
            rayEmptyLists(ray, false);
            break;
        }
        case RAY_PAUSE:
        {
            // Render first
            rayPauseRender(ray, elapsedUs);
            // Then check buttons
            rayPauseCheckButtons(ray);
            break;
        }
        case RAY_WARP_SCREEN:
        {
            // Only render
            rayWarpScreenRender(ray, elapsedUs);
            break;
        }
        case RAY_DEATH_SCREEN:
        {
            rayDeathScreenRender(ray, elapsedUs);
            break;
        }
        case RAY_CREDITS:
        {
            rayCreditsRender(ray, elapsedUs);
            break;
        }
        case RAY_SPLASH_SCREEN:
        {
            raySplashScreenRender(ray, elapsedUs);
            break;
        }
    }
}

/**
 * @brief This function is called when the display driver wishes to update a section of the background
 * This is used to draw the first layer: the floor and ceiling
 *
 * @param x the x coordinate that should be updated
 * @param y the x coordinate that should be updated
 * @param w the width of the rectangle to be updated
 * @param h the height of the rectangle to be updated
 * @param up update number, ignored
 * @param numUp update number denominator, ignored
 */
static void rayBackgroundDrawCallback(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    switch (ray->screen)
    {
        case RAY_MENU:
        case RAY_DIALOG:
        case RAY_DEATH_SCREEN:
        case RAY_PAUSE:
        case RAY_CREDITS:
        case RAY_SPLASH_SCREEN:
        {
            // Do nothing
            break;
        }
        case RAY_SHOP_DIALOG:
        case RAY_INSTRUMENT:
        case RAY_GAME:
        case RAY_TURNTABLE:
        case RAY_CUTSCENE:
        {
            drawBackground2d(ray, y, y + h);
            break;
        }
        case RAY_WARP_SCREEN:
        {
            drawWarpBackground(x, y, w, h);
            break;
        }
    }
}

/**
 * @brief Handle menu callbacks
 *
 * @param label The menu option selected or scrolled to
 * @param selected if the menu option was selected
 * @param settingVal The setting value, if this is a setting
 */
static bool rayMenuCb(const char* label, bool selected, uint32_t settingVal, menu_t* menu)
{
    if (selected)
    {
        if (label == rayPlayStr)
        {
            rayStartGame();
        }
        else if (label == rayConfirmStr)
        {
            // Wipe NVM
            eraseNvsKey(RAY_NVS_KEY);
            for (int16_t kIdx = 0; kIdx < ARRAY_SIZE(mapMetadata); kIdx++)
            {
                eraseNvsKey(mapMetadata[kIdx].visitedKey);
            }
            // Return up one menu
            ray->wasReset = true;
        }
        else if (label == rayCreditsStr)
        {
            rayShowCredits(ray);
        }
        else if (label == rayExitStr)
        {
            switchToSwadgeMode(&mainMenuMode);
        }
    }
    return false;
}

/**
 * @brief Start the game from the menu
 */
void rayStartGame(void)
{
    // Stop the buzzer to not interfere with loading data
    globalMidiPlayerStop(false);

    // Clear all lists
    rayFreeCurrentState(ray);

    // Load player data from NVM
    bool initFromScratch      = initializePlayer(ray);
    vec_t loadedCameraTarget  = ray->p.cameraTarget;
    bool loadedCameraScripted = ray->p.cameraScripted;

    // Load the map and object data
    q24_8 pStartX = 0, pStartY = 0;
    loadRayMap(ray->p.mapId, ray, &pStartX, &pStartY, false);

    // If the player was initialized from scratch
    if (initFromScratch)
    {
        // Set the starting position from the map
        ray->p.posX = pStartX;
        ray->p.posY = pStartY;

        // Assuming the starting position is safe
        ray->ps.lastGoodCell.x = FROM_FX(ray->p.posX);
        ray->ps.lastGoodCell.y = FROM_FX(ray->p.posY);

        // Save the starting position
        raySaveGame(ray);
    }
    else
    {
        // Overwrite camera data set by map
        ray->camera           = loadedCameraTarget;
        ray->p.cameraTarget   = loadedCameraTarget;
        ray->p.cameraScripted = loadedCameraScripted;
    }

    // Set the initial screen
    raySwitchToScreen(RAY_GAME);

    // Check script from entering the initial cell
    checkScriptEnter(ray, FROM_FX(ray->p.posX), FROM_FX(ray->p.posY));
}

/**
 * @brief Switch to a new ray screen, initialize as necessary
 *
 * @param newScreen The new screen to switch to
 */
void raySwitchToScreen(rayScreen_t newScreen)
{
    // Set the new screen
    ray->screen = newScreen;

    // Assume MIDI output
    rayMode.fnDacCb = NULL;

    // Clear the cutscene, just in case
    // Don't clear during the instrument tutorial, which is in the middle of a cutscene
    if (RAY_CUTSCENE != newScreen && NULL != ray->cutscene && false == ray->instrumentTutorial)
    {
        deinitCutscene(ray->cutscene);
        ray->cutscene = NULL;
    }

    // Switch the player sprite back in case it was tweaked by RAY_INSTRUMENT singing
    if (ray->p.i.haveEwiOfTime)
    {
        ray->ps.isTomi = false;
        // Hyut sprite will be selected on next animation
    }
    else
    {
        ray->ps.isTomi = true;
        ray->ps.sprite = ray->ps.spritesTomi[0];
    }

    // Clear button state to not have lingering directional input
    ray->btnState         = 0;
    ray->ps.pbaDown       = false;
    ray->ps.pbaDownTimeUs = 0;

    // Initialize depending on the screen
    switch (newScreen)
    {
        case RAY_MENU:
        {
            globalMidiPlayerStop(false);
            // Reinit menu
            rayInitMenu();
            break;
        }
        case RAY_INSTRUMENT:
        {
            ray->is.lTouchZone     = -1;
            ray->is.rTouchZone     = -1;
            ray->is.notesActive    = 0;
            ray->is.noteHistory    = 0xFFFFFFFF;
            ray->is.lastPlayedSong = NULL;
            ray->is.reprisePlaying = false;
            globalMidiPlayerPauseAll();

            rayMode.fnDacCb = rayInstrumentDacCallback;

            // Switch player to Tomi
            ray->ps.isTomi = true;
            break;
        }
        case RAY_TURNTABLE:
        {
            // Clear turntable state
            memset(&ray->ts, 0, sizeof(ray->ts));
            rayTurntableInit(ray);
            break;
        }
        case RAY_WARP_SCREEN:
        {
            loadWsg(CLOCK_BG_WSG, &ray->warpBg, false);
            break;
        }
        case RAY_SPLASH_SCREEN:
        case RAY_GAME:
        case RAY_SHOP_DIALOG:
        case RAY_DIALOG:
        case RAY_PAUSE:
        case RAY_DEATH_SCREEN:
        case RAY_CREDITS:
        default:
        {
            break;
        }
    }
}

/**
 * @brief Initialize the main menu
 */
static void rayInitMenu(void)
{
    // Tear down old menu, if it exists
    if (NULL != ray->renderer)
    {
        deinitMenuZorldoRenderer(ray->renderer);
    }
    if (NULL != ray->menu)
    {
        deinitMenu(ray->menu);
    }

    // Initialize new one
    ray->menu = initMenu(rayName, rayMenuCb);
    addSingleItemToMenu(ray->menu, rayPlayStr);
    ray->menu = startSubMenu(ray->menu, rayResetStr);
    addSingleItemToMenu(ray->menu, rayConfirmStr);
    ray->menu = endSubMenu(ray->menu);
    addSingleItemToMenu(ray->menu, rayCreditsStr);
    addSingleItemToMenu(ray->menu, rayExitStr);

    // Initialize a renderer
    ray->renderer = initMenuZorldoRenderer(NULL, NULL);
}

/**
 * @brief A callback which requests DAC samples from the application
 *
 * @param samples A buffer to fill with 8 bit unsigned DAC samples
 * @param len The length of the buffer to fill
 */
static void rayInstrumentDacCallback(int16_t* samples, int16_t len)
{
    while (len--)
    {
        *samples++ = swSynthMixOscillators(ray->oscillators, ARRAY_SIZE(ray->oscillators));
    }
}

/**
 * @brief Get all of the game state. This can be called from within callbacks that can't take ray_t* as an argument
 *
 * @return The entire game state
 */
ray_t* getRayState(void)
{
    return ray;
}

/**
 * @brief Get metadata for a given map index
 *
 * @param idx The map index, see mapMetadata[]
 * @return A pointer to the map's metadata
 */
const rayMapMetadata_t* getRayMapMetadata(uint32_t idx)
{
    if (idx < ARRAY_SIZE(mapMetadata))
    {
        return &mapMetadata[idx];
    }
    return NULL;
}

/**
 * @brief Get the default floor tile for the current map style
 *
 * @return The default floor tile for the current map
 */
rayMapCellType_t rayGetDefaultFloor(void)
{
    switch (mapMetadata[ray->p.mapId].style)
    {
        case MS_DUNGEON:
        {
            return BG_FLOOR_DUNGEON;
        }
        default:
        {
            return BG_FLOOR_GRASS;
        }
    }
    return BG_FLOOR_GRASS;
}

/**
 * @brief Get the default floor tile for the current map style
 *
 * @return The default floor tile for the current map
 */
rayMapCellType_t rayGetDefaultDoor(void)
{
    switch (mapMetadata[ray->p.mapId].style)
    {
        case MS_DUNGEON:
        {
            return BG_DOOR_DUNGEON;
        }
        case MS_FOREST:
        {
            return BG_DOOR_TREES;
        }
        default:
        {
            return BG_DOOR_DUNGEON;
        }
    }
}

/**
 * @brief Get a pre-loaded MIDI file from the file IDX
 *
 * @param midiFile The file IDX
 * @return midiFile_t* The pre-loaded MIDI file
 */
midiFile_t* rayGetMidi(ray_t* cRay, cnfsFileIdx_t midiFile)
{
    switch (midiFile)
    {
        case TQM_DOOR_OPEN_MID:
        {
            return &cRay->sfx_door_open;
        }
        case R_E_DAMAGE_MID:
        {
            return &cRay->sfx_e_damage;
        }
        case R_E_DEAD_MID:
        {
            return &cRay->sfx_e_dead;
        }
        case R_P_DAMAGE_MID:
        {
            return &cRay->sfx_p_damage;
        }
        case R_P_ICE_MID:
        {
            return &cRay->sfx_p_arrow;
        }
        case R_P_MISSILE_MID:
        {
            return &cRay->sfx_p_bomb;
        }
        case R_P_XRAY_MID:
        {
            return &cRay->sfx_p_boomerang;
        }
        case TQM_TREASURE_GET_MID:
        {
            return &cRay->sfx_item_get;
        }
        case R_GAME_OVER_MID:
        {
            return &cRay->sfx_game_over;
        }
        case TQM_STUPEE_GET_MID:
        {
            return &cRay->sfx_stupee;
        }
        case TQM_HEART_GET_MID:
        {
            return &cRay->sfx_heart;
        }
        case TQM_GEM_HIT_MID:
        {
            return &cRay->sfx_gem_hit;
        }
        case TQM_DORIAS_LULLABY_FIRST_MID:
        {
            return &cRay->song_lullaby_first;
        }
        case TQM_DORIAS_LULLABY_SHORT_MID:
        {
            return &cRay->song_lullaby_short;
        }
        case TQM_DORIAS_LULLABY_REPRISE_MID:
        {
            return &cRay->song_lullaby_reprise;
        }
        case TQM_SAINTS_MID:
        {
            return &cRay->song_saints;
        }
        case TQM_34518_MID:
        {
            return &cRay->song_34518;
        }
        case TQM_FLINTSTONES_MID:
        {
            return &cRay->song_flintstones;
        }
        case TQM_HOT_CROSS_BUNS_MID:
        {
            return &cRay->song_hot_cross_buns;
        }
        case TQM_RING_AROUND_THE_ROSIE_MID:
        {
            return &cRay->song_ring_around_the_rosie;
        }
        case TQM_SHAVE_AND_A_HAIRCUT_MID:
        {
            return &cRay->song_shave_and_a_haircut;
        }
        case TQM_ZELDAS_LULLABY_MID:
        {
            return &cRay->song_zeldas_lullaby;
        }
        case TQM_ADVENTURE_AWAITS_MID:
        {
            return &cRay->bgm_adventure_awaits;
        }
        case TQM_COMBAT_MID:
        {
            return &cRay->bgm_combat;
        }
        case TQM_CRYPT_MID:
        {
            return &cRay->bgm_crypt;
        }
        case TQM_DORIAS_THEME_MID:
        {
            return &cRay->bgm_dorias_theme;
        }
        case TQM_DREAM_1_MID:
        {
            return &cRay->bgm_dream_1;
        }
        case TQM_DREAM_2_MID:
        {
            return &cRay->bgm_dream_2;
        }
        case TQM_DREAM_3_MID:
        {
            return &cRay->bgm_dream_3;
        }
        case TQM_DREAM_DENIED_MID:
        {
            return &cRay->bgm_dream_denied;
        }
        case TQM_DUNGEON_CLEAR_MID:
        {
            return &cRay->bgm_dungeon_clear;
        }
        case TQM_DUNGEON_INTRO_MID:
        {
            return &cRay->bgm_dungeon_intro;
        }
        case TQM_DUNGEON_LOOP_1_MID:
        {
            return &cRay->bgm_dungeon_loop_1;
        }
        case TQM_DUNGEON_LOOP_2_MID:
        {
            return &cRay->bgm_dungeon_loop_2;
        }
        case TQM_DUNGEON_LOOP_3_MID:
        {
            return &cRay->bgm_dungeon_loop_3;
        }
        case TQM_FAIRY_GLEN_MID:
        {
            return &cRay->bgm_fairy_glen;
        }
        case TQM_FREDWARD_MID:
        {
            return &cRay->bgm_fredward;
        }
        case TQM_GAYLORDIA_MID:
        {
            return &cRay->bgm_gaylordia;
        }
        case TQM_GREAT_DEJAY_TREE_MID:
        {
            return &cRay->bgm_great_dejay_tree;
        }
        case TQM_GREAT_FAIRIES_MID:
        {
            return &cRay->bgm_great_fairies;
        }
        case TQM_HANK_WADDLEDORF_MID:
        {
            return &cRay->bgm_hank_waddledorf;
        }
        case TQM_HYUT_ENCOUNTER_MID:
        {
            return &cRay->bgm_hyut_encounter;
        }
        case TQM_LOOT_MID:
        {
            return &cRay->bgm_loot;
        }
        case TQM_MAYORS_HOUSE_MID:
        {
            return &cRay->bgm_mayors_house;
        }
        case TQM_OVERTURE_MID:
        {
            return &cRay->bgm_overture;
        }
        case TQM_SECLUDED_FOREST_MID:
        {
            return &cRay->bgm_secluded_forest;
        }
        default:
        {
            return NULL;
        }
    }
}
