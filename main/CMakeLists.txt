# find main/ -iname "*.c" | sort | sed -E 's/main\/(.*)/"\1"/g'
idf_component_register(SRCS "modes/games/beancatch/bcTables.c"
                            "modes/games/beancatch/beancatch.c"
                            "modes/games/Bombadeetle/bombadeetle.c"
                            "modes/games/FairyCollection/Creation/fairyCreation.c"
                            "modes/games/FairyCollection/Display/fairyDisplay.c"
                            "modes/games/FairyCollection/fairyCollection.c"
                            "modes/games/FairyCollection/fairyCollectionData.c"
                            "modes/games/FairyCollection/fairyDraw.c"
                            "modes/games/GossipStone/gossipStone.c"
                            "modes/games/GossipStone/gs_collision.c"
                            "modes/games/GossipStone/gs_entity.c"
                            "modes/games/GossipStone/gs_entityManager.c"
                            "modes/games/GossipStone/gs_gossip.c"
                            "modes/games/GossipStone/gs_utility.c"
                            "modes/games/GottaGo/Data/ggCommonTypes.c"
                            "modes/games/GottaGo/gottaGo.c"
                            "modes/games/GottaGo/src/ggDraw.c"
                            "modes/games/GottaGo/src/ggLevel.c"
                            "modes/games/GottaGo/src/ggScoring.c"
                            "modes/games/RoboRunner/roboRunner.c"
                            "modes/games/tomisQuest/2d_renderer.c"
                            "modes/games/tomisQuest/cutscenes/npcs/field/ray_cutscene_npc_doria.c"
                            "modes/games/tomisQuest/cutscenes/npcs/field/ray_cutscene_npc_loot.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_barry_the_fairy.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_bean.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_dacc.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_great_dejay_tree.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_kaitie.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_kiki_bouba.c"
                            "modes/games/tomisQuest/cutscenes/npcs/forest/ray_cutscene_npc_sable.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_cho.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_ember_demon.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_fredward.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_king_donut.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_mega_pulse.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_the_mayor.c"
                            "modes/games/tomisQuest/cutscenes/npcs/town/ray_cutscene_npc_trash_man.c"
                            "modes/games/tomisQuest/cutscenes/ray_cutscene.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_00_intro.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_01_pairing.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_02_hyut_intro.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_03_hyut_pairing.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_04_loot_intro.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_05_doria_intro.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_06_dungeon_1_complete.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_07_dungeon_2_complete.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_08_dungeon_3_complete.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_09_dungeon_4_complete.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_10_singing.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_11_final_fight.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_12_fight_complete.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_13_great_fairy.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_14_dream_1.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_15_dream_2.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_16_dream_3.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_17_final_warp.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_18_statue.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_19_bomb_get.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_20_bow_get.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_21_turntables_get.c"
                            "modes/games/tomisQuest/cutscenes/scenes/ray_cutscene_scene_22_dungeon_4_tomb.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_bat.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_box.c"
                            "modes/games/tomisQuest/enemies/ray_enemy.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_grunt.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_guard.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_hyut.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_ninja.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_npc.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_turret.c"
                            "modes/games/tomisQuest/enemies/ray_enemy_wizard.c"
                            "modes/games/tomisQuest/mode_ray.c"
                            "modes/games/tomisQuest/ray_credits.c"
                            "modes/games/tomisQuest/ray_death_screen.c"
                            "modes/games/tomisQuest/ray_dialog.c"
                            "modes/games/tomisQuest/ray_instrument.c"
                            "modes/games/tomisQuest/ray_map.c"
                            "modes/games/tomisQuest/ray_object.c"
                            "modes/games/tomisQuest/ray_pause.c"
                            "modes/games/tomisQuest/ray_player.c"
                            "modes/games/tomisQuest/ray_script.c"
                            "modes/games/tomisQuest/ray_shop_dialog.c"
                            "modes/games/tomisQuest/ray_tex_manager.c"
                            "modes/games/tomisQuest/ray_turntable.c"
                            "modes/games/tomisQuest/ray_warp_screen.c"
                            "modes/music/colorchord/colorchord.c"
                            "modes/music/jukebox/jukebox.c"
                            "modes/music/tunernome/tunernome.c"
                            "modes/music/usbsynth/mode_synth.c"
                            "modes/system/clock/swadgeClock.c"
                            "modes/system/credits/credits_utils.c"
                            "modes/system/credits/mode_credits.c"
                            "modes/system/intro/introMode.c"
                            "modes/system/intro/tutorial.c"
                            "modes/system/mainMenu/mainMenu.c"
                            "modes/system/quickSettings/menuQuickSettingsRenderer.c"
                            "modes/system/quickSettings/quickSettings.c"
                            "modes/system/trophyCase/trophyCase.c"
                            "modes/test/accelTest/accelTest.c"
                            "modes/test/accelTest/bunny.c"
                            "modes/test/canvasTest/canvas.c"
                            "modes/test/ch32v003test/mode_ch32v003test.c"
                            "modes/test/factoryTest/factoryTest.c"
                            "modes/test/highScoreTest/highScoreTest.c"
                            "modes/test/keebTest/keebTest.c"
                            "modes/test/nameTest/nameTest.c"
                            "modes/test/swadgePassTest/swadgePassTest.c"
                            "modes/test/touchTest/touchTest.c"
                            "modes/test/trophyTest/trophyTest.c"
                            "modes/utilities/dance/dance.c"
                            "modes/utilities/dance/portableDance.c"
                            "modes/utilities/gamepad/gamepad.c"
                            "modes/utilities/heyListen/heyListen.c"
                            "swadge.c"
                            "utils/colorchord/DFT32.c"
                            "utils/colorchord/embeddedNf.c"
                            "utils/colorchord/embeddedOut.c"
                            "utils/data_structures/hashMap.c"
                            "utils/data_structures/linked_list.c"
                            "utils/draw/color_utils.c"
                            "utils/draw/fill.c"
                            "utils/draw/font.c"
                            "utils/draw/shapes.c"
                            "utils/draw/wsg.c"
                            "utils/draw/wsgCanvas.c"
                            "utils/draw/wsgPalette.c"
                            "utils/filesystem/cnfs.c"
                            "utils/filesystem/cnfs_image.c"
                            "utils/filesystem/fs_font.c"
                            "utils/filesystem/fs_json.c"
                            "utils/filesystem/fs_txt.c"
                            "utils/filesystem/fs_wsg.c"
                            "utils/filesystem/heatshrink/common/heatshrink_encoder.c"
                            "utils/filesystem/heatshrink/heatshrink_decoder.c"
                            "utils/filesystem/heatshrink/heatshrink_helper.c"
                            "utils/game/cutscene.c"
                            "utils/game/dialogBox.c"
                            "utils/game/helpPages.c"
                            "utils/game/highScores.c"
                            "utils/game/nameList.c"
                            "utils/game/trophy.c"
                            "utils/input/textEntry.c"
                            "utils/input/touchTextEntry.c"
                            "utils/input/wheel_menu.c"
                            "utils/math/fl/geometryFl.c"
                            "utils/math/fl/vectorFl2d.c"
                            "utils/math/fp_math.c"
                            "utils/math/geometry.c"
                            "utils/math/quaternions.c"
                            "utils/math/trigonometry.c"
                            "utils/math/vector2d.c"
                            "utils/menu/menu.c"
                            "utils/menu/menuSimpleRenderer.c"
                            "utils/menu/menu_utils.c"
                            "utils/menu/menuZorldoRenderer.c"
                            "utils/menu/modeIncludeList.c"
                            "utils/midi/midiData.c"
                            "utils/midi/midiFileParser.c"
                            "utils/midi/midiPlayer.c"
                            "utils/midi/midiUsb.c"
                            "utils/midi/midiUtil.c"
                            "utils/midi/swSynth.c"
                            "utils/midi/waveTables.c"
                            "utils/network/p2pConnection.c"
                            "utils/network/swadgePass.c"
                            "utils/peripherals/imu_utils.c"
                            "utils/peripherals/touchUtils.c"
                            "utils/settings/settingsManager.c"
                    PRIV_REQUIRES hdw-battmon
                                hdw-btn
                                hdw-ch32v003
                                hdw-dac
                                hdw-esp-now
                                hdw-imu
                                hdw-led
                                hdw-mic
                                hdw-nvs
                                hdw-sleep-switch
                                hdw-temperature
                                hdw-tft
                                hdw-touch
                                hdw-usb
                                crashwrap
                    REQUIRES esp_timer
                             spi_flash
                    # find main/ -type d | sort | sed -E 's/main\/(.*)/".\/\1"/g'
                    INCLUDE_DIRS "./"
                                "./modes"
                                "./modes/games"
                                "./modes/games/beancatch"
                                "./modes/games/Bombadeetle"
                                "./modes/games/FairyCollection"
                                "./modes/games/FairyCollection/Creation"
                                "./modes/games/FairyCollection/Display"
                                "./modes/games/GossipStone"
                                "./modes/games/GottaGo"
                                "./modes/games/GottaGo/Data"
                                "./modes/games/GottaGo/src"
                                "./modes/games/RoboRunner"
                                "./modes/games/tomisQuest"
                                "./modes/games/tomisQuest/cutscenes"
                                "./modes/games/tomisQuest/cutscenes/npcs"
                                "./modes/games/tomisQuest/cutscenes/npcs/field"
                                "./modes/games/tomisQuest/cutscenes/npcs/forest"
                                "./modes/games/tomisQuest/cutscenes/npcs/town"
                                "./modes/games/tomisQuest/cutscenes/scenes"
                                "./modes/games/tomisQuest/enemies"
                                "./modes/music"
                                "./modes/music/colorchord"
                                "./modes/music/jukebox"
                                "./modes/music/tunernome"
                                "./modes/music/usbsynth"
                                "./modes/system"
                                "./modes/system/clock"
                                "./modes/system/credits"
                                "./modes/system/intro"
                                "./modes/system/mainMenu"
                                "./modes/system/quickSettings"
                                "./modes/system/trophyCase"
                                "./modes/test"
                                "./modes/test/accelTest"
                                "./modes/test/canvasTest"
                                "./modes/test/ch32v003test"
                                "./modes/test/factoryTest"
                                "./modes/test/highScoreTest"
                                "./modes/test/keebTest"
                                "./modes/test/nameTest"
                                "./modes/test/swadgePassTest"
                                "./modes/test/touchTest"
                                "./modes/test/trophyTest"
                                "./modes/utilities"
                                "./modes/utilities/dance"
                                "./modes/utilities/gamepad"
                                "./modes/utilities/heyListen"
                                "./utils"
                                "./utils/colorchord"
                                "./utils/data_structures"
                                "./utils/draw"
                                "./utils/filesystem"
                                "./utils/filesystem/heatshrink"
                                "./utils/filesystem/heatshrink/common"
                                "./utils/game"
                                "./utils/input"
                                "./utils/math"
                                "./utils/math/fl"
                                "./utils/menu"
                                "./utils/midi"
                                "./utils/network"
                                "./utils/peripherals"
                                "./utils/settings"
)

# Custom target will always cause its dependencies to be evaluated and is
# run by default
add_custom_target(dummy_target ALL
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/utils/filesystem/cnfs_image.c
)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/../.assets_ts
    COMMAND make -C ${CMAKE_CURRENT_SOURCE_DIR}/../tools/assets_preprocessor/
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/../tools/assets_preprocessor/assets_preprocessor -c ${CMAKE_CURRENT_SOURCE_DIR}/../assets.conf -i ${CMAKE_CURRENT_SOURCE_DIR}/../assets/ -o ${CMAKE_CURRENT_SOURCE_DIR}/../assets_image/ -t ${CMAKE_CURRENT_SOURCE_DIR}/../.assets_ts -r ${CMAKE_CURRENT_SOURCE_DIR}/..
    DEPENDS always_rebuild
)

# custom_output will always be rebuilt because it depends on always_rebuild
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/utils/filesystem/cnfs_image.c
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/utils/filesystem/cnfs_image.h
    COMMAND make -C ${CMAKE_CURRENT_SOURCE_DIR}/../tools/cnfs
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/../tools/cnfs/cnfs_gen ${CMAKE_CURRENT_SOURCE_DIR}/../assets_image/ ${CMAKE_CURRENT_SOURCE_DIR}/utils/filesystem/cnfs_image.c ${CMAKE_CURRENT_SOURCE_DIR}/utils/filesystem/cnfs_image.h
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../.assets_ts
)

# Dummy output which is never actually produced. Anything that depends on
# this will always be rebuilt.
add_custom_command(
    OUTPUT always_rebuild
    COMMAND cmake -E echo
)

# Save the git hash in a variable
execute_process(
    COMMAND git rev-parse --short=7 HEAD
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE VERSION_SHA1 )
string(STRIP ${VERSION_SHA1} VERSION_SHA1)
add_definitions( -DGIT_SHA1="${VERSION_SHA1}" )
