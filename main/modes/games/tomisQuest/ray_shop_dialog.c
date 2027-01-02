//==============================================================================
// Includes
//==============================================================================

#include "ray_player.h"
#include "ray_shop_dialog.h"
#include "dialogBox.h"
#include "ray_script.h"

//==============================================================================
// Defines
//==============================================================================

void rayShopDialogCb(const char* label);

static const char SHOP_TITLE[] = "Fredward's Shoppe";
static const char BUY[]        = "Buy";
static const char NO_THANKS[]  = "No Thanks";

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Show a dialog to buy an item or not
 *
 * @param ray The entire game state
 * @param icon The icon to show for the item
 * @param cost The cost of the item
 * @param type The type of item to buy
 */
void rayShowShopDialog(ray_t* ray, wsg_t* icon, uint32_t cost, rayMapCellType_t type)
{
    // Save shop parameters
    ray->shopCost = cost;
    ray->shopObj  = type;

    // Translate item to name
    const char* itemName = "Item";
    switch (type)
    {
        case OBJ_ITEM_BOMB:
        {
            itemName = "Bombs";
            break;
        }
        case OBJ_ITEM_HEART:
        {
            itemName = "Heart";
            break;
        }
        case OBJ_ITEM_HEART_CONTAINER:
        {
            itemName = "Heart Holder";
            break;
        }
        default:
        {
            break;
        }
    }

    // Build description string
    ray->shopDescription = heap_caps_calloc(128, sizeof(char), MALLOC_CAP_8BIT);
    snprintf(ray->shopDescription, 128, "Buy %s for %" PRIu32 " Stupees", itemName, cost);

    // Build the dialog
    ray->shopDialog = initDialogBox(SHOP_TITLE, ray->shopDescription, icon, rayShopDialogCb);

    // If the player can afford it, add the OK option
    if (ray->p.mpoints >= cost)
    {
        dialogBoxAddOption(ray->shopDialog, BUY, NULL, OPTHINT_OK);
    }
    // Always add the cancel option
    dialogBoxAddOption(ray->shopDialog, NO_THANKS, NULL, OPTHINT_CANCEL);

    // Lock button inputs for a moment
    ray->btnLockoutUs = RAY_BUTTON_LOCKOUT_US;

    // Show the dialog
    raySwitchToScreen(RAY_SHOP_DIALOG);
}

/**
 * @brief Check for button input while showing dialog and either show the next part of the dialog or return to the game
 * loop
 *
 * @param ray The entire game state
 */
void rayShopDialogCheckButtons(ray_t* ray)
{
    // Check the button queue
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        if (0 == ray->btnLockoutUs && NULL != ray->shopDialog)
        {
            dialogBoxButton(ray->shopDialog, &evt);
        }
    }
}

/**
 * @brief Render the current dialog box
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayShopDialogRender(ray_t* ray, uint32_t elapsedUs)
{
    drawDialogBox(ray->shopDialog, ray->renderer->titleFont, ray->renderer->menuFont, DIALOG_CENTER, DIALOG_CENTER,
                  TFT_WIDTH - 40, TFT_HEIGHT - 40, 8);
}

/**
 * @brief Callback function from the shop dialog. Either buys an item or cancels.
 *
 * @param label The choice the player made
 */
void rayShopDialogCb(const char* label)
{
    int32_t purchaseId = -1;
    ray_t* ray         = getRayState();
    if (label == BUY)
    {
        if (ray->p.mpoints >= ray->shopCost)
        {
            // Delete some scenery after purchase
            rayMapCellType_t toDelete = EMPTY;
            if (OBJ_ITEM_BOMB == ray->shopObj)
            {
                toDelete   = OBJ_SCENERY_SHOP_BOMB;
                purchaseId = 99;
            }
            else if (OBJ_ITEM_HEART_CONTAINER == ray->shopObj)
            {
                toDelete                     = OBJ_SCENERY_SHOP_HEART_CONTAINER;
                purchaseId                   = 98;
                ray->p.i.haveShopHeartHolder = true;
            }

            // If there's something to delete
            if (EMPTY != toDelete)
            {
                // Iterate
                node_t* sNode = ray->scenery.first;
                while (sNode)
                {
                    rayObjCommon_t* obj = sNode->val;
                    node_t* next        = sNode->next;

                    // Check type and delete
                    if (toDelete == obj->type)
                    {
                        obj->shouldDelete = true;
                    }

                    sNode = next;
                }
            }

            // Pay for the item
            ray->p.mpoints -= ray->shopCost;
            rayObjCommon_t item = {
                .type = ray->shopObj,
                .id   = purchaseId,
            };
            rayPlayerTouchItem(ray, &item, ray->p.mapId);

            // For Fredward's dialog
            ray->ps.itemPurchased = true;
        }
    }
    else if (label == NO_THANKS)
    {
        // Do nothing, just exit
    }

    // Option was selected, cleanup and return to game
    deinitDialogBox(ray->shopDialog);
    ray->shopDialog = NULL;
    heap_caps_free(ray->shopDescription);
    ray->shopDescription = NULL;
    raySwitchToScreen(RAY_GAME);

    // Check scripts
    if (purchaseId >= 0)
    {
        checkScriptGet(ray, purchaseId, NULL);
    }
}
