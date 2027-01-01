//==============================================================================
// Includes
//==============================================================================

#include "modeIncludeList.h"

//==============================================================================
// Variables
//==============================================================================

/*
 Quickly regenerate with:
   grep -hirE '^extern swadgeMode_t (.*);' main/modes/ | awk '{print $3}' \
     | sed -E 's/(.*);/\&\1,/g' | grep -v quickSettings | sort
*/

/// @brief Add swadgeMode_t pointers to this struct to include them in emulator and main menu
swadgeMode_t* const allSwadgeModes[] = {
    &accelTestMode,    &beancatchMode,      &bombadeetleMode,     &canvasTestMode, &clockMode,       &colorchordMode,
    &danceMode,        &factoryTestMode,    &fairyCollectionMode, &gamepadMode,    &gossipStoneMode, &gottaGoMode,
    &heyListenMode,    &highScoreTestMode,  &introMode,           &jukeboxMode,    &keebTestMode,    &mainMenuMode,
    &modeCh32v003test, &modeCredits,        &nameTestMode,        &rayMode,        &roboRunnerMode,  &secretCharityMode,
    &swadgeBlastMode,  &swadgePassTestMode, &synthMode,           &tCaseMode,      &thereminMode,    &touchTestMode,
    &trophyTestMode,   &tunernomeMode,
};

//==============================================================================
// Functions
//==============================================================================

int modeListGetCount()
{
    return ARRAY_SIZE(allSwadgeModes);
}

void modeListSetMenu(menu_t* menu)
{
    // Games sub menu
    menu = startSubMenu(menu, "Games");
    addSingleItemToMenu(menu, rayMode.modeName);
    addSingleItemToMenu(menu, bombadeetleMode.modeName);
    addSingleItemToMenu(menu, gossipStoneMode.modeName);
    addSingleItemToMenu(menu, beancatchMode.modeName);
    addSingleItemToMenu(menu, gottaGoMode.modeName);
    menu = endSubMenu(menu);

    // Music sub menu
    menu = startSubMenu(menu, "Music");
    addSingleItemToMenu(menu, colorchordMode.modeName);
    addSingleItemToMenu(menu, jukeboxMode.modeName);
    addSingleItemToMenu(menu, thereminMode.modeName);
    addSingleItemToMenu(menu, tunernomeMode.modeName);
    menu = endSubMenu(menu);

    // Utilities sub menu
    menu = startSubMenu(menu, "Utilities");

    addSingleItemToMenu(menu, heyListenMode.modeName);
    addSingleItemToMenu(menu, secretCharityMode.modeName);
    addSingleItemToMenu(menu, tCaseMode.modeName);
    addSingleItemToMenu(menu, danceMode.modeName);
    addSingleItemToMenu(menu, clockMode.modeName);
    addSingleItemToMenu(menu, gamepadMode.modeName);
    addSingleItemToMenu(menu, introMode.modeName);
    addSingleItemToMenu(menu, modeCredits.modeName);

    menu = endSubMenu(menu);

    // Swadgepass
    menu = startSubMenu(menu, "SwadgePass");
    addSingleItemToMenu(menu, fairyCollectionMode.modeName);
    menu = endSubMenu(menu);
}

void modeListAddSecretMenuModes(menu_t* menu)
{
    addSingleItemToMenu(menu, synthMode.modeName);
    addSingleItemToMenu(menu, factoryTestMode.modeName);
    addSingleItemToMenu(menu, highScoreTestMode.modeName);
    addSingleItemToMenu(menu, keebTestMode.modeName);
    addSingleItemToMenu(menu, accelTestMode.modeName);
    addSingleItemToMenu(menu, touchTestMode.modeName);
    addSingleItemToMenu(menu, swadgePassTestMode.modeName);
    addSingleItemToMenu(menu, trophyTestMode.modeName);
    addSingleItemToMenu(menu, nameTestMode.modeName);
    addSingleItemToMenu(menu, canvasTestMode.modeName);
    addSingleItemToMenu(menu, roboRunnerMode.modeName);
    addSingleItemToMenu(menu, swadgeBlastMode.modeName);
    addSingleItemToMenu(menu, modeCh32v003test.modeName);
}

int32_t getModeIdx(const swadgeMode_t* mode)
{
    for (uint32_t idx = 0; idx < ARRAY_SIZE(allSwadgeModes); idx++)
    {
        if (allSwadgeModes[idx] == mode)
        {
            return idx;
        }
    }
    return -1;
}
