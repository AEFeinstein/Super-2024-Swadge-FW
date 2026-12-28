//==============================================================================
// Includes
//==============================================================================

#include "ray_pause.h"
#include "ray_tex_manager.h"
#include "ray_instrument.h"

//==============================================================================
// Function Declarations
//==============================================================================

static void rayPauseRenderLocalMap(ray_t* ray, uint32_t elapsedUs);
static void rayPauseRenderControls(ray_t* ray, uint32_t elapsedUs);
static void rayPauseRenderSong(ray_t* ray, uint32_t elapsedUs);
static void drawPlayerIndicator(ray_t* ray, int16_t cX, int16_t cY);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Show the pause menu
 *
 * @param ray The whole game state
 */
void rayShowPause(ray_t* ray)
{
    ray->instrumentAutoPlayIdx   = 0;
    ray->instrumentAutoPlayTimer = 0;
    raySwitchToScreen(RAY_PAUSE);
    globalMidiPlayerPauseAll();
}

/**
 * @brief Check buttons in the pause menu
 *
 * @param ray The whole game state
 */
void rayPauseCheckButtons(ray_t* ray)
{
    // Check the button queue
    buttonEvt_t evt;
    while (checkButtonQueueWrapper(&evt))
    {
        int32_t numScreens = RP_NUM_SCREENS;
        if (!ray->p.i.haveDoriasLullabyD1)
        {
            numScreens--;
        }

        // If A was pressed
        if (evt.down)
        {
            // Reset the instrument auto play
            ray->instrumentAutoPlayIdx   = 0;
            ray->instrumentAutoPlayTimer = 0;

            switch (evt.button)
            {
                case PB_UP:
                case PB_RIGHT:
                case PB_A:
                {
                    ray->pauseScreen++;
                    if (ray->pauseScreen < 0 || (ray->pauseScreen >= numScreens))
                    {
                        ray->pauseScreen = 0;
                    }
                    break;
                }
                case PB_DOWN:
                case PB_LEFT:
                case PB_B:
                {
                    // Switch between pause screens
                    ray->pauseScreen--;
                    if (ray->pauseScreen < 0 || (ray->pauseScreen >= numScreens))
                    {
                        ray->pauseScreen = numScreens - 1;
                    }
                    break;
                }
                case PB_START:
                {
                    // Pause over, return to game
                    raySwitchToScreen(RAY_GAME);
                    globalMidiPlayerResumeAll();
                    break;
                }
                default:
                case PB_SELECT:
                {
                    break;
                }
            }
        }
    }
}

/**
 * @brief Render the map on a pause menu
 *
 * @param ray The whole game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayPauseRender(ray_t* ray, uint32_t elapsedUs)
{
    // Clear to black first
    fillDisplayArea(0, 0, TFT_WIDTH, TFT_HEIGHT, c000);

    // Render based on the displayed screen
    switch (ray->pauseScreen)
    {
        default:
        case RP_LOCAL_MAP:
        {
            rayPauseRenderLocalMap(ray, elapsedUs);
            break;
        }
        case RP_CONTROLS_REMINDER:
        {
            rayPauseRenderControls(ray, elapsedUs);
            break;
        }
        case RP_SONG_REMINDER:
        {
            rayPauseRenderSong(ray, elapsedUs);
            break;
        }
    }

    if (ray->blink)
    {
#define TRIANGLE_OFFSET_X 20
#define TRIANGLE_OFFSET_Y 0
        drawTriangleOutlined(TFT_WIDTH - TRIANGLE_OFFSET_X - 16, TFT_HEIGHT - TRIANGLE_OFFSET_Y - 4,
                             TFT_WIDTH - TRIANGLE_OFFSET_X - 4, TFT_HEIGHT - TRIANGLE_OFFSET_Y - 10,
                             TFT_WIDTH - TRIANGLE_OFFSET_X - 16, TFT_HEIGHT - TRIANGLE_OFFSET_Y - 16, c100, c542);

        drawTriangleOutlined(TRIANGLE_OFFSET_X + 16, TFT_HEIGHT - TRIANGLE_OFFSET_Y - 4, TRIANGLE_OFFSET_X + 4,
                             TFT_HEIGHT - TRIANGLE_OFFSET_Y - 10, TRIANGLE_OFFSET_X + 16,
                             TFT_HEIGHT - TRIANGLE_OFFSET_Y - 16, c100, c542);
    }
}

/**
 * @brief Render the local map, a collection of tiles which are revealed as the player moves through the map
 *
 * @param ray The whole game state
 * @param elapsedUs The elapsed time since this function was last called
 */
static void rayPauseRenderLocalMap(ray_t* ray, uint32_t elapsedUs)
{
    font_t* font     = ray->renderer->menuFont;
    const char* name = getRayMapMetadata(ray->p.mapId)->name;
    int16_t tWidth   = textWidth(font, name);
    drawText(font, c555, name, (TFT_WIDTH - tWidth) / 2, 2);

    // Figure out the largest cell size to draw the whole map centered on the screen
    int16_t cellSizeW = TFT_WIDTH / ray->map.w;
    int16_t cellSizeH = (TFT_HEIGHT - (font->height + 4)) / ray->map.h;
    int16_t cellSize  = MIN(cellSizeW, cellSizeH);
    int16_t cellOffX  = (TFT_WIDTH - (ray->map.w * cellSize)) / 2;
    int16_t cellOffY  = (font->height + 4) + (((TFT_HEIGHT - (font->height + 4)) - (ray->map.h * cellSize)) / 2);

    // For each cell
    for (int16_t y = 0; y < ray->map.h; y++)
    {
        for (int16_t x = 0; x < ray->map.w; x++)
        {
            // If this cell was visited
            if (ray->map.visitedTiles[(y * ray->map.w) + x] > NOT_VISITED)
            {
                // Get the cell type and pick a color depending on the type
                rayMapCellType_t type = ray->map.tiles[x][y].type;
                paletteColor_t color  = c000;
                if (CELL_IS_TYPE(type, BG | WALL))
                {
                    // All walls are the same
                    color = c001;
                }
                else if (BG_DOOR_R_KEY_LOCKED == type)
                {
                    color = c500;
                }
                else if (BG_DOOR_G_KEY_LOCKED == type)
                {
                    color = c050;
                }
                else if (BG_DOOR_B_KEY_LOCKED == type)
                {
                    color = c005;
                }
                else if (BG_DOOR_K_KEY_LOCKED == type)
                {
                    color = c222;
                }
                else if (BG_DOOR_SCRIPT_LOCKED == type)
                {
                    color = c202;
                }
                else if (CELL_IS_TYPE(type, BG | DOOR))
                {
                    // Generic door
                    color = c444;
                }
                else if (CELL_IS_TYPE(type, BG | FLOOR))
                {
                    // Generic floor
                    color = c111;
                }

                // Draw a rectangle for this map cell
                fillDisplayArea(cellOffX + (x * cellSize),       //
                                cellOffY + (y * cellSize),       //
                                cellOffX + ((x + 1) * cellSize), //
                                cellOffY + ((y + 1) * cellSize), //
                                color);
            }
        }
    }

    // The player's location blinks, so draw it when appropriate
    int16_t cX = cellOffX + FROM_FX(cellSize * ray->p.posX);
    int16_t cY = cellOffY + FROM_FX(cellSize * ray->p.posY);
    drawPlayerIndicator(ray, cX, cY);
}

/**
 * @brief Render control hints on the pause menu
 *
 * @param ray The entire game state
 * @param elapsedUs The time since this was last called
 */
static void rayPauseRenderControls(ray_t* ray, uint32_t elapsedUs)
{
    font_t* f = ray->renderer->menuFont;

    // Draw title
    const char helpTitle[] = "Controls";
    int16_t tWidth         = textWidth(f, helpTitle);
    int16_t xTStart        = (TFT_WIDTH - tWidth) / 2;
    int16_t yTStart        = 5;
    drawText(f, c555, helpTitle, (TFT_WIDTH - tWidth) / 2, yTStart);

    int16_t lineY = yTStart + f->height;
    drawLineFast(xTStart, lineY, xTStart + tWidth, lineY, c555);

    int16_t xMargin = 3;
    int16_t xOff    = xMargin;
    int16_t yOff    = 30;
    int16_t xMax    = TFT_WIDTH - xOff;
    int16_t yMax    = TFT_HEIGHT;

    paletteColor_t colors[] = {c545, c554, c455};
    int16_t cIdx            = 0;

    // Always draw the instruction to sing
    xOff = 5;
    drawTextWordWrap(f, colors[cIdx], "Hold 'A' to start singing and tap zones on both touch strips sing!", &xOff,
                     &yOff, xMax, yMax);
    xOff = xMargin;
    yOff += f->height + 2;
    cIdx = (cIdx + 1) % ARRAY_SIZE(colors);

    // Draw other instructions based on obtained items
    if (ray->p.i.haveEwiOfTime)
    {
        drawTextWordWrap(f, colors[cIdx], "Tap 'A' to swing the Ewi of Time!", &xOff, &yOff, xMax, yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveJumpBoots)
    {
        drawTextWordWrap(f, colors[cIdx], "Tap 'B' to jump!", &xOff, &yOff, xMax, yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveBombs)
    {
        drawTextWordWrap(f, colors[cIdx], "Drag up on the right touch strip to set a bomb!", &xOff, &yOff, xMax, yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveBow)
    {
        drawTextWordWrap(f, colors[cIdx], "Pull down on the right touch strip to fire an arrow!", &xOff, &yOff, xMax,
                         yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveBoomerang)
    {
        drawTextWordWrap(f, colors[cIdx], "Tap on the right touch strip to throw a boomerang!", &xOff, &yOff, xMax,
                         yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveShield)
    {
        drawTextWordWrap(f, colors[cIdx], "Tap zones on the left touch strip for different color shields!", &xOff,
                         &yOff, xMax, yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
    if (ray->p.i.haveTurntables)
    {
        xOff = 11;
        drawTextWordWrap(f, colors[cIdx], "Slash turntables to play a DJ mini-game!", &xOff, &yOff, xMax, yMax);
        xOff = xMargin;
        yOff += f->height + 2;
        cIdx = (cIdx + 1) % ARRAY_SIZE(colors);
    }
}

/**
 * @brief Render a reminder how to play Doria's Lullaby
 *
 * @param ray The entire game state
 * @param elapsedUs The time since this was last called
 */
static void rayPauseRenderSong(ray_t* ray, uint32_t elapsedUs)
{
    // The notes in the song, with two rests at the end
    const int16_t songNotes[] = {0, 7, 4, 4, 0, 4, 5, 99, 99};

    // Advance once a second
    RUN_TIMER_EVERY(ray->instrumentAutoPlayTimer, 1000000, elapsedUs, {
        ray->instrumentAutoPlayIdx++;
        if (ray->instrumentAutoPlayIdx >= ARRAY_SIZE(songNotes))
        {
            ray->instrumentAutoPlayIdx = 0;
        }
    });

    // Draw blocks for the eight notes, four on each side
    const int16_t step = (TFT_HEIGHT / 4);

    int16_t xOff = step;
    int16_t yOff = (TFT_HEIGHT / 2) - ray->renderer->titleFont->height;
    drawTextWordWrapCentered(ray->renderer->titleFont, c555, str_lullaby, &xOff, &yOff, TFT_WIDTH - step, TFT_HEIGHT);

    // Draw notes
    drawWsgSimple(ray->lullaby_notes, (TFT_WIDTH - ray->lullaby_notes->w) / 2, 180);

    xOff = 0;
    yOff = 0;
    for (uint8_t i = 0; i < 8; i++)
    {
        // Either draw an outline or fill the box
        if (i == songNotes[ray->instrumentAutoPlayIdx])
        {
            fillDisplayArea(xOff, yOff, xOff + step, yOff + step, noteColors[i]);

            // Draw the index on top of the square
            char idxText[8] = {0};
            snprintf(idxText, sizeof(idxText) - 1, "%" PRIu32, ray->instrumentAutoPlayIdx + 1);
            const font_t* f = ray->renderer->titleFont;
            uint16_t tWidth = textWidth(f, idxText);
            // Invert the color for high contrast text
            paletteColor_t invColor = (noteColors[i] + (3) + (3 * 6) + (3 * 6 * 6)) % cTransparent;
            drawText(f, invColor, idxText, xOff + (step - tWidth) / 2, yOff + (step - f->height) / 2);
        }
        else
        {
            drawRect(xOff, yOff, xOff + step, yOff + step, noteColors[i]);
        }

        // Step down
        yOff += step;

        // If offscreen, shift right
        if (yOff >= TFT_HEIGHT)
        {
            yOff = 0;
            xOff = TFT_WIDTH - step;
        }
    }
}

/**
 * @brief Draw the blinking player indicator on the pause screen
 *
 * @param ray The entire game state
 * @param cX The X pixel to center on
 * @param cY The Y pixel to center on
 */
static void drawPlayerIndicator(ray_t* ray, int16_t cX, int16_t cY)
{
    if (ray->blink)
    {
        // Draw a circle for the player
        int16_t cR = 6;
        drawCircle(cX, cY, cR, c145);

        // Draw a line for the player's direction
        int16_t lineEndX = cX + FROM_FX(cR * ray->p.dirX);
        int16_t lineEndY = cY + FROM_FX(cR * ray->p.dirY);
        drawLine(cX, cY, lineEndX, lineEndY, c552, 0);
    }
}
