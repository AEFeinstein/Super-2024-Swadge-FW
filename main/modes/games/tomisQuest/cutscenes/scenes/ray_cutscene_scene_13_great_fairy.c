#include <string.h>
#include "ray_cutscene_scene_13_great_fairy.h"
#include "ray_map.h"

/**
 * @brief Callback to stop BGM
 */
static void stopBgm(void)
{
    globalMidiPlayerStop(false);
}

/**
 * @brief Callback to mark this scene as viewed
 */
static void endScene(void)
{
    raySwapMapBgm(getRayState(), TQM_DREAM_DENIED_MID);
    getRayState()->p.cutsceneViewed |= TQS_GREAT_FAIRY;
}

/**
 * @brief Initialize a cutscene based on the cutscene scene title
 *
 * @param ray The entire game state
 * @param cutscene The cutscene to initialize
 * @param title The title of the cutscene to initialize. May or may not match this cutscene
 * @return true if the cutscene was initialized, false if it wasn't
 */
bool initCutsceneGreatFairy(ray_t* ray, cutscene_t* cutscene, const char* title)
{
    if (0 == strcmp(title, "GREAT_FAIRY_SCENE"))
    {
        // If the cutscene was already viewed, don't bother
        if (ray->p.cutsceneViewed & TQS_GREAT_FAIRY)
        {
            return true;
        }

        // Switch to Great Fairy Music
        // TODO maybe after Waddledorf dies instead
        raySwapMapBgm(ray, TQM_GREAT_FAIRIES_MID);

        // Initialize Styles

#define CS_STYLE_UNKN (CS_STYLE_HYUT + 1)
        addCutsceneStyleUnknown(cutscene);

#define CS_STYLE_NARRATOR (CS_STYLE_UNKN + 1)
        addCutsceneStyleNarrator(cutscene);

#define CS_STYLE_GF (CS_STYLE_NARRATOR + 1)
        addCutsceneStyleGreatFairy(cutscene);

#define CS_STYLE_GFS (CS_STYLE_GF + 1)
        addCutsceneStyleGreatFairies(cutscene);

        // clang-format off

        // Initialize lines

        // [After entering the final room, the player is no longer controlling Hyut - just Tomi]
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Hyut? You there? Hello?", false, TOMI_SUSPICIOUS, NULL);
        addCutsceneLine(cutscene, CS_STYLE_UNKN, "Tomi... Tomi...", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "My name - they know my name!! I'm here! Great Fairies! I have conquered your trials! Please, show yourselves!", false, TOMI_FIREDUP, NULL);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "The Great Fairies flicker into view.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Yes!! Great Fairies! I knew it! The legends were true after all!", false, TOMI_FIREDUP, NULL);
        addCutsceneLine(cutscene, CS_STYLE_GFS, "You have done well, Tomi. You have conquered all the Trials we have set for you, and fulfilled the prophecy of the Great Fairies.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Yes, Great Fairies! I followed the prophecy exactly! The road was long, but I never gave up!", false, TOMI_FIREDUP, NULL);
        addCutsceneLine(cutscene, CS_STYLE_GFS, "We have noted your perseverance. Your completion of this trial brings honor to fairies everywhere.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Thank you!", false, TOMI_CALM, NULL);
        addCutsceneLine(cutscene, CS_STYLE_GFS, "Tomi...", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "...Yes?", false, TOMI_CALM, NULL);
        addCutsceneLine(cutscene, CS_STYLE_GFS, "Congratulations! Thank you for playing!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "...Uhhh, yeah?", false, TOMI_SUSPICIOUS, NULL);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "The Great Fairies start to flicker away.", false, 0, stopBgm);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "So, uhh, what happens now? Where are you going?", false, TOMI_SUSPICIOUS, deleteGreatFairies);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "The Fairies disappear.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Hello? Great Fairies?", false, TOMI_PLEADING, endScene);

        // clang-format on

        return true;
    }
    else
    {
        return false;
    }
}
