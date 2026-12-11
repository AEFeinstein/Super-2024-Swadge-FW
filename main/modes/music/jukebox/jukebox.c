/**
 * @file jukebox.c
 * @author Brycey92 & VanillyNeko
 * @brief Equivalent to a sound-test mode from older games
 * @date 2023-08-26
 */

/*==============================================================================
 * Includes
 *============================================================================*/

#include "modeIncludeList.h"
#include "portableDance.h"
#include "jukebox.h"
#include "linked_list.h"

/*==============================================================================
 * Defines
 *============================================================================*/

#define CORNER_OFFSET           19
#define JUKEBOX_SPRITE_Y_OFFSET 3
#define BUTTON_COUNT            12

#define MAX_DECORATIONS_ON_SCREEN       10
#define MIN_DECORATION_DELAY_US_PAUSED  1000000
#define MAX_DECORATION_DELAY_US_PAUSED  4000000
#define MIN_DECORATION_DELAY_US_PLAYING 200000
#define MAX_DECORATION_DELAY_US_PLAYING 600000
#define MIN_DECORATION_SPEED_PAUSED     24 // pixels to rise per second
#define MAX_DECORATION_SPEED_PAUSED     48
#define MIN_DECORATION_SPEED_PLAYING    96
#define MAX_DECORATION_SPEED_PLAYING    144
#define MAX_DECORATION_ROTATE_DEG       30

/*==============================================================================
 * Const variable, before structs
 *============================================================================*/

// Note, the length of this array is used to define jukebox_t.noteGraphics
// Also update jukeboxIsDecorationUpsideDownable() if something is added here
static const cnfsFileIdx_t noteGraphics[] = {
    QUAVER_WSG,          DOUBLE_QUAVER_WSG, F_CLEF_WSG,          HALF_NOTE_WSG,
    TAILLESS_QUAVER_WSG, TREBLE_CLEF_WSG,   TWO_TAIL_QUAVER_WSG, WHOLE_NOTE_WSG,
};

/*==============================================================================
 * Structs
 *============================================================================*/

typedef struct
{
    const cnfsFileIdx_t fIdx;
    const char* name;
} jukeboxTrack_t;

typedef struct
{
    const swadgeMode_t* mode;
    const char* name;
    const jukeboxTrack_t* tracks;
    const uint8_t numTracks;
    bool hasMusic;
    bool hasSfx;
    const uint8_t sfxStartIdx;
} jukeboxMode_t;

typedef struct
{
    wsg_t* graphic;
    int16_t x;
    float y;
    int16_t rotateDeg;
    uint8_t speed; // pixels to move up per second
} jukeboxDecoration_t;

typedef struct
{
    list_t* options;
    node_t* cur;
} jb_uiItem;

enum UI_ITEMS
{
    UI_ITEM,
    UI_PLAYBACK,
    UI_CATEGORY,
    UI_MODE,
    UI_TRACK,
    UI_ITEM_COUNT, // keep at the end
};

typedef enum
{
    PLAYBACK_ONCE,
    PLAYBACK_AUTOPLAY,
    PLAYBACK_SHUFFLE,
    PLAYBACK_LOOP,
    PLAYBACK_COUNT,
} jukeboxPlayback_t;

typedef struct
{
    // Fonts
    font_t radiostars;

    // WSGs
    wsg_t buttonWsgs[BUTTON_COUNT];
    wsg_t jukeboxSprite;

    // Light Dances
    portableDance_t* portableDances;

    // Jukebox Stuff
    jb_uiItem uiItems[UI_ITEM_COUNT];
    bool isPlaying;
    bool playingSilence;
    uint16_t buttonState;

    // Loaded MIDIs
    midiFile_t* midis;
    midiFile_t silence;

    // Screen Decorations
    jukeboxDecoration_t decorations[MAX_DECORATIONS_ON_SCREEN];
    int64_t usSinceLastDecoration;
    uint32_t usBetweenDecorations;
    wsg_t noteGraphics[ARRAY_SIZE(noteGraphics)];
} jukebox_t;

/*==============================================================================
 * Prototypes
 *============================================================================*/

static void jukeboxEnterMode(void);
static void jukeboxExitMode(void);
static void FisherYatesShuffle(void);
static void rebuildUI_Modes(void);
static void rebuildUI_Tracks(void);
static void jukeboxButtonCallback(buttonEvt_t* evt);
static const char* jukeboxGetTrackNameFromGuid(int64_t guid);
static const char* jukeboxGetModeNameFromGuid(int64_t guid);
static bool jukeboxIsBgm(int64_t guid);
static int64_t jukeboxGetCurrentTrackGuid(void);
static void jukeboxPlayCurrentTrack(void);
static void jukeboxMainLoop(int64_t elapsedUs);
static void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum);
static void jukeboxTrackDoneCb(void);
static midiFile_t* jukeboxLoadModes(const jukeboxMode_t* modeArray, uint8_t numModes);
static void jukeboxFreeModes(const jukeboxMode_t* modeArray, uint8_t numModes, midiFile_t* midis);
static bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i);
static void* jukeboxIndexToListValue(intptr_t index);
static int64_t jukeboxListValueToIndex(const void* value);

/*==============================================================================
 * Const Variables
 *============================================================================*/

static const char jukeboxName[] = "Jukebox";

// Text
#ifdef SW_VOL_CONTROL
static const char str_bgm_muted[] = "Swadge music is muted!";
static const char str_sfx_muted[] = "Swadge SFX are muted!";
#endif
static const char str_playback[]                   = "Playback:";
static const char str_once[]                       = "Once";
static const char str_autoplay[]                   = "Autoplay";
static const char str_shuffle[]                    = "Shuffle";
static const char str_loop[]                       = "Loop";
static const char* const playbacks[PLAYBACK_COUNT] = {str_once, str_autoplay, str_shuffle, str_loop};
static const char str_category[]                   = "Category:";
static const char str_all[]                        = "All";
static const char str_music[]                      = "Music";
static const char str_sfx[]                        = "Sound FX";
static const char* const categories[]              = {str_all, str_music, str_sfx};

// Attendees understand "Game" better than "Mode"
static const char str_mode[]  = "Game:";
static const char str_track[] = "Track:";

static const char str_start[] = "Start";
static const char str_stop[]  = "Stop";
static const char str_skip[]  = "Skip";
static const char str_exit[]  = "Exit";

#define JUKEBOX_TRACK(fileId, trackName) {.fIdx = fileId, .name = trackName}

static const jukeboxTrack_t tutorial[] = {
    JUKEBOX_TRACK(INTROJINGLE_MID, "Intro Jingle"),
};

static const jukeboxTrack_t beanCatch[] = {
    JUKEBOX_TRACK(BC_BEEP_0_MID, "Beep 0"),           JUKEBOX_TRACK(BC_BEEP_1_MID, "Beep 1"),
    JUKEBOX_TRACK(BC_BEEP_2_MID, "Beep 2"),           JUKEBOX_TRACK(BC_BEEP_3_MID, "Beep 3"),
    JUKEBOX_TRACK(BC_SCORE_POINT_MID, "Score Point"), JUKEBOX_TRACK(BC_STRIKE_MID, "Strike"),
};

static const jukeboxTrack_t tomisQuest[] = {
    JUKEBOX_TRACK(ADVENTURE_AWAITS_MID, "Adventure Awaits"),
    JUKEBOX_TRACK(DORIAS_LULLABY_FIRST_MID, "Doria's Lullaby First"),
    JUKEBOX_TRACK(DORIAS_LULLABY_SHORT_MID, "Doria's Lullaby Short"),
    JUKEBOX_TRACK(DORIAS_LULLABY_FULL_MID, "Doria's Lullaby Full"),
    JUKEBOX_TRACK(SAINTS_MID, "Saints"),
    JUKEBOX_TRACK(R_DOOR_OPEN_MID, "Door Open"),
    JUKEBOX_TRACK(R_E_BLOCK_MID, "Block"),
    JUKEBOX_TRACK(R_E_DAMAGE_MID, "Damage"),
    JUKEBOX_TRACK(R_E_DEAD_MID, "Dead"),
    JUKEBOX_TRACK(R_E_FREEZE_MID, "Freeze"),
    JUKEBOX_TRACK(R_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(R_HEALTH_MID, "Health"),
    JUKEBOX_TRACK(R_ITEM_GET_MID, "Item Get"),
    JUKEBOX_TRACK(R_LAVA_DMG_MID, "Lava"),
    JUKEBOX_TRACK(R_P_CHARGE_START_MID, "Charge Start"),
    JUKEBOX_TRACK(R_P_CHARGE_MID, "Charge"),
    JUKEBOX_TRACK(R_P_DAMAGE_MID, "Damage"),
    JUKEBOX_TRACK(R_P_ICE_MID, "Ice"),
    JUKEBOX_TRACK(R_P_MISSILE_MID, "Missile"),
    JUKEBOX_TRACK(R_P_SHOOT_MID, "Shoot"),
    JUKEBOX_TRACK(R_P_XRAY_MID, "X-Ray"),
    JUKEBOX_TRACK(R_WARP_MID, "Warp"),
};

static const jukeboxTrack_t talkyRocky[] = {
    JUKEBOX_TRACK(TR_MYSTICAL_GOSSIP_MID, "Mystical Gossip"),
    JUKEBOX_TRACK(TR_ROCK_TALK_MID, "Rock Talk"),
    JUKEBOX_TRACK(TR_ROMANCE_OF_MINE_MID, "Romance of Mine"),
    JUKEBOX_TRACK(TR_MOON_BOUNCE_MID, "Moon Bounce"),
    JUKEBOX_TRACK(TR_MOON_ROCK_MID, "Moon Rock"),
};

static const jukeboxTrack_t gottaGo[] = {
    JUKEBOX_TRACK(BOSS_MOVEOVA_MID, "Boss Move Ova"),
    JUKEBOX_TRACK(OUT_OF_THE_WAY_MID, "Out of the Way"),
};

static const jukeboxTrack_t roboRunner[] = {
    JUKEBOX_TRACK(ROBO_RUNNER_BGM_MID, "Robo Runner BGM"),
};

static const jukeboxTrack_t mainMenu[] = {
    JUKEBOX_TRACK(SECRET_MID, "Secret"),
};

static const jukeboxTrack_t legacy2048[] = {
    JUKEBOX_TRACK(LEGACY_2048_SOUNDS_LULLABY_IN_NUMBERS_MID, "Lullaby in Numbers"),
    JUKEBOX_TRACK(LEGACY_2048_SOUNDS_SND_BOUNCE_MID, "Bounce"),
};

static const jukeboxTrack_t legacyArtillery[] = {
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_FIGHT_ON_MID, "Fight On"),
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_FUNK_MID, "Funk"),
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_POP_MID, "Pop"),
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_READY_AIM_FIRE_MID, "Ready Aim Fire"),
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_RISK_MID, "Risk"),
    JUKEBOX_TRACK(LEGACY_ARTILLERY_VT_VECTOR_TANK_MID, "Vector Tank"),
};

static const jukeboxTrack_t legacyBigBug[] = {
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_DR_GARBOTNIKS_HOME_MID, "Dr. Garbotnik's Home"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_EXPLORATION_MID, "Exploration"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_HURRY_UP_MID, "Hurry Up"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_DR_GARBOTNIKS_HOME_2_MID, "Ovo Lives!"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_BOSS_MID, "Revenge"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_MUSIC_BIG_BUG_SPACE_TRAVEL_MID, "Space Travel"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_BOUNCE_MID, "Bounce"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_BREAK_2_MID, "Break 2"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_BREAK_3_MID, "Break 3"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_R_ITEM_GET_MID, "Bug Captured"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_BRK_TALLY_MID, "Tally"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_DROP_BOMB_MID, "Drop Bomb"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_FROM_BREAKOUT_SND_WAVE_BALL_MID, "Wave Ball"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___CAR_1_MID, "Car Alarm 1"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___CAR_2_MID, "Car Alarm 2"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___CAR_3_MID, "Car Alarm 3"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___COLLECTION_MID, "Collection"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___EGG_1_MID, "Bug Egg 1"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BIG_BUG___EGG_2_MID, "Bug Egg 2"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_BUMP_MID, "Bump Garbage"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_DIRT_BREAKING_MID, "Bug Flipped"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_HARPOON_MID, "Harpoon"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_R_HEALTH_MID, "Health"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_R_ITEM_GET_MID, "Collection"),
    JUKEBOX_TRACK(LEGACY_BIGBUG_SOUNDS_R_P_ICE_MID, "Ice"),
};

static const jukeboxTrack_t legacyBreakout[] = {
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_BGM_TITLE_MID, "Title"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_GET_READY_MID, "Get Ready"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_BGM_PIXEL_MID, "Pixel"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_BGM_SKILL_MID, "Skill"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_BGM_CRAZY_MID, "Crazy"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_BGM_FINALE_MID, "Reactor, Single Channel"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_HIGH_SCORE_MID, "High Score"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_BRK_LVL_CLEAR_MID, "Level Clear"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_BOUNCE_MID, "Bounce"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_BREAK_MID, "Break"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_BREAK_2_MID, "Break 2"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_BREAK_3_MID, "Break 3"),
    JUKEBOX_TRACK(R_ITEM_GET_MID, "1-Up"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_BRK_DIE_MID, "Die"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_DETONATE_MID, "Detonate"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_DROP_BOMB_MID, "Drop Bomb"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_TALLY_MID, "Tally"),
    JUKEBOX_TRACK(LEGACY_BREAKOUT_SOUNDS_SND_WAVE_BALL_MID, "Wave Ball"),
};

static const jukeboxTrack_t legacyCGrove[] = {
    JUKEBOX_TRACK(LEGACY_C_GROVE_AUDIO_BGM_CHOWA_MENU_MID, "Menu"),
    JUKEBOX_TRACK(LEGACY_C_GROVE_AUDIO_BGM_CHOWA_MEADOW_MID, "Meadow"),
    JUKEBOX_TRACK(LEGACY_C_GROVE_AUDIO_BGM_CHOWA_BATTLE_MID, "Battle"),
    JUKEBOX_TRACK(LEGACY_C_GROVE_AUDIO_BGM_CHOWA_DANCING_MID, "Dancing"),
};

static const jukeboxTrack_t legacyCosCrunch[] = {
    JUKEBOX_TRACK(LEGACY_COS_CRUNCH_SFX_COSPLAY_CRUNCH_BGM_MID, "Cosplay Crunch"),
    JUKEBOX_TRACK(LEGACY_COS_CRUNCH_SFX_COSPLAY_CRUNCH_MENU_MID, "Menu"),
    JUKEBOX_TRACK(LEGACY_COS_CRUNCH_SFX_COSPLAY_CRUNCH_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(LEGACY_COS_CRUNCH_SFX_CC_PACKAGE_GET_MID, "Package Get"),
};

static const jukeboxTrack_t legacyPango[] = {
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_BGM_GAME_START_MID, "Game Start"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_MAIN_MID, "Main"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_JUMP_START_MID, "Jump Start"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_SPEED_MID, "Speed"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_FASTER_MID, "Faster"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_HIGH_SCORE_MID, "High Score"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_PANGO_LEVEL_CLEAR_MID, "Level Clear"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_BGM_GAME_OVER_MID, "Game Over Jingle"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_1UP_MID, "1-Up"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_BLOCK_COMBO_MID, "Block Combo"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_BLOCK_STOP_MID, "Block Stop"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_DIE_MID, "Die"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_MENU_CONFIRM_MID, "Menu Confirm"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_MENU_DENY_MID, "Menu Deny"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_MENU_SELECT_MID, "Menu Select"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_PAUSE_MID, "Pause"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_SLIDE_MID, "Slide"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_SPAWN_MID, "Spawn"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_SQUISH_MID, "Squish"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_TALLY_MID, "Tally"),
};

static const jukeboxTrack_t legacyPlatformer[] = {
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_INTRO_STAGE_MID, "Maximum Hype (Credits and Intro Stage)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_BIGMA_MID, "Bigma Battle"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_STAGE_SELECT_MID, "Stage Select"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_KINETIC_DONUT_MID, "Kinetic Donut"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_KINETIC_DONUT_MID, "Kinetic Donut (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_GRIND_PANGOLIN_MID, "Grind Pangolin"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_GRIND_PANGOLIN_MID, "Grind Pangolin (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_SEVER_YATAGA_MID, "Sever Yataga"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_SEVER_YATAGA_MID, "Sever Yataga (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_RIP_BARONESS_MID, "Rip Baroness (The Dump)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_TRASH_MAN_MID, "TRASH MAN"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_SMASH_GORILLA_MID, "Smash Gorilla"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_SMASH_GORILLA_MID, "Smash Gorilla (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_DEADEYE_CHIRPZI_MID, "Deadeye Chirpzi"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_DEADEYE_CHIRPZI_MID, "Deadeye Chirpzi (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_DRAIN_BAT_MID, "Drain Bat"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_DRAIN_BAT_MID, "Drain Bat (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_FLARE_GRYFFYN_MID, "Flare Gryffyn"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_FLARE_GRIFFIN_MID, "Flare Griffin (Boss)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_SAWTOOTHS_THEME_MID, "Dramatic Moment (Sawtooth's Secret)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_THE_GAUNTLET_MID, "The Gauntlet (Bigma Stage 1)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_THE_FINAL_MEGAJAM_MID, "The Final Megajam (Bigma Stage 2 / Boss Rush)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_BOSS_HANK_WADDLE_MID, "????? (The True Evil is Revealed!)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_CLIMAX_MID, "Climax"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_OVO_LIVES_MID, "Ovo Lives!"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_LOOKS_LIKE_WE_MADE_IT_MID, "Looks Like We Made It (New Game Plus)"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_POST_FIGHT_MID, "BONUS: Item Get"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_PRE_FIGHT_MID, "BONUS: Showdown"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_BGM_LEVEL_CLEAR_JINGLE_MID, "Level Clear Jingle"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_1UP_MID, "1-Up"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_BREAK_MID, "Break"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_CHECKPOINT_MID, "Checkpoint"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_COIN_MID, "Coin"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_DIE_MID, "Die"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_HIT_MID, "Hit"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_HURT_MID, "Hurt"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_JUMP_1_MID, "Jump 1"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_JUMP_2_MID, "Jump 2"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_JUMP_3_MID, "Jump 3"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_LEVEL_CLEAR_A_MID, "Level Clear A"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_LEVEL_CLEAR_B_MID, "Level Clear B"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_LEVEL_CLEAR_C_MID, "Level Clear C"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_LEVEL_CLEAR_D_MID, "Level Clear D"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_MENU_DENY_MID, "Menu Deny"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_OUT_OF_TIME_MID, "Out of Time"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_PAUSE_MID, "Pause"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_POWER_UP_MID, "Power Up"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_SQUISH_MID, "Squish"),
    JUKEBOX_TRACK(LEGACY_PANGO_SOUNDS_SND_TALLY_MID, "Tally"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_WARP_MID, "Warp"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_WAVE_BALL_MID, "Wave Ball"),
    JUKEBOX_TRACK(LEGACY_PLATFORMER_SOUNDS_SND_LEVEL_CLEAR_MID, "Level Clear"),
};

static const jukeboxTrack_t legacyDanceNetwork[] = {
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_FINAL_PATH_BGM_MID, "Final Path"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_NEXT_MOVE_BGM_MID, "Next Move"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_PAWNS_GAMBIT_BGM_MID, "Pawn's Gambit"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_RETURN_OF_THE_VALIANT_BGM_MID, "Return of the Valiant"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_TEN_STEPS_AHEAD_BGM_MID, "Ten Steps Ahead"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_THE_WILL_TO_WIN_BGM_MID, "The Will to Win"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_FINAL_PATH_PERCUSSION_MID, "Final Path Percussion"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_NEXT_MOVE_PERCUSSION_MID, "Next Move Percussion"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_PAWNS_GAMBIT_PERCUSSION_MID, "Pawn's Gambit Percussion"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_RETURN_OF_THE_VALIANT_PERCUSSION_MID,
                  "Return of the Valiant Percussion"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_TEN_STEPS_AHEAD_PERCUSSION_MID, "Ten Steps Ahead Percussion"),
    JUKEBOX_TRACK(LEGACY_DANCE_NETWORK_AUDIO_AP_THE_WILL_TO_WIN_PERCUSSION_MID, "The Will to Win Percussion"),
};

static const jukeboxTrack_t legacyFinder[] = {
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_DEATH_MID, "Death"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_FAST_MID, "Fast"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_MED_MID, "Medium"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_MENU_MID, "Menu"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_SLOW_MID, "Slow"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_BGM_ZEN_MID, "Zen"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_RIGHT_MID, "Right"),
    JUKEBOX_TRACK(LEGACY_FINDER_FINDER_WRONG_MID, "Wrong"),
};

static const jukeboxTrack_t legacyLumbers[] = {
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_ATTACK_MID, "Attack"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_ATTACK_TITLE_MID, "Attack Title"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_GAMEOVER_MID, "Game Over"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_PANIC_MID, "Panic"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_PANIC_TITLE_MID, "Panic Title"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SONG_RESPAWN_MID, "Respawn"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_BEING_ATTACKED_MID, "Being Attacked"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_BRICK_MID, "Brick"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_ENEMY_DEATH_MID, "Enemy Death"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_ENEMY_FLIP_MID, "Enemy Flip"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_JUMP_MID, "Jump"),
    JUKEBOX_TRACK(R_LAVA_DMG_MID, "Pear"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_POWERUP_MID, "Power Up"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_UPGRADE_MID, "Upgrade"),
    JUKEBOX_TRACK(LEGACY_LUMBERS_L_SFX_WATER_MID, "Water"),
};

static const jukeboxTrack_t legacySwadgeHero[] = {
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_BLEED_MID, "Bleed"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_CGROVE_MID, "cGrove"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_CRACE_MID, "cRace"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_CREDITS_MID, "Credits"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_CREMULONS_MID, "Cremulons"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_DEVILS_MID, "Devils"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_GS_CREDITS_MID, "Magtroid Credits"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_OCEAN_MID, "Ocean"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_PAIN_MID, "Pain"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_PANGO_MID, "Pango"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_REVENGE_MID, "Revenge"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_STARFEST_MID, "Starfest"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_SUNRISE_MID, "Sunrise"),
    JUKEBOX_TRACK(LEGACY_SWADGE_HERO_SONGS_SH_WAKEMAN_MID, "Wakeman"),
};

static const jukeboxTrack_t legacyRay[] = {
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_BASE_0_MID, "Station Zero"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_JUNGLE_0_MID, "Vinegrasp"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_CAVE_0_MID, "Floriss"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_BASE_1_MID, "Station One"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_CAVE_1_MID, "Scalderia"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_JUNGLE_1_MID, "Mosspire"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_RAY_BOSS_MID, "Meta Studley (Boss)"),
    JUKEBOX_TRACK(LEGACY_RAY_SOUNDS_BGM_CREDITS_MID, "Credits"),
    JUKEBOX_TRACK(R_DOOR_OPEN_MID, "Door Open"),
    JUKEBOX_TRACK(R_E_BLOCK_MID, "Block"),
    JUKEBOX_TRACK(R_E_DAMAGE_MID, "Damage"),
    JUKEBOX_TRACK(R_E_DEAD_MID, "Dead"),
    JUKEBOX_TRACK(R_E_FREEZE_MID, "Freeze"),
    JUKEBOX_TRACK(R_GAME_OVER_MID, "Game Over"),
    JUKEBOX_TRACK(R_HEALTH_MID, "Health"),
    JUKEBOX_TRACK(R_ITEM_GET_MID, "Item Get"),
    JUKEBOX_TRACK(R_LAVA_DMG_MID, "Lava Damage"),
    JUKEBOX_TRACK(R_P_CHARGE_MID, "Player Charge"),
    JUKEBOX_TRACK(R_P_CHARGE_START_MID, "Player Charge Start"),
    JUKEBOX_TRACK(R_P_DAMAGE_MID, "Player Damage"),
    JUKEBOX_TRACK(R_P_ICE_MID, "Player Ice"),
    JUKEBOX_TRACK(R_P_MISSILE_MID, "Player Missile"),
    JUKEBOX_TRACK(R_P_SHOOT_MID, "Player Shoot"),
    JUKEBOX_TRACK(R_P_XRAY_MID, "Player X-Ray"),
    JUKEBOX_TRACK(R_WARP_MID, "Warp"),
};

#undef JUKEBOX_TRACK

static const jukeboxMode_t modes[] = {{
                                          .name      = "Intro",
                                          .mode      = &introMode,
                                          .tracks    = tutorial,
                                          .numTracks = ARRAY_SIZE(tutorial),
                                          .hasMusic  = true,
                                          .hasSfx    = false,
                                      },
                                      {
                                          .name        = "Tomi's Quest",
                                          .mode        = &rayMode,
                                          .tracks      = tomisQuest,
                                          .numTracks   = ARRAY_SIZE(tomisQuest),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 5,
                                      },
                                      {
                                          .name        = "Bean Catch",
                                          .mode        = &beancatchMode,
                                          .tracks      = beanCatch,
                                          .numTracks   = ARRAY_SIZE(beanCatch),
                                          .hasMusic    = false,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 0,
                                      },
                                      {
                                          .name      = "Gotta Go",
                                          .mode      = &gottaGoMode,
                                          .tracks    = gottaGo,
                                          .numTracks = ARRAY_SIZE(gottaGo),
                                          .hasMusic  = true,
                                          .hasSfx    = false,
                                      },
                                      {
                                          .name      = "Talky Rocky",
                                          .mode      = &gossipStoneMode,
                                          .tracks    = talkyRocky,
                                          .numTracks = ARRAY_SIZE(talkyRocky),
                                          .hasMusic  = true,
                                          .hasSfx    = false,
                                      },
                                      {
                                          .name      = "Robo Runner",
                                          .mode      = &roboRunnerMode,
                                          .tracks    = roboRunner,
                                          .numTracks = ARRAY_SIZE(roboRunner),
                                          .hasMusic  = true,
                                          .hasSfx    = false,
                                      },
                                      {
                                          .name      = "Main Menu",
                                          .mode      = &mainMenuMode,
                                          .tracks    = mainMenu,
                                          .numTracks = ARRAY_SIZE(mainMenu),
                                          .hasMusic  = true,
                                          .hasSfx    = false,
                                      },
                                      {
                                          .name        = "Mega Pulse Ex (2026)",
                                          .tracks      = legacyPlatformer,
                                          .numTracks   = ARRAY_SIZE(legacyPlatformer),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 28,
                                      },
                                      {
                                          .name        = "Vector Tanks (2026)",
                                          .tracks      = legacyArtillery,
                                          .numTracks   = ARRAY_SIZE(legacyArtillery),
                                          .hasMusic    = true,
                                          .hasSfx      = false,
                                          .sfxStartIdx = ARRAY_SIZE(legacyArtillery),
                                      },
                                      {
                                          .name        = "Cosplay Crunch (2026)",
                                          .tracks      = legacyCosCrunch,
                                          .numTracks   = ARRAY_SIZE(legacyCosCrunch),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 2,
                                      },
                                      {
                                          .name        = "Dance Network (2026)",
                                          .tracks      = legacyDanceNetwork,
                                          .numTracks   = ARRAY_SIZE(legacyDanceNetwork),
                                          .hasMusic    = true,
                                          .hasSfx      = false,
                                          .sfxStartIdx = ARRAY_SIZE(legacyDanceNetwork),
                                      },
                                      {
                                          .name        = "Pango (2025)",
                                          .tracks      = legacyPango,
                                          .numTracks   = ARRAY_SIZE(legacyPango),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 7,
                                      },
                                      {
                                          .name        = "Big Bug (2025)",
                                          .tracks      = legacyBigBug,
                                          .numTracks   = ARRAY_SIZE(legacyBigBug),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 6,
                                      },
                                      {
                                          .name        = "Chowa Grove (2025)",
                                          .tracks      = legacyCGrove,
                                          .numTracks   = ARRAY_SIZE(legacyCGrove),
                                          .hasMusic    = true,
                                          .hasSfx      = false,
                                          .sfxStartIdx = ARRAY_SIZE(legacyCGrove),
                                      },
                                      {
                                          .name        = "Mascot Madness (2025)",
                                          .tracks      = legacyFinder,
                                          .numTracks   = ARRAY_SIZE(legacyFinder),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 6,
                                      },
                                      {
                                          .name        = "Swadge Hero (2025)",
                                          .tracks      = legacySwadgeHero,
                                          .numTracks   = ARRAY_SIZE(legacySwadgeHero),
                                          .hasMusic    = true,
                                          .hasSfx      = false,
                                          .sfxStartIdx = ARRAY_SIZE(legacySwadgeHero),
                                      },
                                      {
                                          .name        = "2048 (2025)",
                                          .tracks      = legacy2048,
                                          .numTracks   = ARRAY_SIZE(legacy2048),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 1,
                                      },
                                      {
                                          .name        = "Galactic Brickdown (2024)",
                                          .tracks      = legacyBreakout,
                                          .numTracks   = ARRAY_SIZE(legacyBreakout),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 7,
                                      },
                                      {
                                          .name        = "Lumber Jacks (2024)",
                                          .tracks      = legacyLumbers,
                                          .numTracks   = ARRAY_SIZE(legacyLumbers),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 6,
                                      },
                                      {
                                          .name        = "Magtroid Pocket (2024)",
                                          .tracks      = legacyRay,
                                          .numTracks   = ARRAY_SIZE(legacyRay),
                                          .hasMusic    = true,
                                          .hasSfx      = true,
                                          .sfxStartIdx = 8,
                                      }};

/*==============================================================================
 * Variables
 *============================================================================*/

swadgeMode_t jukeboxMode = {
    .modeName                 = jukeboxName,
    .wifiMode                 = NO_WIFI,
    .overrideUsb              = false,
    .usesAccelerometer        = false,
    .usesThermometer          = false,
    .overrideSelectBtn        = false,
    .fnEnterMode              = jukeboxEnterMode,
    .fnExitMode               = jukeboxExitMode,
    .fnMainLoop               = jukeboxMainLoop,
    .fnAudioCallback          = NULL,
    .fnBackgroundDrawCallback = jukeboxBackgroundDrawCb,
    .fnEspNowRecvCb           = NULL,
    .fnEspNowSendCb           = NULL,
    .fnAdvancedUSB            = NULL,
};

static jukebox_t* jukebox;

static void* jukeboxIndexToListValue(intptr_t index)
{
    return (void*)index;
}

static int64_t jukeboxListValueToIndex(const void* value)
{
    return (int64_t)(intptr_t)value;
}

/*============================================================================
 * Functions
 *==========================================================================*/

/**
 * Initializer for jukebox
 */
static void jukeboxEnterMode(void)
{
    // Allocate zero'd memory for the mode
    jukebox = heap_caps_calloc(1, sizeof(jukebox_t), MALLOC_CAP_8BIT);

    // init UI data
    // UI_ITEM is tracking all the menu items vertically displayed
    for (int64_t i = 0; i < UI_ITEM_COUNT; i++)
    {
        jukebox->uiItems[i].options = heap_caps_calloc(1, sizeof(list_t), MALLOC_CAP_SPIRAM);
        push(jukebox->uiItems[UI_ITEM].options, jukeboxIndexToListValue(i));
    }
    jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->first->next;

    // UI_PLAYBACK always has options:  PLAY ONCE, AUTOPLAY NEXT, SHUFFLE, LOOP
    for (int64_t i = 0; i < ARRAY_SIZE(playbacks); i++)
    {
        push(jukebox->uiItems[UI_PLAYBACK].options, jukeboxIndexToListValue(i));
    }
    // default is Autoplay when entering the mode
    jukebox->uiItems[UI_PLAYBACK].cur = jukebox->uiItems[UI_PLAYBACK].options->first->next;

    // UI_CATEGORY always has options: ALL, MUSIC, SFX
    for (int64_t i = 0; i < ARRAY_SIZE(categories); i++)
    {
        push(jukebox->uiItems[UI_CATEGORY].options, jukeboxIndexToListValue(i));
    }
    // default is Music when entering the mode
    jukebox->uiItems[UI_CATEGORY].cur = jukebox->uiItems[UI_CATEGORY].options->first->next;
    rebuildUI_Modes();
    rebuildUI_Tracks();

    // default is a random track when entering the mode
    int randTrack = esp_random() % (jukebox->uiItems[UI_TRACK].options->length);
    for (int i = 0; i < randTrack; i++)
    {
        jukebox->uiItems[UI_TRACK].cur = jukebox->uiItems[UI_TRACK].cur->next;
    }

    // Load fonts
    loadFont(RADIOSTARS_FONT, &jukebox->radiostars, false);

    // Load images
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        loadWsg(JUKE_BUTTON_0_WSG + i, &jukebox->buttonWsgs[i], false);
    }

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        loadWsg(noteGraphics[i], &jukebox->noteGraphics[i], false);
    }

    loadWsg(JUKEBOX_WSG, &jukebox->jukeboxSprite, false);

    // Load midis
    jukebox->midis = jukeboxLoadModes(modes, ARRAY_SIZE(modes));
    loadMidiFile(SILENCE_MID, &jukebox->silence, true);

    // Initialize portable dances
    jukebox->portableDances = initPortableDance(NULL);

    // Disable flashlight dance
    portableDanceDisableDance(jukebox->portableDances, "Flashlight");

    globalMidiPlayerStop(true);
}

/**
 * Called when jukebox is exited
 */
static void jukeboxExitMode(void)
{
    globalMidiPlayerStop(true);

    // Free UI Items
    for (int i = 0; i < UI_ITEM_COUNT; i++)
    {
        clear(jukebox->uiItems[i].options);
        heap_caps_free(jukebox->uiItems[i].options);
    }

    // Free fonts
    freeFont(&jukebox->radiostars);

    // Free images
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        freeWsg(&jukebox->buttonWsgs[i]);
    }

    for (int i = 0; i < ARRAY_SIZE(noteGraphics); i++)
    {
        freeWsg(&jukebox->noteGraphics[i]);
    }

    // Free allocated midis
    jukeboxFreeModes(modes, ARRAY_SIZE(modes), jukebox->midis);
    unloadMidiFile(&jukebox->silence);

    // Free dances
    freePortableDance(jukebox->portableDances);

    heap_caps_free(jukebox);
}

/**
 * @brief Shuffle the current tracks
 *
 * See https://en.wikipedia.org/wiki/Fisher%E2%80%93Yates_shuffle
 *
 */
static void FisherYatesShuffle(void)
{
    list_t* tracks = jukebox->uiItems[UI_TRACK].options;
    for (int i = tracks->length - 1; i > 0; i--)
    {
        int32_t k     = esp_random() % (i + 1);
        node_t* nodeI = tracks->first;
        node_t* nodeK = tracks->first;
        for (int j = 0; j < i; j++)
        {
            nodeI = nodeI->next;
        }
        for (int j = 0; j < k; j++)
        {
            nodeK = nodeK->next;
        }

        void* temp = nodeI->val;
        nodeI->val = nodeK->val;
        nodeK->val = temp;
    }

    jukebox->uiItems[UI_TRACK].cur = tracks->first;
}

static void rebuildUI_Modes(void)
{
    node_t* current      = jukebox->uiItems[UI_MODE].cur;
    bool hadSelection    = current != NULL;
    int64_t curSelection = 0;
    int64_t category     = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
    if (hadSelection)
    {
        curSelection = jukeboxListValueToIndex(current->val);
    }
    jukebox->uiItems[UI_MODE].cur = NULL;
    clear(jukebox->uiItems[UI_MODE].options);
    // UI_MODE includes modes depending on the UI_CATEGORY cur and whether the mode has music or sfx
    for (int64_t i = 0; i < ARRAY_SIZE(modes); i++)
    {
        if (str_all == categories[category] || (str_music == categories[category] && modes[i].hasMusic)
            || (str_sfx == categories[category] && modes[i].hasSfx))
        {
            push(jukebox->uiItems[UI_MODE].options, jukeboxIndexToListValue(i));
        }
    }
    push(jukebox->uiItems[UI_MODE].options, jukeboxIndexToListValue(ARRAY_SIZE(modes))); // represents "ALL" modes

    if (hadSelection)
    {
        node_t* curNode = jukebox->uiItems[UI_MODE].options->first;
        while (curNode)
        {
            if (curSelection == jukeboxListValueToIndex(curNode->val))
            {
                jukebox->uiItems[UI_MODE].cur = curNode;
                return;
            }
            curNode = curNode->next;
        }
    }
    jukebox->uiItems[UI_MODE].cur = jukebox->uiItems[UI_MODE].options->last;
}

static void rebuildUI_Tracks(void)
{
    node_t* current      = jukebox->uiItems[UI_TRACK].cur;
    bool hadSelection    = current != NULL;
    int64_t curSelection = 0;
    if (hadSelection)
    {
        curSelection = jukeboxListValueToIndex(current->val);
    }
    jukebox->uiItems[UI_TRACK].cur = NULL;
    clear(jukebox->uiItems[UI_TRACK].options);
    // UI_TRACK includes tracks depending on the UI_MODE cur and UI_CATEGORY cur and whether the track is music or sfx
    int64_t guid         = 0; // globally unique identifier for tracks
    int64_t selectedMode = jukeboxListValueToIndex(jukebox->uiItems[UI_MODE].cur->val);
    int64_t category     = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
    for (int i = 0; i < ARRAY_SIZE(modes); i++)
    {
        for (int j = 0; j < modes[i].numTracks; j++)
        {
            if ((ARRAY_SIZE(modes) == selectedMode || i == selectedMode)
                && (str_all == categories[category]
                    || (str_music == categories[category] && modes[i].hasMusic && jukeboxIsBgm(guid))
                    || (str_sfx == categories[category] && modes[i].hasSfx && !jukeboxIsBgm(guid))))
            {
                push(jukebox->uiItems[UI_TRACK].options, jukeboxIndexToListValue(guid));
            }
            guid++;
        }
    }

    if (hadSelection)
    {
        node_t* curNode = jukebox->uiItems[UI_TRACK].options->first;
        while (curNode)
        {
            if (curSelection == jukeboxListValueToIndex(curNode->val))
            {
                jukebox->uiItems[UI_TRACK].cur = curNode;
                return;
            }
            curNode = curNode->next;
        }
    }

    jukebox->uiItems[UI_TRACK].cur = jukebox->uiItems[UI_TRACK].options->first;
}

/**
 * @brief Button callback function
 *
 * @param evt The button event that occurred
 */
static void jukeboxButtonCallback(buttonEvt_t* evt)
{
    if (!evt->down)
    {
        return;
    }

    if (!jukebox->isPlaying)
    {
        // Top and bottom of menu wrap around
        if (PB_DOWN == evt->button)
        {
            if (jukebox->uiItems[UI_ITEM].cur->next)
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].cur->next;
            }
            else
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->first->next;
            }
        }
        if (PB_UP == evt->button)
        {
            if (!jukebox->uiItems[UI_ITEM].cur->prev
                || jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val) == UI_PLAYBACK)
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].options->last;
            }
            else
            {
                jukebox->uiItems[UI_ITEM].cur = jukebox->uiItems[UI_ITEM].cur->prev;
            }
        }
        // Left and right on the current menu item also wraps around
        int64_t curItem = jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val);
        if (PB_LEFT == evt->button)
        {
            if (jukebox->uiItems[curItem].cur->prev)
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].cur->prev;
            }
            else
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].options->last;
            }
        }
        else if (PB_RIGHT == evt->button)
        {
            if (jukebox->uiItems[curItem].cur->next)
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].cur->next;
            }
            else
            {
                jukebox->uiItems[curItem].cur = jukebox->uiItems[curItem].options->first;
            }
        }
        if ((PB_LEFT == evt->button || PB_RIGHT == evt->button))
        {
            if (curItem == UI_CATEGORY)
            {
                rebuildUI_Modes();
                rebuildUI_Tracks();
            }
            else if (curItem == UI_MODE)
            {
                rebuildUI_Tracks();
            }
        }
        if (PB_A == evt->button)
        {
            if (PLAYBACK_SHUFFLE == jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val))
            {
                FisherYatesShuffle();
            }
            jukeboxPlayCurrentTrack();
            jukebox->isPlaying = true;
        }
        if (PB_B == evt->button)
        {
            switchToSwadgeMode(&mainMenuMode);
            jukebox->isPlaying = false;
        }
    }
    else
    {
        if (PB_A == evt->button) // stop
        {
            globalMidiPlayerStop(true);
            jukebox->isPlaying = false;
        }
        if (PB_B == evt->button) // skip
        {
            globalMidiPlayerStop(true);
            jukeboxTrackDoneCb();
        }
    }
}

/**
 * @brief Get the track name for a given track guid
 *
 * @param guid Globally Unique Identifier of the track
 */
static const char* jukeboxGetTrackNameFromGuid(int64_t guid)
{
    int64_t trackIdx = guid;
    int mode         = 0;
    while (trackIdx >= modes[mode].numTracks)
    {
        trackIdx -= modes[mode].numTracks;
        mode++;
    }
    return modes[mode].tracks[trackIdx].name;
}

/**
 * @brief Get the mode name for a given track guid
 *
 * @param guid Globally Unique Identifier of the track
 */
static const char* jukeboxGetModeNameFromGuid(int64_t guid)
{
    int64_t trackIdx = guid;
    int mode         = 0;
    while (trackIdx >= modes[mode].numTracks)
    {
        trackIdx -= modes[mode].numTracks;
        mode++;
    }
    return modes[mode].name;
}

/**
 * @brief Get whether the track is BGM or SFX
 *
 * @param guid Globally Unique Identifier of the track
 */
static bool jukeboxIsBgm(int64_t guid)
{
    int64_t trackIdx = guid;
    int mode         = 0;
    while (trackIdx >= modes[mode].numTracks)
    {
        trackIdx -= modes[mode].numTracks;
        mode++;
    }
    if (modes[mode].hasMusic && !modes[mode].hasSfx)
    {
        return true;
    }
    if (!modes[mode].hasMusic && modes[mode].hasSfx)
    {
        return false;
    }
    return modes[mode].sfxStartIdx > trackIdx;
}

static int64_t jukeboxGetCurrentTrackGuid(void)
{
    return jukeboxListValueToIndex(jukebox->uiItems[UI_TRACK].cur->val);
}

static void jukeboxPlayCurrentTrack(void)
{
    int64_t guid = jukeboxGetCurrentTrackGuid();
    portableDanceNext(jukebox->portableDances);
    globalMidiPlayerPlaySongCb(&jukebox->midis[guid], jukeboxIsBgm(guid), jukeboxTrackDoneCb);
    midiGmOn(globalMidiPlayerGet(jukeboxIsBgm(guid)));
}

/**
 * @brief Update the display by drawing the current state of affairs
 *
 * @param elapsedUs The time since this was last called
 */
static void jukeboxMainLoop(int64_t elapsedUs)
{
    buttonEvt_t evt = {0};
    while (checkButtonQueueWrapper(&evt))
    {
        jukeboxButtonCallback(&evt);
        jukebox->buttonState = evt.state;
    }

    if (jukebox->isPlaying)
    {
        portableDanceMainLoop(jukebox->portableDances, elapsedUs);
    }

    // Plot background decorations (music notes)
    bool spawnDecoration = false;
    jukebox->usSinceLastDecoration += elapsedUs;

    if (jukebox->usSinceLastDecoration >= jukebox->usBetweenDecorations)
    {
        spawnDecoration = true;

        if (jukebox->isPlaying)
        {
            jukebox->usBetweenDecorations
                = MIN_DECORATION_DELAY_US_PLAYING
                  + (esp_random() % (MAX_DECORATION_DELAY_US_PLAYING - MIN_DECORATION_DELAY_US_PLAYING));
        }
        else
        {
            jukebox->usBetweenDecorations
                = MIN_DECORATION_DELAY_US_PAUSED
                  + (esp_random() % (MAX_DECORATION_DELAY_US_PAUSED - MIN_DECORATION_DELAY_US_PAUSED));
        }
    }

    for (uint8_t i = 0; i < MAX_DECORATIONS_ON_SCREEN; i++)
    {
        jukeboxDecoration_t* decoration = &jukebox->decorations[i];
        bool spawnedDecoration          = false;
        if (spawnDecoration && decoration->graphic == 0)
        {
            uint8_t index       = esp_random() % ARRAY_SIZE(noteGraphics);
            decoration->graphic = &jukebox->noteGraphics[index];
            decoration->x       = (int32_t)(esp_random() % TFT_WIDTH) - (decoration->graphic->w / 2);
            decoration->y       = TFT_HEIGHT - 1;
            decoration->rotateDeg
                = (int32_t)(esp_random() % (MAX_DECORATION_ROTATE_DEG * 2 + 1)) - MAX_DECORATION_ROTATE_DEG;

            if (jukeboxIsDecorationUpsideDownable(noteGraphics[index]) && (esp_random() % 4) == 0)
            {
                decoration->rotateDeg += 180;
            }

            if (decoration->rotateDeg < 0)
            {
                decoration->rotateDeg += 360;
            }

            if (jukebox->isPlaying)
            {
                decoration->speed
                    = MIN_DECORATION_SPEED_PLAYING
                      + (esp_random() % (MAX_DECORATION_SPEED_PLAYING - MIN_DECORATION_SPEED_PLAYING + 1));
            }
            else
            {
                decoration->speed = MIN_DECORATION_SPEED_PAUSED
                                    + (esp_random() % (MAX_DECORATION_SPEED_PAUSED - MIN_DECORATION_SPEED_PAUSED + 1));
            }
            jukebox->usSinceLastDecoration = 0;
            spawnDecoration                = false;
            spawnedDecoration              = true;
        }

        if (decoration->graphic != 0)
        {
            if (!spawnedDecoration)
            {
                decoration->y -= decoration->speed * (elapsedUs / 1000000.0);
            }

            drawWsg(decoration->graphic, decoration->x, round(decoration->y), false, false, decoration->rotateDeg);

            if (decoration->y < -decoration->graphic->h)
            {
                decoration->graphic   = 0;
                decoration->x         = 0;
                decoration->y         = 0;
                decoration->rotateDeg = 0;
                decoration->speed     = 0;
            }
        }
    }

    // Plot jukebox sprite
    int16_t spriteWidth = jukebox->jukeboxSprite.w;
    drawWsgSimple(&jukebox->jukeboxSprite, (TFT_WIDTH - spriteWidth) / 2,
                  TFT_HEIGHT - jukebox->jukeboxSprite.h - JUKEBOX_SPRITE_Y_OFFSET);

    char str[100];
    if (!jukebox->isPlaying)
    {
        // Draw the menu text
        int64_t selectedItem     = jukeboxListValueToIndex(jukebox->uiItems[UI_ITEM].cur->val);
        int64_t selectedPlayback = jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val);
        int64_t selectedCategory = jukeboxListValueToIndex(jukebox->uiItems[UI_CATEGORY].cur->val);
        int64_t selectedMode     = jukeboxListValueToIndex(jukebox->uiItems[UI_MODE].cur->val);
        snprintf(str, sizeof(str), "%s %s\n", str_playback, playbacks[selectedPlayback]);
        int16_t x = CORNER_OFFSET;
        int16_t y = CORNER_OFFSET + 5;
        drawWsgSimple(&jukebox->buttonWsgs[4 + ((jukebox->buttonState & PB_UP) != 0)], (TFT_WIDTH >> 1) - 7, 2);
        int16_t boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
        drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_PLAYBACK ? c555 : c444, str, &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 30);
        if (selectedItem == UI_PLAYBACK)
        {
            // Left, Right, Up, Down
            drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                          (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
            drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                          (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
        }
        snprintf(str, sizeof(str), "%s %s\n", str_category, categories[selectedCategory]);
        x        = CORNER_OFFSET;
        y        = CORNER_OFFSET + 35;
        boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
        drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_CATEGORY ? c555 : c444, str, &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 60);
        if (!jukebox->isPlaying && selectedItem == UI_CATEGORY)
        {
            drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                          (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
            drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                          (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
        }
        if (selectedMode == ARRAY_SIZE(modes))
        {
            snprintf(str, sizeof(str), "%s ALL\n", str_mode);
        }
        else
        {
            const char* modeName
                = modes[selectedMode].mode ? modes[selectedMode].mode->modeName : modes[selectedMode].name;
            snprintf(str, sizeof(str), "%s %s\n", str_mode, modeName);
        }
        x        = CORNER_OFFSET;
        y        = CORNER_OFFSET + 65;
        boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 25);
        drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_MODE ? c555 : c444, str, &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 90);
        if (selectedItem == UI_MODE)
        {
            drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                          (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, y - 15);
            drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                          (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, y - 15);
        }
        snprintf(str, sizeof(str), "%s %s\n", str_track, jukeboxGetTrackNameFromGuid(jukeboxGetCurrentTrackGuid()));
        x        = CORNER_OFFSET;
        y        = CORNER_OFFSET + 95;
        boxWidth = textWordWrapWidth(&jukebox->radiostars, str, TFT_WIDTH - CORNER_OFFSET * 2, 60);
        drawTextWordWrapCentered(&jukebox->radiostars, selectedItem == UI_TRACK ? c555 : c444, str, &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 155);
        if (selectedItem == UI_TRACK)
        {
            drawWsgSimple(&jukebox->buttonWsgs[0 + ((jukebox->buttonState & PB_LEFT) != 0)],
                          (TFT_WIDTH >> 1) - (boxWidth >> 1) - 20, CORNER_OFFSET + 93);
            drawWsgSimple(&jukebox->buttonWsgs[2 + ((jukebox->buttonState & PB_RIGHT) != 0)],
                          (TFT_WIDTH >> 1) + (boxWidth >> 1) + 4, CORNER_OFFSET + 93);
            // drawWsgSimple(&jukebox->buttonWsgs[4 + ((jukebox->buttonState & PB_UP) != 0)],
            //               (TFT_WIDTH >> 1) - 7, y - 30);
        }
        drawWsgSimple(&jukebox->buttonWsgs[6 + ((jukebox->buttonState & PB_DOWN) != 0)], (TFT_WIDTH >> 1) - 7, y + 5);
    }
    else
    {
        int16_t x = CORNER_OFFSET;
        int16_t y = CORNER_OFFSET + 30;
        drawTextWordWrapCentered(&jukebox->radiostars, c555, "NOW PLAYING:", &x, &y, TFT_WIDTH - CORNER_OFFSET,
                                 CORNER_OFFSET + 85);

        int64_t guid = jukeboxGetCurrentTrackGuid();
        x            = CORNER_OFFSET;
        y            = CORNER_OFFSET + 60;
        drawTextWordWrapCentered(&jukebox->radiostars, c534, jukeboxGetModeNameFromGuid(guid), &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 85);

        x = CORNER_OFFSET;
        y = CORNER_OFFSET + 90;
        drawTextWordWrapCentered(&jukebox->radiostars, c435, jukeboxGetTrackNameFromGuid(guid), &x, &y,
                                 TFT_WIDTH - CORNER_OFFSET, CORNER_OFFSET + 115);
    }

    // Draw A text (play or stop)
    int16_t x = 210;
    int16_t y = 160;
    drawWsgSimple(&jukebox->buttonWsgs[8] + ((jukebox->buttonState & PB_A) != 0), x, y);
    x -= 35;
    y += 35;
    const char* btnText = jukebox->isPlaying ? str_stop : str_start;
    drawTextWordWrapCentered(&jukebox->radiostars, c555, btnText, &x, &y, x + 100, 240);

    jukeboxPlayback_t playback = (jukeboxPlayback_t)jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val);
    if (!jukebox->isPlaying || PLAYBACK_SHUFFLE == playback || PLAYBACK_AUTOPLAY == playback)
    {
        // Draw B text (skip)
        x = 40;
        y = 160;
        drawWsgSimple(&jukebox->buttonWsgs[10] + ((jukebox->buttonState & PB_B) != 0), x, y);
        x -= 35;
        y += 35;
        btnText = jukebox->isPlaying ? str_skip : str_exit;
        drawTextWordWrapCentered(&jukebox->radiostars, c555, btnText, &x, &y, x + 100, 240);
    }

#ifdef SW_VOL_CONTROL
    // Warn the user that the swadge is muted, if that's the case
    if (getBgmVolumeSetting() == getBgmVolumeSettingBounds()->min)
    {
        drawText(&jukebox->radiostars, c551, str_bgm_muted,
                 (TFT_WIDTH - textWidth(&jukebox->radiostars, str_bgm_muted)) / 2, TFT_HEIGHT / 2);
    }
    else if (getSfxVolumeSetting() == getSfxVolumeSettingBounds()->min)
    {
        drawText(&jukebox->radiostars, c551, str_sfx_muted,
                 (TFT_WIDTH - textWidth(&jukebox->radiostars, str_sfx_muted)) / 2, TFT_HEIGHT / 2);
    }
#endif
}

/**
 * @brief Draw a portion of the background when requested
 *
 * @param x The X offset to draw
 * @param y The Y offset to draw
 * @param w The width to draw
 * @param h The height to draw
 * @param up The current number of the update call
 * @param upNum The total number of update calls for this frame
 */
static void jukeboxBackgroundDrawCb(int16_t x, int16_t y, int16_t w, int16_t h, int16_t up, int16_t upNum)
{
    fillDisplayArea(x, y, x + w, y + h, c303);
}

/**
 * @brief Callback after a song is done playing. Handles looping
 */
static void jukeboxTrackDoneCb(void)
{
    jukeboxPlayback_t playback = (jukeboxPlayback_t)jukeboxListValueToIndex(jukebox->uiItems[UI_PLAYBACK].cur->val);
    if (!jukebox->playingSilence && (PLAYBACK_AUTOPLAY == playback || PLAYBACK_SHUFFLE == playback))
    {
        jukebox->playingSilence = true;
        globalMidiPlayerPlaySongCb(&jukebox->silence, 0, jukeboxTrackDoneCb);
        return;
    }

    midiPlayerReset(globalMidiPlayerGet(MIDI_BGM));
    midiGmOn(globalMidiPlayerGet(MIDI_BGM));
    midiPlayerReset(globalMidiPlayerGet(MIDI_SFX));
    midiGmOn(globalMidiPlayerGet(MIDI_SFX));

    jukebox->playingSilence = false;

    switch (playback)
    {
        case PLAYBACK_ONCE:
        {
            jukebox->isPlaying = false;
            break;
        }
        case PLAYBACK_AUTOPLAY:
        {
            jukebox->uiItems[UI_TRACK].cur
                = getNextWraparound(jukebox->uiItems[UI_TRACK].options, jukebox->uiItems[UI_TRACK].cur);
            jukeboxPlayCurrentTrack();
            break;
        }
        case PLAYBACK_SHUFFLE:
        {
            if (jukebox->uiItems[UI_TRACK].cur->next)
            {
                jukebox->uiItems[UI_TRACK].cur = jukebox->uiItems[UI_TRACK].cur->next;
                jukeboxPlayCurrentTrack();
            }
            else
            {
                // unshuffles the tracks
                rebuildUI_Tracks();
                jukebox->isPlaying = false;
            }
            break;
        }
        case PLAYBACK_LOOP:
        {
            jukeboxPlayCurrentTrack();
            break;
        }
        case PLAYBACK_COUNT:
        default:
        {
            ESP_LOGE("jukebox", "Invalid playback option: %d", playback);
            jukebox->isPlaying = false;
            break;
        }
    }
}

/**
 * @brief Load all MIDIs referenced by the Modes
 *
 * @param categoryArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @return A 2D array of loaded MIDIs aligned to the Modes and their songs
 */
static midiFile_t* jukeboxLoadModes(const jukeboxMode_t* modeArray, uint8_t numModes)
{
    int guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        guid += modeArray[modeIdx].numTracks;
    }
    // Allocate an array of pointers, one for each category
    midiFile_t* loadedMidis = heap_caps_calloc(guid, sizeof(midiFile_t), MALLOC_CAP_SPIRAM);

    guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        for (int trackIdx = 0; trackIdx < modeArray[modeIdx].numTracks; trackIdx++)
        {
            // Load it
            loadMidiFile(modeArray[modeIdx].tracks[trackIdx].fIdx, &loadedMidis[guid], true);
            guid++;
        }
    }
    return loadedMidis;
}

/**
 * @brief Free all loaded MIDIs
 *
 * @param modeArray A list of Modes, for reference
 * @param numModes The number of Modes, for reference
 * @param midis A 2D array of MIDIs to free
 */
static void jukeboxFreeModes(const jukeboxMode_t* modeArray, uint8_t numModes, midiFile_t* midis)
{
    int guid = 0;
    for (int modeIdx = 0; modeIdx < numModes; modeIdx++)
    {
        for (int trackIdx = 0; trackIdx < modeArray[modeIdx].numTracks; trackIdx++)
        {
            unloadMidiFile(&midis[guid]);
            guid++;
        }
    }
    heap_caps_free(midis);
}

/**
 * @brief Return if a graphic can be rotated 180 degrees
 *
 * @param i The index of the graphic
 * @return true if it can be flipped, false if it can't
 */
static bool jukeboxIsDecorationUpsideDownable(cnfsFileIdx_t i)
{
    switch (i)
    {
        default:
        case F_CLEF_WSG:
        case TREBLE_CLEF_WSG:
        {
            return false;
        }
        case QUAVER_WSG:
        case DOUBLE_QUAVER_WSG:
        case HALF_NOTE_WSG:
        case TAILLESS_QUAVER_WSG:
        case TWO_TAIL_QUAVER_WSG:
        case WHOLE_NOTE_WSG:
        {
            return true;
        }
    }
}
