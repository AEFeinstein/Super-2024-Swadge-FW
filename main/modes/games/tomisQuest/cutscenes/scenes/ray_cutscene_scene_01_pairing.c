#include <string.h>
#include "ray_cutscene_scene_01_pairing.h"

const char PAIRING_SCENE_TITLE[] = "PAIRING_SCENE";

/**
 * @brief Callback to remove fairies from the map
 */
static void removeFairies(void)
{
    // Delete all NPCs in this map
    ray_t* ray = getRayState();
    while (ray->enemies.length)
    {
        rayEnemy_t* enemy = pop(&ray->enemies);
        if (enemy->state)
        {
            heap_caps_free(enemy->state);
        }
        heap_caps_free(enemy);
    }
}

/**
 * @brief Callback to mark this scene as viewed
 */
static void endScene(void)
{
    getRayState()->p.cutsceneViewed |= TQS_PAIRING;
}

/**
 * @brief Initialize a cutscene based on the cutscene scene title
 *
 * @param ray the entire game state
 * @param cutscene The cutscene to initialize
 * @param title The title of the cutscene to initialize. May or may not match this cutscene
 * @return true if the cutscene was initialized, false if it wasn't
 */
bool initCutscenePairing(ray_t* ray, cutscene_t* cutscene, const char* title)
{
    if (0 == strcmp(title, PAIRING_SCENE_TITLE))
    {
        // If the cutscene was already viewed, don't bother
        if (ray->p.cutsceneViewed & TQS_PAIRING)
        {
            return true;
        }

        // Initialize Styles

#define CS_STYLE_NARRATOR (CS_STYLE_HYUT + 1)
        addCutsceneStyleNarrator(cutscene);

#define CS_STYLE_KAITIE (CS_STYLE_NARRATOR + 1)
        addCutsceneStyleKaitie(cutscene);

#define CS_STYLE_SABLE (CS_STYLE_KAITIE + 1)
        addCutsceneStyleSable(cutscene);

#define CS_STYLE_BEAN (CS_STYLE_SABLE + 1)
        addCutsceneStyleBean(cutscene);

#define CS_STYLE_DACC (CS_STYLE_BEAN + 1)
        addCutsceneStyleDacc(cutscene);

#define CS_STYLE_KIKI (CS_STYLE_DACC + 1)
        addCutsceneStyleKiki(cutscene);

        // Bouba not in this scene

#define CS_STYLE_TREE (CS_STYLE_KIKI + 1)
        addCutsceneStyleGreatDejayTree(cutscene);

        // clang-format off

        // Initialize lines

        addCutsceneLine(cutscene, CS_STYLE_KAITIE, "Oooh! I like that one! She's got such cool style!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_SABLE, "That one looks like a good swimmer...", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_BEAN, "Hmm...that one's probably too young. They've got a few years before they can leave home.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Let me see!", false, TOMI_CALM, NULL);
        addCutsceneLine(cutscene, CS_STYLE_DACC, "Woah, look! That one's carrying an ocarina!! I want to bond with them!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_KIKI, "Real great selection this time!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Ooh - Let me see!!", false, TOMI_CALM, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "(They won't let me through! I better SING to get their attention.)", false, TOMI_ANGRY, NULL);
        // Note: input instructions (sing)
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "Hold 'A' to enter SING mode, then tap the zones on the touch strips to sing notes!", false, 0, NULL);

        // [as the player presses A, instead of singing...]

        addCutsceneLine(cutscene, CS_STYLE_TOMI, "(On second thought, no... Nobody wants to hear that. I'll just wait for an opening.)", false, TOMI_EMBARRASSED, NULL);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "Suddenly, the bushes parted, and the children saw the group of fairies for the first time. The voice of the Great DeJay tree echoed through the woods.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TREE, "Children of Gaylordia, choose wisely... your fairies stand before you.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_SABLE, "Pick me!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_BEAN, "Pick me!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_KIKI, "Pick me!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "(Oh man, no one can see me! I definitely better SING now.)", false, TOMI_PLEADING, NULL);

        // [as the player presses A, instead of singing...]

        addCutsceneLine(cutscene, CS_STYLE_TOMI, "(... Ehh, no. I'd better not annoy them. I'm sure everything will be fine.)", false, TOMI_EMBARRASSED, NULL);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "One by one, each fairy paired with a child. And Tomi was left alone.", false, 0, removeFairies);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "...? There's no one left? Oh... okay. I guess there'll always be next time... right?", false, TOMI_SAD, endScene);

        // clang-format on

        return true;
    }
    else
    {
        return false;
    }
}
