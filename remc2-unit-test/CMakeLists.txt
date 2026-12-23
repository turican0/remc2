set(UNIT_TEST_TARGET remc2-unit-test)

################################################################################
# Source groups
################################################################################
set(SOURCE_FILES_UNITTESTS
    "engine/CommandLineParserUT.cpp"
    "portability/fcaseopenUT.cpp"
    "engine/TerrainUT.cpp"
    "engine/SetRenderViewPortSize_40C50UT.cpp"
    "engine/MapProjectionUT.cpp"
    "utilities/Math.cpp"
    "utilities/Math.h"
    "comparison/engine/OriginalTerrain.cpp"
    "comparison/engine/OriginalTerrain.h"
    "UnitTests.cpp"
)
set(SOURCE_FILES_UNITTESTS_DEPENDENCIES
    "pch.cpp"
    "pch.h"
    "../remc2/engine/Animation.cpp"
    "../remc2/engine/Animation.h"
    "../remc2/engine/Basic.cpp"
    "../remc2/engine/Basic.h"
    "../remc2/engine/CommandLineParser.cpp"
    "../remc2/engine/CommandLineParser.h"
    "../remc2/engine/Events.cpp"
    "../remc2/engine/Events.h"
    "../remc2/shared/EventDispatcher.cpp"
    "../remc2/shared/EventDispatcher.h"
    "../remc2/shared/Event.h"
    "../remc2/shared/EventType.h"
    "../remc2/shared/VrHeadPose.h"
    "../remc2/shared/IEvent.h"
    "../remc2/shared/ResourceType.h"
    "../remc2/engine/GameRenderHW.cpp"
    "../remc2/engine/GameRenderHW.h"
    "../remc2/portability/VulkanPolygonRenderer.cpp"
    "../remc2/portability/VulkanPolygonRenderer.h"
    "../remc2/portability/LookingGlassBridge.cpp"
    "../remc2/portability/LookingGlassBridge.h"
    "../remc2/portability/LookingGlassRenderer.cpp"
    "../remc2/portability/LookingGlassRenderer.h"
    "../remc2/portability/AnaglyphRenderer.cpp"
    "../remc2/portability/AnaglyphRenderer.h"
    "../remc2/portability/OpenXRControllers.cpp"
    "../remc2/portability/OpenXRControllers.h"
    "../remc2/portability/OpenXRRenderer.cpp"
    "../remc2/portability/OpenXRRenderer.h"
    "../remc2/portability/RenderPolygon.h"
    "../remc2/utilities/SafeQueue.h"
    "../remc2/engine/GameBitmap.cpp"
    "../remc2/engine/GameBitmap.h"
    "../remc2/engine/GameBitmapIndexes.h"
    "../remc2/engine/GameRenderHD.cpp"
    "../remc2/engine/GameRenderHD.h"
    "../remc2/engine/GameRenderInterface.h"
    "../remc2/engine/GameRenderNG.cpp"
    "../remc2/engine/GameRenderNG.h"
    "../remc2/engine/GameRenderOriginal.cpp"
    "../remc2/engine/GameRenderOriginal.h"
    "../remc2/engine/GameUI.cpp"
    "../remc2/engine/GameUI.h"
    "../remc2/engine/GameUiConstants.h"
    "../remc2/engine/Graphics.cpp"
    "../remc2/engine/Graphics.h"
    "../remc2/engine/Level.cpp"
    "../remc2/engine/Level.h"
    "../remc2/engine/LevelStructs.cpp"
    "../remc2/engine/LevelStructs.h"
    "../remc2/engine/Map.h"
    "../remc2/engine/MenusAndIntros.cpp"
    "../remc2/engine/MenusAndIntros.h"
    "../remc2/engine/Network.cpp"
    "../remc2/engine/Network.h"	
    "../remc2/engine/Player.cpp"
    "../remc2/engine/Player.h"
    "../remc2/engine/PlayerInput.cpp"
    "../remc2/engine/PlayerInput.h"
    "../remc2/engine/ProjectionVertex.cpp"
    "../remc2/engine/ProjectionVertex.h"
    "../remc2/engine/RenderThread.cpp"
    "../remc2/engine/RenderThread.h"
    "../remc2/engine/Sound.cpp"
    "../remc2/engine/Sound.h"
    "../remc2/engine/XmiInfo.cpp"
    "../remc2/engine/XmiInfo.h"
    "../remc2/engine/Terrain.cpp"
    "../remc2/engine/Terrain.h"
    "../remc2/engine/TextureMaps.cpp"
    "../remc2/engine/TextureMaps.h"
    "../remc2/engine/Type_D404C.cpp"
    "../remc2/engine/Type_D404C.h"
    "../remc2/engine/Type_D93C0_Bldgprmbuffer.cpp"
    "../remc2/engine/Type_D93C0_Bldgprmbuffer.h"
    "../remc2/engine/Type_D94F0_Bldgprmbuffer.cpp"
    "../remc2/engine/Type_D94F0_Bldgprmbuffer.h"
    "../remc2/engine/Type_MapScreenPortals_E17CC.cpp"
    "../remc2/engine/Type_MapScreenPortals_E17CC.h"
    "../remc2/engine/Type_SecretMapScreenPortals_E2970.cpp"
    "../remc2/engine/Type_SecretMapScreenPortals_E2970.h"	
    "../remc2/engine/Type_SpriteDef_D951C.cpp"
    "../remc2/engine/Type_SpriteDef_D951C.h"
    "../remc2/engine/Unk_D47E0.cpp"
    "../remc2/engine/Unk_D47E0.h"
    "../remc2/engine/Unk_D4A30.cpp"
    "../remc2/engine/Unk_D4A30.h"
    "../remc2/engine/ViewPort.cpp"
    "../remc2/engine/engine_support.cpp"
    "../remc2/engine/engine_support.h"
    "../remc2/engine/read_config.cpp"
    "../remc2/engine/read_config.h"
    "../remc2/portability/Config.cpp"
    "../remc2/portability/Config.h"
    "../remc2/portability/fcaseopen.cpp"
    "../remc2/portability/fcaseopen.h"
    "../remc2/portability/port_filesystem.cpp"
    "../remc2/portability/port_filesystem.h"
    "../remc2/portability/InputRecorder.cpp"
    "../remc2/portability/InputRecorder.h"
    "../remc2/portability/port_net.cpp"
    "../remc2/portability/port_net.h"
    "../remc2/portability/port_outputs.cpp"
    "../remc2/portability/port_outputs.h"	
    "../remc2/portability/port_sdl_joystick.cpp"
    "../remc2/portability/port_sdl_joystick.h"
    "../remc2/portability/port_sdl_sound.cpp"
    "../remc2/portability/port_sdl_sound.h"
    "../remc2/portability/awe32/Awe32Mdi.cpp"
    "../remc2/portability/awe32/Awe32Rom.cpp"
    "../remc2/portability/awe32/Emu8000.cpp"
    "../remc2/portability/awe32/Emu8000Box.cpp"
    "../remc2/portability/awe32/I18n.cpp"
    "../remc2/portability/awe32/SoundFont.cpp"
    "../remc2/portability/awe32/Synth.cpp"
    "../remc2/portability/awe32/86box/snd_emu8k.c"
    "../remc2/portability/awe32/Awe32Curves.h"
    "../remc2/portability/awe32/Awe32Driver.h"
    "../remc2/portability/awe32/Awe32InitArrays.h"
    "../remc2/portability/awe32/Awe32Mdi.h"
    "../remc2/portability/awe32/Awe32Rom.h"
    "../remc2/portability/awe32/Emu8000.h"
    "../remc2/portability/awe32/Emu8000Box.h"
    "../remc2/portability/awe32/Emu8000Effects.h"
    "../remc2/portability/awe32/Emu8000Regs.h"
    "../remc2/portability/awe32/I18n.h"
    "../remc2/portability/awe32/MidiTypes.h"
    "../remc2/portability/awe32/SoundFont.h"
    "../remc2/portability/awe32/Synth.h"
    "../remc2/portability/port_sdl_vga_mouse.cpp"
    "../remc2/portability/port_sdl_vga_mouse.h"
    "../remc2/portability/port_show_perifery.cpp"
    "../remc2/portability/port_show_perifery.h"
    "../remc2/portability/port_time.cpp"
    "../remc2/portability/port_time.h"
    "../remc2/portability/xmi2mid.cpp"
    "../remc2/portability/xmi2mid.h"
    "../remc2/sub_main.cpp"
    "../remc2/sub_main.h"
    "../remc2/utilities/BitmapIO.cpp"
    "../remc2/utilities/BitmapIO.h"
    "../remc2/utilities/DataFileIO.cpp"
    "../remc2/utilities/DataFileIO.h"
    "../remc2/utilities/Maths.cpp"
    "../remc2/utilities/Maths.h"
    "../remc2/utilities/RendererTests.cpp"
    "../remc2/utilities/RendererTests.h"
    "../remc2/utilities/StateMonitor.cpp"
    "../remc2/utilities/StateMonitor.h"
    "../remc2/build_config.h"
    "../remc2/engine/BasicMini.cpp"
    "../remc2/engine/BasicMini.h"
    "../remc2/engine/BasicTerrain.cpp"
    "../remc2/engine/BasicTerrain.h"
    "../remc2/engine/CompareMaps.cpp"
    "../remc2/engine/CompareMaps.h"
    "../remc2/engine/ConvertMapInfo.cpp"
    "../remc2/engine/ConvertMapInfo.h"
    "../remc2/engine/DatTabIndexes.cpp"
    "../remc2/engine/DatTabIndexes.h"
    "../remc2/engine/EventsFunctions.cpp"
    "../remc2/engine/EventsFunctions.h"
    "../remc2/engine/Castle.cpp"
    "../remc2/engine/Castle.h"
    "../remc2/engine/Creatures.cpp"
    "../remc2/engine/Creatures.h"
    "../remc2/engine/Effects.cpp"
    "../remc2/engine/Effects.h"
    "../remc2/engine/Projectiles.cpp"
    "../remc2/engine/Projectiles.h"
    "../remc2/engine/Vr.cpp"
    "../remc2/engine/Vr.h"
    "../remc2/engine/WizardAi.cpp"
    "../remc2/engine/WizardAi.h"
    "../remc2/engine/LevelInit.cpp"
    "../remc2/engine/LevelInit.h"
    "../remc2/engine/MouseOnOff.cpp"
    "../remc2/engine/MouseOnOff.h"
    "../remc2/engine/PrintMessages.cpp"
    "../remc2/engine/PrintMessages.h"
    "../remc2/engine/ReadAndDecompress.cpp"
    "../remc2/engine/ReadAndDecompress.h"
    "../remc2/engine/ScreenBuff.cpp"
    "../remc2/engine/ScreenBuff.h"
    "../remc2/engine/Spells.cpp"
    "../remc2/engine/Spells.h"
    "../remc2/engine/UVTable_D4350.cpp"
    "../remc2/engine/UVTable_D4350.h"
    "../remc2/utilities/DataFileRNC.cpp"
    "../remc2/utilities/DataFileRNC.h"
    "../remc2/lib/stb_impl.cpp"
    "../remc2/lib/stb_image.h"
    "../remc2/lib/stb_image_write.h"
)
source_group("Source Files\\unittests" FILES ${SOURCE_FILES_UNITTESTS} ${SOURCE_FILES_UNITTESTS_DEPENDENCIES})

set(ROOT_NAMESPACE remc2-unit-test)


################################################################################
# Unit tests
################################################################################
include(GoogleTest)
add_executable(${UNIT_TEST_TARGET} ${SOURCE_FILES_UNITTESTS} ${SOURCE_FILES_UNITTESTS_DEPENDENCIES})
target_include_directories(${UNIT_TEST_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../remc2/portability/awe32/86box/include")
target_compile_definitions(${UNIT_TEST_TARGET} PRIVATE AWE32EMU_WITH_86BOX)
target_include_directories(${UNIT_TEST_TARGET} PUBLIC
    "../remc2/engine"
    "../remc2/portability"
    "../findfirst"
    ${GTEST_INCLUDE_DIRS}
)
target_link_libraries(${UNIT_TEST_TARGET} PUBLIC 
    pthread
	SDL2::SDL2
	SDL2_mixer::SDL2_mixer
	SDL2_ttf::SDL2_ttf
	${PNG_LIBRARY}
	findfirst
	ADLMIDI_static
	fmt::fmt
	${VULKAN_LIBRARIES}
    ${GTEST_LIBRARIES}
    ${GTEST_MAIN_LIBRARIES}
)
add_compile_definitions(COMPILE_FOR_64BIT)
gtest_add_tests(
    TARGET      ${UNIT_TEST_TARGET}
    SOURCES     ${SOURCE_FILES_UNITTESTS}
    TEST_SUFFIX .noArgs
    TEST_LIST   noArgsTests
)
set_tests_properties(${noArgsTests} PROPERTIES TIMEOUT 10)
install(
    TARGETS ${UNIT_TEST_TARGET}
    CONFIGURATIONS Debug;Release;RelWithDebInfo
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib/static
)


if (USE_SANITIZERS)
    target_link_options(${UNIT_TEST_TARGET} PRIVATE ${SANITIZER_OPTIONS})
endif ()
