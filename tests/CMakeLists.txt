if (UNIX AND NOT APPLE)
    link_libraries(m)
endif ()

add_executable(ring_buffer_test ./RingBufferTest.c ../src/common/RingBuffer.c ../src/util/Mutex.c)
target_link_libraries(ring_buffer_test)
target_compile_definitions(ring_buffer_test PRIVATE NO_LOGGING)

add_test(NAME ring_buffer_test COMMAND $<TARGET_FILE:ring_buffer_test>)

add_executable(hero_save_test ./HeroSaveTest.c ../src/common/HeroSave.c ../src/common/HeroStamp.c ../src/common/ItemProperties.c)
target_compile_definitions(hero_save_test PRIVATE NO_LOGGING)

add_test(NAME hero_save_test COMMAND $<TARGET_FILE:hero_save_test>)

add_executable(map_formats_test ./MapFormatsTest.c ../src/types/DS1.c ../src/types/DT1.c ../src/types/DataTable.c)

add_test(NAME map_formats_test COMMAND $<TARGET_FILE:map_formats_test>)

add_executable(character_formats_test ./CharacterFormatsTest.c ../src/types/COF.c ../src/types/DCC.c)

add_test(NAME character_formats_test COMMAND $<TARGET_FILE:character_formats_test>)

add_executable(path_finder_test ./PathFinderTest.c ../src/common/PathFinder.c)

add_test(NAME path_finder_test COMMAND $<TARGET_FILE:path_finder_test>)

add_executable(walker_test ./WalkerTest.c ../src/common/Walker.c ../src/common/PathFinder.c)
if (UNIX)
    target_link_libraries(walker_test m)
endif ()

add_test(NAME walker_test COMMAND $<TARGET_FILE:walker_test>)

add_executable(flight_test ./FlightTest.c ../src/common/Flight.c ../src/common/PathFinder.c)
if (UNIX)
    target_link_libraries(flight_test m)
endif ()

add_test(NAME flight_test COMMAND $<TARGET_FILE:flight_test>)

add_executable(inventory_test ./InventoryTest.c ../src/common/Inventory.c)

add_test(NAME inventory_test COMMAND $<TARGET_FILE:inventory_test>)

add_executable(hero_look_test ./HeroLookTest.c ../src/common/HeroLook.c)

add_test(NAME hero_look_test COMMAND $<TARGET_FILE:hero_look_test>)

add_executable(hirelings_test ./HirelingsTest.c ../src/common/Hirelings.c ../src/common/HeroLook.c ../src/common/Combat.c
        ../src/common/ItemProperties.c ../src/common/ItemMagic.c ../src/common/Skills.c ../src/common/Inventory.c
        ../src/types/DataTable.c)
if (UNIX)
    target_link_libraries(hirelings_test m)
endif ()

add_test(NAME hirelings_test COMMAND $<TARGET_FILE:hirelings_test>)

add_executable(enlarge_test ./EnlargeTest.c ../src/util/Enlarge.c)
if (UNIX)
    target_link_libraries(enlarge_test m)
endif ()

add_test(NAME enlarge_test COMMAND $<TARGET_FILE:enlarge_test>)

add_executable(blur_test ./BlurTest.c ../src/util/Blur.c)

add_test(NAME blur_test COMMAND $<TARGET_FILE:blur_test>)

add_executable(sound_mixer_test ./SoundMixerTest.c ../src/audio/SoundMixer.c)

add_test(NAME sound_mixer_test COMMAND $<TARGET_FILE:sound_mixer_test>)

add_executable(wilderness_test ./WildernessTest.c ../src/common/Wilderness.c)

add_test(NAME wilderness_test COMMAND $<TARGET_FILE:wilderness_test>)

add_executable(maze_test ./MazeTest.c ../src/common/Maze.c)

add_test(NAME maze_test COMMAND $<TARGET_FILE:maze_test>)

add_executable(combat_test ./CombatTest.c ../src/common/Combat.c)

add_test(NAME combat_test COMMAND $<TARGET_FILE:combat_test>)

add_executable(treasure_test ./TreasureTest.c ../src/common/Treasure.c ../src/common/Combat.c ../src/types/DataTable.c)
target_compile_definitions(treasure_test PRIVATE NO_LOGGING)
target_link_libraries(treasure_test)

add_test(NAME treasure_test COMMAND $<TARGET_FILE:treasure_test>)

add_executable(auto_map_test ./AutoMapTest.c ../src/common/AutoMap.c ../src/types/DataTable.c)

add_test(NAME auto_map_test COMMAND $<TARGET_FILE:auto_map_test>)

add_executable(cube_test ./CubeTest.c ../src/common/Cube.c ../src/common/ItemMagic.c ../src/common/ItemProperties.c
        ../src/common/Skills.c ../src/common/Combat.c ../src/types/DataTable.c)

add_test(NAME cube_test COMMAND $<TARGET_FILE:cube_test>)

add_executable(item_magic_test ./ItemMagicTest.c ../src/common/ItemMagic.c ../src/common/ItemProperties.c
        ../src/common/Skills.c ../src/common/Combat.c ../src/types/DataTable.c)

add_test(NAME item_magic_test COMMAND $<TARGET_FILE:item_magic_test>)

add_executable(chests_test ./ChestsTest.c ../src/common/Chests.c ../src/common/Combat.c ../src/common/PathFinder.c
        ../src/types/DataTable.c)

add_test(NAME chests_test COMMAND $<TARGET_FILE:chests_test>)

add_executable(shop_test ./ShopTest.c ../src/common/Shop.c ../src/common/Combat.c)

add_test(NAME shop_test COMMAND $<TARGET_FILE:shop_test>)

add_executable(string_table_test ./StringTableTest.c ../src/types/StringTable.c)

add_test(NAME string_table_test COMMAND $<TARGET_FILE:string_table_test>)

add_executable(text_lines_test ./TextLinesTest.c ../src/common/TextLines.c)

add_test(NAME text_lines_test COMMAND $<TARGET_FILE:text_lines_test>)

add_executable(conversation_test ./ConversationTest.c ../src/common/Conversation.c)

add_test(NAME conversation_test COMMAND $<TARGET_FILE:conversation_test>)

add_executable(skills_test ./SkillsTest.c ../src/common/Skills.c ../src/common/SkillText.c ../src/common/Combat.c ../src/types/DataTable.c)

add_test(NAME skills_test COMMAND $<TARGET_FILE:skills_test>)

add_executable(weapon_sounds_test ./WeaponSoundsTest.c ../src/common/WeaponSounds.c)

add_test(NAME weapon_sounds_test COMMAND $<TARGET_FILE:weapon_sounds_test>)

add_executable(update_manifest_test ./UpdateManifestTest.c ../src/common/UpdateManifest.c ../src/util/Sha256.c)

add_test(NAME update_manifest_test COMMAND $<TARGET_FILE:update_manifest_test>)

add_executable(game_folder_test ./GameFolderTest.c ../src/common/GameFolder.c)
target_compile_definitions(game_folder_test PRIVATE NO_LOGGING)

add_test(NAME game_folder_test COMMAND $<TARGET_FILE:game_folder_test>)

add_executable(session_test ./SessionTest.c ../src/common/Session.c ../src/common/Message.c
        ../src/common/MonsterRecord.c ../src/common/ItemRecord.c ../src/common/HeroSave.c ../src/common/HeroStamp.c
        ../src/common/ItemProperties.c)

add_test(NAME session_test COMMAND $<TARGET_FILE:session_test>)

# With real connections inside of this computer
add_executable(network_test ./NetworkTest.c ../src/common/Network.c ../src/common/Session.c ../src/common/Message.c
        ../src/common/MonsterRecord.c ../src/common/ItemRecord.c ../src/common/HeroSave.c ../src/common/HeroStamp.c
        ../src/common/ItemProperties.c
        ../src/util/Socket.c)
if (WIN32)
    target_link_libraries(network_test ws2_32)
endif ()

add_test(NAME network_test COMMAND $<TARGET_FILE:network_test>)
set_tests_properties(network_test PROPERTIES TIMEOUT 60)

add_executable(world_test ./WorldTest.c ../src/common/Wilderness.c ../src/common/Maze.c)

add_test(NAME world_test COMMAND $<TARGET_FILE:world_test>)

add_executable(hero_pace_test ./HeroPaceTest.c ../src/common/HeroPace.c)

add_test(NAME hero_pace_test COMMAND $<TARGET_FILE:hero_pace_test>)

add_executable(quests_test ./QuestsTest.c ../src/common/Quests.c ../src/common/Conversation.c)

add_test(NAME quests_test COMMAND $<TARGET_FILE:quests_test>)

add_executable(stamina_test ./StaminaTest.c ../src/common/Stamina.c)

add_test(NAME stamina_test COMMAND $<TARGET_FILE:stamina_test>)

add_executable(mesa_test ./MesaTest.c ../src/common/Mesa.c ../src/common/Wilderness.c)

add_test(NAME mesa_test COMMAND $<TARGET_FILE:mesa_test>)

add_executable(mountain_test ./MountainTest.c ../src/common/Mountain.c ../src/common/Wilderness.c)

add_test(NAME mountain_test COMMAND $<TARGET_FILE:mountain_test>)

add_executable(jungle_test ./JungleTest.c ../src/common/Jungle.c ../src/common/Wilderness.c)

add_test(NAME jungle_test COMMAND $<TARGET_FILE:jungle_test>)

add_executable(tactics_test ./TacticsTest.c ../src/common/Tactics.c)

add_test(NAME tactics_test COMMAND $<TARGET_FILE:tactics_test>)

add_executable(regions_test ./RegionsTest.c ../src/common/Regions.c)

add_test(NAME regions_test COMMAND $<TARGET_FILE:regions_test>)

add_executable(level_info_test ./LevelInfoTest.c ../src/common/World.c ../src/types/DataTable.c)

add_test(NAME level_info_test COMMAND $<TARGET_FILE:level_info_test>)

add_executable(touch_test ./TouchTest.c ../src/common/Touch.c)

add_test(NAME touch_test COMMAND $<TARGET_FILE:touch_test>)

add_executable(voice_test ./VoiceTest.c ../src/audio/Voice.c)

add_test(NAME voice_test COMMAND $<TARGET_FILE:voice_test>)

add_executable(hero_stamp_test ./HeroStampTest.c ../src/common/HeroStamp.c)

add_test(NAME hero_stamp_test COMMAND $<TARGET_FILE:hero_stamp_test>)

add_executable(sync_test ./SyncTest.c ../src/common/SyncPeer.c ../src/common/SyncHome.c ../src/common/HeroVault.c
        ../src/common/HeroSave.c ../src/common/HeroStamp.c ../src/common/ItemProperties.c ../src/common/Message.c
        ../src/util/Random.c ../src/util/Sha256.c)
target_compile_definitions(sync_test PRIVATE NO_LOGGING)

add_test(NAME sync_test COMMAND $<TARGET_FILE:sync_test>)

add_executable(desert_test ./DesertTest.c ../src/common/Desert.c ../src/common/Wilderness.c)

add_test(NAME desert_test COMMAND $<TARGET_FILE:desert_test>)
