#include <string.h>
#include "ray_cutscene_scene_12_fight_complete.h"
#include "ray_map.h"

/**
 * @brief Switch to Great Fairy Music after Waddledorf dies
 */
static void switchMusic(void)
{
    raySwapMapBgm(getRayState(), TQM_GREAT_FAIRIES_MID);
}

/**
 * @brief Callback to mark this scene as viewed
 */
static void endScene(void)
{
    ray_t* ray = getRayState();
    ray->p.cutsceneViewed |= TQS_FIGHT_COMPLETE;
    // Switch back to tomi and remove items
    ray->ps.isTomi                 = true;
    ray->p.i.haveEwiOfTime         = false;
    ray->p.i.haveBombs             = false;
    ray->p.i.haveJumpBoots         = false;
    ray->p.i.haveShield            = false;
    ray->p.i.haveBow               = false;
    ray->p.i.haveBoomerang         = false;
    ray->p.i.haveTurntables        = false;
    ray->p.i.haveDoriasLullabyD1   = false;
    ray->p.i.haveDoriasLullabyD3   = false;
    ray->p.i.haveMayorHouseTrigger = false;
    ray->p.i.haveShopHeartHolder   = false;
}

/**
 * @brief Initialize a cutscene based on the cutscene scene title
 *
 * @param ray The entire game state
 * @param cutscene The cutscene to initialize
 * @param title The title of the cutscene to initialize. May or may not match this cutscene
 * @return true if the cutscene was initialized, false if it wasn't
 */
bool initCutsceneFightComplete(ray_t* ray, cutscene_t* cutscene, const char* title)
{
    if (0 == strcmp(title, "FIGHT_COMPLETE_SCENE"))
    {
        // If the cutscene was already viewed, don't bother
        if (ray->p.cutsceneViewed & TQS_FIGHT_COMPLETE)
        {
            return true;
        }

        // First delete any lingering enemies (but not NPCs)
        node_t* eNode = ray->enemies.first;
        while (eNode)
        {
            node_t* nextNode  = eNode->next;
            rayEnemy_t* enemy = eNode->val;

            // Delete if not NPC
            switch (enemy->c.type)
            {
                default:
                case OBJ_ENEMY_NPC_CHO:
                case OBJ_ENEMY_NPC_DORIA:
                case OBJ_ENEMY_NPC_EMBER_DEMON:
                case OBJ_ENEMY_NPC_FAIRY_BARRY:
                case OBJ_ENEMY_NPC_FAIRY_BEAN:
                case OBJ_ENEMY_NPC_FAIRY_BOUBA:
                case OBJ_ENEMY_NPC_FAIRY_DACC:
                case OBJ_ENEMY_NPC_FAIRY_KAITIE:
                case OBJ_ENEMY_NPC_FAIRY_KIKI:
                case OBJ_ENEMY_NPC_FAIRY_SABLE:
                case OBJ_ENEMY_NPC_FAIRY_TOMI:
                case OBJ_ENEMY_NPC_FREDWARD:
                case OBJ_ENEMY_NPC_GREAT_DEJAY_TREE:
                case OBJ_ENEMY_NPC_HYUT:
                case OBJ_ENEMY_NPC_KING_DONUT:
                case OBJ_ENEMY_NPC_LOOT:
                case OBJ_ENEMY_NPC_MEGA_PULSE:
                case OBJ_ENEMY_NPC_THE_MAYOR:
                case OBJ_ENEMY_NPC_TRASH_MAN:
                {
                    break;
                }
                case OBJ_ENEMY_BANANAROK:
                case OBJ_ENEMY_BAT:
                case OBJ_ENEMY_BOX:
                case OBJ_ENEMY_CAMEL:
                case OBJ_ENEMY_ELEPHANT:
                case OBJ_ENEMY_GOOSE:
                case OBJ_ENEMY_HANK:
                case OBJ_ENEMY_NINJA:
                case OBJ_ENEMY_OWL:
                case OBJ_ENEMY_ROCKLION:
                case OBJ_ENEMY_SLIME:
                case OBJ_ENEMY_TARGET:
                case OBJ_ENEMY_TURTLE:
                {
                    if (enemy->state)
                    {
                        heap_caps_free(enemy->state);
                    }
                    heap_caps_free(removeEntry(&ray->enemies, eNode));
                    break;
                }
            }

            // Iterate
            eNode = nextNode;
        }

        // Initialize Styles

#define CS_STYLE_UNKN (CS_STYLE_HYUT + 1)
        addCutsceneStyleUnknown(cutscene);

#define CS_STYLE_NARRATOR (CS_STYLE_UNKN + 1)
        addCutsceneStyleNarrator(cutscene);

#define CS_STYLE_HANK (CS_STYLE_NARRATOR + 1)
        addCutsceneStyleHankW(cutscene);

        // clang-format off

        // Initialize lines

        addCutsceneLine(cutscene, CS_STYLE_HANK, "HUURRRGGGHH!!", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HYUT, "Hyaaaa!!", false, HYUT_YELLING, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HANK, "WHY? WHY MUST I BE CONSCRIPTED TO PERPETUATE THIS CHILDISH CHARADE?", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HANK, "HANK WADDLEDORF WILL HAVE HIS REVENGE! ONE DAY, I WILL EXTERMINATE ALL YOUR DESCENDANTS! YES! ... ONE DAY....", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HYUT, "Hyyyaaaaaa!", false, HYUT_NEUTRAL, NULL);
        addCutsceneLine(cutscene, CS_STYLE_NARRATOR, "Hank crumbles, leaving a stack of legal papers in his wake.", false, 0, switchMusic);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Man, what a jerk. Are you okay, HYUT?", false, TOMI_ANGRY, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HYUT, "Hyyyut!", false, HYUT_NEUTRAL, NULL);
        addCutsceneLine(cutscene, CS_STYLE_UNKN, "Well done, young fairy. The way forward is open.", false, 0, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "I can't believe it. I did it! I mean... we did it, HYUT!", false, TOMI_EMBARRASSED, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "We're finally going to meet the Great Fairies!", false, TOMI_FIREDUP, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HYUT, "HIYAAA!", false, HYUT_NEUTRAL, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Do I look ok? Ohmygosh, I ... I - I can't believe this is finally happening!!", false, TOMI_EMBARRASSED, NULL);
        addCutsceneLine(cutscene, CS_STYLE_HYUT, "HEEEYAAHH!", false, HYUT_YELLING, NULL);
        addCutsceneLine(cutscene, CS_STYLE_TOMI, "Stay close, Hyut... I can't believe it... It's really happening...", false, TOMI_EMBARRASSED, endScene);

        // clang-format on

        return true;
    }
    else
    {
        return false;
    }
}
