//==============================================================================
// Includes
//==============================================================================

#include <stdlib.h>
#include <stdio.h>
#include <esp_heap_caps.h>
#include <string.h>
#include "cutscene.h"
#include "esp_random.h"
#include "fs_wsg.h"
// #include "shapes.h"//uncomment to draw rects around text for debug
#include "macros.h"

//==============================================================================
// Function Prototypes
//==============================================================================

static void resetCutscene(cutscene_t* cutscene);
static void loadAndPlayCharacterSound(cutsceneStyle_t* style, cutscene_t* cutscene, uint8_t pitchIdx);
static void loadAndPlayRandomCharacterSound(cutsceneStyle_t* style, cutscene_t* cutscene);
static int randomInt(int lowerBoundInclusive, int upperBoundInclusive);
static uint8_t getRandomVariationFromStyle(cutsceneStyle_t* style);
static uint8_t getRandomVariationFromStyleIdx(cutscene_t* cutscene, uint8_t styleIdx);
static cutsceneStyle_t* getCurrentStyle(cutscene_t* cutscene);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Required to begin a cutscene.
 *
 * @param cbFunc A callback which is called when this cutscene concludes. Use it to unpause your game loop.
 * @param nextIconIdx The file index of the first of four frames of the nextIcon graphic or CNFS_NUM_FILES to not draw
 * an icon
 * @param soundBank 0 for general midi, 1 for MAGFest, 2 for MegaManX
 * @return cutscene_t* A pointer to the allocated and initialized cutscene
 */
cutscene_t* initCutscene(cutsceneCb cbFunc, cnfsFileIdx_t nextIconIdx, uint8_t soundBank)
{
    cutscene_t* cutscene = (cutscene_t*)heap_caps_calloc(1, sizeof(cutscene_t), MALLOC_CAP_SPIRAM);
    cutscene->cbFunc     = cbFunc;
    cutscene->soundBank  = soundBank;

    if (nextIconIdx < CNFS_NUM_FILES)
    {
        for (int i = 0; i < 4; i++)
        {
            cutscene->nextIcon[i] = heap_caps_calloc(1, sizeof(wsg_t), MALLOC_CAP_SPIRAM);
            loadWsg(nextIconIdx + i, cutscene->nextIcon[i], true);
        }
    }
    cutscene->xOffset                = 280; // default start value for antagonists.
    cutscene->nextIconAnimationTimer = 4;
    cutscene->bgm_headroom           = 0x4000;
    // default is C major scale pitches
    cutscene->songPitches[0] = 60;
    cutscene->songPitches[1] = 62;
    cutscene->songPitches[2] = 64;
    cutscene->songPitches[3] = 65;
    cutscene->songPitches[4] = 67;
    cutscene->songPitches[5] = 69;
    cutscene->songPitches[6] = 71;
    cutscene->songPitches[7] = 72;

    midiPlayer_t* player = globalMidiPlayerGet(MIDI_SFX);
    midiPlayerReset(player);
    midiPause(player, false);
    midiSetMasterVolume(player, MIDI_14BIT_MAX);
    midiSetMixLevel(player, MIDI_MIX_100);
    return cutscene;
}

/**
 * @brief For internal use only as the cutscene is ending. Gets the cutscene object ready to be used again.
 *
 * @param cutscene Pointer to the cutscene_t
 */
static void resetCutscene(cutscene_t* cutscene)
{
    cutscene->a_down     = false;
    cutscene->blinkTimer = 0;
    cutscene->isEnding   = false;
    while (cutscene->lines.first != NULL)
    {
        cutsceneLine_t* line = (cutsceneLine_t*)shift(&cutscene->lines);
        free(line->body);
    }
    cutscene->nextIconAnimationTimer = 4;
    cutscene->xOffset                = 280; // default start value for antagonists.
    cutscene->bgm_headroom           = 0x4000;

    midiPlayer_t* player = globalMidiPlayerGet(MIDI_SFX);
    midiSetMixLevel(player, MIDI_MIX_100);
    midiSetMasterVolume(player, cutscene->bgm_headroom);

    player = globalMidiPlayerGet(MIDI_BGM);
    midiSetMixLevel(player, MIDI_MIX_100);
    midiSetMasterVolume(player, cutscene->bgm_headroom);
}

/**
 * @brief For internal use only. Plays a character sound.
 *
 * @param style Helps determine the sound with many midi parameters.
 * @param cutscene Pointer to the cutscene_t
 * @param pitchIdx An index into the songPitches stored with the cutscene
 */
static void loadAndPlayCharacterSound(cutsceneStyle_t* style, cutscene_t* cutscene, uint8_t pitchIdx)
{
    cutscene->nextIconAnimationTimer = 4;
    // Copying and customizing the timbre should really only be done once
    memcpy(&cutscene->timbre, getTimbreForProgram(false, 2, style->instrument), sizeof(midiTimbre_t));

    cutscene->timbre.envelope.attackTime = 0;

    if (style->slowAttack)
    {
        cutscene->timbre.envelope.attackTime    = MS_TO_SAMPLES(250); // 600
        cutscene->timbre.envelope.attackTimeVel = (MS_TO_SAMPLES(500) << 8) / 127;
    }
    else
    {
        cutscene->timbre.envelope.attackTime    = 0;
        cutscene->timbre.envelope.attackTimeVel = 0;
    }

    // Using decay instead of release, with a sustain volume of 0, makes the note behave more like percussion
    // (no note off is necessary)
    // The control is set in increments of 10ms, so this is equivalent to setting release CC to 60
    cutscene->timbre.envelope.decayTime    = MS_TO_SAMPLES(250); // 600
    cutscene->timbre.envelope.decayTimeVel = (MS_TO_SAMPLES(style->noteLength) << 8) / 127;
    // Setting sustain volume to 0 means the note ends on its own after decay
    cutscene->timbre.envelope.sustainVol  = 0;
    cutscene->timbre.envelope.releaseTime = 0;
    // End timbre initialization stuff

    midiPlayer_t* player = globalMidiPlayerGet(MIDI_SFX);
    midiPause(player, false);

    // midiSetBank(player, 13, 2);

    midiSetMasterVolume(player, MIDI_14BIT_MAX); // max volume

    // Setting the channel to something > 15 means the note will not be affected by a song changing MIDI controls.
    soundNoteOn(player, 13, cutscene->songPitches[pitchIdx] + 12 * style->octaveOvset, 127, &cutscene->timbre, false);
}

/**
 * @brief For internal use only. Plays a pseudo-randomly pitched character sound.
 *
 * @param style Helps determine the sound with many midi parameters.
 * @param cutscene Pointer to the cutscene_t
 */
static void loadAndPlayRandomCharacterSound(cutsceneStyle_t* style, cutscene_t* cutscene)
{
    uint8_t pitchIdx = randomInt(0, 7);
    while (cutscene->songPitches[pitchIdx] == -1)
    {
        pitchIdx = randomInt(0, 7);
    }
    midiPlayerResetNewSong(globalMidiPlayerGet(MIDI_SFX));
    loadAndPlayCharacterSound(style, cutscene, pitchIdx);
}

/**
 * @brief Removes all styles. Unlikely to be used by anybody else since you add all your styles at the start of the
 * game.
 *
 * @param cutscene Pointer to the cutscene_t
 */
void removeAllStyles(cutscene_t* cutscene)
{
    while (cutscene->styles.first != NULL)
    {
        cutsceneStyle_t* style = (cutsceneStyle_t*)shift(&cutscene->styles);
        free(style->title);
    }
}

/**
 * @brief Adds a cutscene style to an internally managed list.
 *
 * @param cutscene Pointer to the cutscene_t
 * @param textColor The color to draw text
 * @param spriteIdx The file index of the first pose of a character
 * @param textBoxIdx The file index of the textbox sprite
 * @param title The text drawn for a character's name
 * @param numSpriteVariations The number of sprites/poses of this character
 * @param stageLeft If false then this character will slide on and off the right side of the screen. True for left side.
 * @param drawSprite If true, then the character pose is drawn. Use false to draw nothing.
 * @param drawTextbox If true, then the textbox sprite is drawn behind the text. Use false to draw just the text with no
 * textbox.
 */
void addCutsceneStyle(cutscene_t* cutscene, paletteColor_t textColor, cnfsFileIdx_t spriteIdx, cnfsFileIdx_t textBoxIdx,
                      char* title, uint8_t numSpriteVariations, bool stageLeft, bool drawSprite, bool drawTextbox)
{
    cutsceneStyle_t* style = (cutsceneStyle_t*)heap_caps_calloc(1, sizeof(cutsceneStyle_t), MALLOC_CAP_SPIRAM);
    style->title           = (char*)heap_caps_calloc(strlen(title) + 1, sizeof(char), MALLOC_CAP_SPIRAM);
    strcpy(style->title, title);
    style->textColor           = textColor;
    style->spriteIdx           = spriteIdx;
    style->textBoxIdx          = textBoxIdx;
    style->numSpriteVariations = numSpriteVariations;
    style->stageLeft           = stageLeft;
    style->drawSprite          = drawSprite;
    style->drawTextBox         = drawTextbox;
    // Set some default midi value based on the provided bank
    switch (cutscene->soundBank)
    {
        case 0: // general midi
        {
            style->instrument = 1; // grand piano
            break;
        }
        case 1: // magfest
        {
            style->instrument = 11; //"MAGFest Wave"
            break;
        }
        case 2: // Mega Man X
        {
            style->instrument = 82; // Synth Lead
            break;
        }
        default:
        {
            break;
        }
    }
    style->octaveOvset = 0;
    style->noteLength  = 250;
    style->slowAttack  = false;

    // push to tail
    push(&cutscene->styles, (void*)style);
}

/**
 * @brief Set the Midi Params object
 *
 * @param cutscene Pointer to the cutscene_t
 * @param styleIdx  An index into the styles list
 * @param instrument An instrument program #
 * @param octaveOvset The number of octaves to transpose the sounds up or down. Zero for no transposition.
 * @param noteLength Vaguely the note length, but not precisely.
 * @param slowAttack Set to true to make this character sound really loose. Set to false to sound snappy.
 */
void setMidiParams(cutscene_t* cutscene, uint8_t styleIdx, uint8_t instrument, int8_t octaveOvset, uint16_t noteLength,
                   bool slowAttack)
{
    cutsceneStyle_t* style = getAtIndex(&cutscene->styles, styleIdx);
    style->instrument      = instrument;
    style->octaveOvset     = octaveOvset;
    style->noteLength      = noteLength;
    style->slowAttack      = slowAttack;
}

/**
 * @brief Set the Song Pitches object
 *
 * @param cutscene Pointer to the cutscene_t
 * @param songPitches No less than four midi pitches and no more than 8 that may play well against other background
 * music. Any -1's will be ignored in the array.
 */
void setSongPitches(cutscene_t* cutscene, int16_t songPitches[8])
{
    for (int i = 0; i < 8; i++)
    {
        cutscene->songPitches[i] = songPitches[i];
    }
}

/**
 * @brief Adds a dialogue line to the cutscene
 *
 * @param cutscene Pointer to the cutscene
 * @param styleIdx Index into the styles list
 * @param body The dialogue text to draw
 * @param flipHorizontal true to flip the character pose horizontally
 * @param spriteVariation The specific pose sprite, counted up from the main pose sprite.
 * @param cbFunc A callback function to fire when A is pressed on this line. Leave NULL to fire nothing.
 */
void addCutsceneLine(cutscene_t* cutscene, uint8_t styleIdx, char* body, bool flipHorizontal, int8_t spriteVariation,
                     cutsceneCb cbFunc)
{
    insertCutsceneLineAfter(cutscene, NULL, styleIdx, body, flipHorizontal, spriteVariation, cbFunc);
}

/**
 * @brief Adds a dialogue line to the cutscene
 *
 * @param cutscene Pointer to the cutscene
 * @param priorLine The line to insert another line after, or NULL
 * @param styleIdx Index into the styles list
 * @param body The dialogue text to draw
 * @param flipHorizontal true to flip the character pose horizontally
 * @param spriteVariation The specific pose sprite, counted up from the main pose sprite.
 * @param cbFunc A callback function to fire when A is pressed on this line. Leave NULL to fire nothing.
 */
void insertCutsceneLineAfter(cutscene_t* cutscene, node_t* priorLine, uint8_t styleIdx, char* body, bool flipHorizontal,
                             int8_t spriteVariation, cutsceneCb cbFunc)
{
    cutsceneLine_t* line = (cutsceneLine_t*)heap_caps_calloc(1, sizeof(cutsceneLine_t), MALLOC_CAP_SPIRAM);
    line->body           = (char*)heap_caps_calloc(strlen(body) + 1, sizeof(char), MALLOC_CAP_SPIRAM);
    strcpy(line->body, body);
    line->styleIdx        = styleIdx;
    line->spriteVariation = spriteVariation < 0 ? getRandomVariationFromStyleIdx(cutscene, styleIdx) : spriteVariation;
    line->flipHorizontal  = flipHorizontal;
    line->cbFunc          = cbFunc;

    if (cutscene->lines.first == NULL)
    {
        cutsceneStyle_t* style = ((cutsceneStyle_t*)getAtIndex(&cutscene->styles, line->styleIdx));
        if (style->drawSprite)
        {
            loadWsg(style->spriteIdx + line->spriteVariation, &cutscene->sprite, true);
        }

        if (style->drawTextBox)
        {
            loadWsg(style->textBoxIdx, &cutscene->textBox, true);
        }

        if (style->stageLeft)
        {
            cutscene->xOffset *= -1;
        }
    }

    // push to tail
    if (NULL == priorLine)
    {
        push(&cutscene->lines, (void*)line);
    }
    else
    {
        addAfter(&cutscene->lines, (void*)line, priorLine);
    }
}

/**
 * @brief For internal use only. Get a random integer.
 *
 * @param lowerBoundInclusive The lower inclusive bound
 * @param upperBoundInclusive The upper inclusive bound
 * @return int
 */
static int randomInt(int lowerBoundInclusive, int upperBoundInclusive)
{
    return esp_random() % (upperBoundInclusive - lowerBoundInclusive + 1) + lowerBoundInclusive;
}

/**
 * @brief For internal use only. Gets a random character pose #
 *
 * @param style Pointer to the cutsceneStyle_t
 * @return uint8_t
 */
static uint8_t getRandomVariationFromStyle(cutsceneStyle_t* style)
{
    return randomInt(0, style->numSpriteVariations - 1);
}

/**
 * @brief For internal use only. Gets a random character pose #
 *
 * @param cutscene Pointer to the cutscene_t
 * @param styleIdx Index into the styles list
 * @return uint8_t
 */
static uint8_t getRandomVariationFromStyleIdx(cutscene_t* cutscene, uint8_t styleIdx)
{
    return getRandomVariationFromStyle((cutsceneStyle_t*)getAtIndex(&cutscene->styles, styleIdx));
}

/**
 * @brief For internal use only. Get the Current Style object
 *
 * @param cutscene Pointer to the cutscene_t
 * @return cutsceneStyle_t*
 */
static cutsceneStyle_t* getCurrentStyle(cutscene_t* cutscene)
{
    return getAtIndex(&cutscene->styles, ((cutsceneLine_t*)cutscene->lines.first->val)->styleIdx);
}

/**
 * @brief The update function of the cutscene must be called regularly from your game loop.
 *
 * @param cutscene Pointer to the cutscene_t
 * @param btnState Button state
 */
void updateCutscene(cutscene_t* cutscene, int16_t btnState)
{
    if (cutscene->lines.first == NULL)
    {
        return;
    }
    cutsceneStyle_t* style = getCurrentStyle(cutscene);

    // Don't spend time sliding in or out if there is no sprite
    if (false == style->drawSprite)
    {
        if (cutscene->isEnding)
        {
            if (style->stageLeft)
            {
                cutscene->xOffset = -281;
            }
            else
            {
                cutscene->xOffset = 281;
            }
        }
        else
        {
            cutscene->xOffset = 0;
        }
    }

    cutscene->blinkTimer += 8;
    // Extra hold required because sometimes click-unclick-click registers on the hardware from an intended single
    // click.
    if (!cutscene->isEnding && cutscene->xOffset == 0)
    {
        int8_t animTimerPreserve = cutscene->nextIconAnimationTimer;

        // Accept button input when the "A" is flashing
        if ((cutscene->nextIconAnimationTimer > 30) && (btnState & PB_A) && !(cutscene->btnState_previousFrame & PB_A))
        {
            if (((cutsceneLine_t*)(cutscene->lines.first->val))->cbFunc != NULL)
            {
                ((cutsceneLine_t*)(cutscene->lines.first->val))->cbFunc();
            }
            // proceed to next cutscene line.
            if (cutscene->lines.first != NULL
                && cutscene->lines.first->next != NULL) // There is at least onle line after this one.
            {
                free(((cutsceneLine_t*)shift(&cutscene->lines))->body);
                style = getCurrentStyle(cutscene);

                // load the new character sprite into the existing wsg.
                if (style->drawSprite)
                {
                    loadWsg(style->spriteIdx + ((cutsceneLine_t*)cutscene->lines.first->val)->spriteVariation,
                            &cutscene->sprite, true);
                }
                if (style->drawTextBox)
                {
                    loadWsg(style->textBoxIdx, &cutscene->textBox, true);
                }
                loadAndPlayRandomCharacterSound(style, cutscene);
            }
            else // This was the last line.
            {
                cutscene->isEnding = true;
            }
        }
        else if (btnState & PB_DOWN && !(cutscene->btnState_previousFrame & PB_DOWN))
        {
            loadAndPlayCharacterSound(style, cutscene, 0);
            cutscene->nextIconAnimationTimer = animTimerPreserve;
        }
        else if (btnState & PB_LEFT && !(cutscene->btnState_previousFrame & PB_LEFT))
        {
            loadAndPlayCharacterSound(style, cutscene, 1);
            cutscene->nextIconAnimationTimer = animTimerPreserve;
        }
        else if (btnState & PB_RIGHT && !(cutscene->btnState_previousFrame & PB_RIGHT))
        {
            loadAndPlayCharacterSound(style, cutscene, 2);
            cutscene->nextIconAnimationTimer = animTimerPreserve;
        }
        else if (btnState & PB_UP && !(cutscene->btnState_previousFrame & PB_UP))
        {
            loadAndPlayCharacterSound(style, cutscene, 3);
            cutscene->nextIconAnimationTimer = animTimerPreserve;
        }
    }

    if (cutscene->isEnding)
    {
        if (cutscene->xOffset < -280 || cutscene->xOffset > 280)
        {
            // The cutscene is over
            cutscene->cbFunc();
            resetCutscene(cutscene);
            return;
        }
        if (style->stageLeft)
        {
            cutscene->xOffset -= 4;
        }
        else
        {
            cutscene->xOffset += 4;
        }
    }
    else if (cutscene->xOffset != 0)
    {
        if (style->stageLeft)
        {
            cutscene->xOffset += 8;
        }
        else
        {
            cutscene->xOffset -= 8;
        }
        if (cutscene->xOffset == 0)
        {
            loadAndPlayRandomCharacterSound(style, cutscene);
        }
    }
    // Audio ducking BGM during character sound
    if (cutscene->nextIconAnimationTimer <= 30)
    {
        cutscene->nextIconAnimationTimer++;

        cutscene->bgm_headroom = 0x1000 + (cutscene->nextIconAnimationTimer - 4) * 153;
        midiPlayer_t* player   = globalMidiPlayerGet(MIDI_BGM);
        midiSetMasterVolume(player, cutscene->bgm_headroom);
    }
    // BGM volume fades to 50% during cutscene, and increases to normal at the end.
    else
    {
        if (cutscene->isEnding)
        {
            if (cutscene->bgm_headroom < 0x4000)
            {
                cutscene->bgm_headroom += 0x111;
            }
            else
            {
                cutscene->bgm_headroom = 0x4000;
            }
        }
        else if (cutscene->xOffset != 0)
        {
            if (cutscene->bgm_headroom > 0x2000)
            {
                cutscene->bgm_headroom -= 0x111;
            }
            else
            {
                cutscene->bgm_headroom = 0x2000;
            }
        }
        midiPlayer_t* player = globalMidiPlayerGet(MIDI_BGM);
        midiSetMasterVolume(player, cutscene->bgm_headroom);
    }
    cutscene->btnState_previousFrame = btnState;
}

/**
 * @brief The draw function of the cutscene must be called regularly from your draw loop. Update should typically be
 * called before draw.
 *
 * @param cutscene Pointer to the cutscene_t
 * @param font Font to draw the character name and dialogue text
 */
void drawCutscene(cutscene_t* cutscene, font_t* font)
{
    if (cutscene->lines.first == NULL)
    {
        return;
    }

    cutsceneLine_t* line   = (cutsceneLine_t*)cutscene->lines.first->val;
    cutsceneStyle_t* style = getAtIndex(&cutscene->styles, line->styleIdx);

    if (style->drawSprite)
    {
        drawWsg(&cutscene->sprite, cutscene->xOffset, 0, line->flipHorizontal, false, 0);
    }
    char variationText[5];
    snprintf(variationText, sizeof(variationText), "%d", line->spriteVariation);
    // drawText(font, c541, variationText, 14, 14);
    if (cutscene->xOffset == 0)
    {
        if (style->drawTextBox)
        {
            drawWsgSimple(&cutscene->textBox, 0, 137);
        }
        if (cutscene->nextIconAnimationTimer > 30)
        {
            if (cutscene->nextIcon[0])
            {
                drawWsgSimple(cutscene->nextIcon[0], 256, 190);
            }
            if (cutscene->blinkTimer > 0)
            {
                drawText(font, c000, "A", 260, 198);
            }
        }
        else
        {
            int8_t iconFrame = (cutscene->nextIconAnimationTimer / 4);
            if (iconFrame > 3)
            {
                iconFrame = 3;
            }
            if (cutscene->nextIcon[iconFrame])
            {
                drawWsgSimple(cutscene->nextIcon[iconFrame], 256, 190);
            }
        }
    }

    if (cutscene->xOffset == 0)
    {
        int16_t xOff = 18;
        int16_t yOff = 150;
        // drawRect(xOff, yOff, 92, 162, c520);
        drawText(font, style->textColor, style->title, xOff, yOff);

        xOff = 17;
        yOff = 168;
        // Suppress -Wdiscarded-qualifiers because we know the text being drawn isn't const
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdiscarded-qualifiers"
        char* extraText = drawTextWordWrap(font, style->textColor, line->body, &xOff, &yOff, 252, 240);
#pragma GCC diagnostic pop

        // If there's more text to be drawn, insert another line copying this line's parameters
        if (extraText)
        {
            // Null terminate the prior line and skip whitespace for the new line
            extraText[0] = 0;
            extraText++;

            // Move callback function to the next line
            cutsceneCb cbFunc = line->cbFunc;
            line->cbFunc      = NULL;

            // Insert a new line with the extra text and the same characteristics
            insertCutsceneLineAfter(cutscene, cutscene->lines.first, line->styleIdx, extraText, line->flipHorizontal,
                                    line->spriteVariation, cbFunc);
        }
    }
}

/**
 * @brief Frees data. Required to call where your mode exits or when done with cutscene_t. Remember you may recycle one
 * cutscene_t for many cutscenes and deinit during Mode Exit.
 *
 * @param cutscene
 */
void deinitCutscene(cutscene_t* cutscene)
{
    resetCutscene(cutscene);
    removeAllStyles(cutscene);
    if (cutscene->nextIcon[0])
    {
        for (int i = 0; i < ARRAY_SIZE(cutscene->nextIcon); i++)
        {
            freeWsg(cutscene->nextIcon[i]);
        }
    }
    freeWsg(&cutscene->sprite);
    freeWsg(&cutscene->textBox);
    free(cutscene);
}