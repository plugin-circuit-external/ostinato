# Ostinato as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. It needs no submodules.
cmake_minimum_required(VERSION 3.25)
project(ostinato-wclap VERSION 0.0.13 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="Ostinato" JucePlugin_Desc="Ostinato" JucePlugin_Manufacturer="chunkymonkey"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=1 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/src")
set(BUNDLE "${CMAKE_BINARY_DIR}/ostinato.wclap")

file(GLOB ENGINE "${SRC}/*.cpp")
add_library(ostinato_processor OBJECT ${ENGINE})
target_include_directories(ostinato_processor PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}" "${CMAKE_CURRENT_LIST_DIR}/shim")
target_compile_definitions(ostinato_processor PUBLIC
    $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:OSTINATO_HEADLESS=1>)
target_compile_options(ostinato_processor PRIVATE -w)
target_link_libraries(ostinato_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    file(GLOB GUI "${SRC}/Components/*.cpp")
    circuit_forge_binary_data(BINARY_DATA BinaryData "${ROOT}/media/fontAwestomeRegular.otf" "${ROOT}/media/fontAwesomeSolid.otf")
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    # The original's headers of the editor include BinaryData.h, and the processor includes the editor
    add_custom_target(ostinato_data DEPENDS ${BINARY_DATA})
    add_dependencies(ostinato_processor ostinato_data)
    add_executable(ostinato_editor editor.cpp ${GUI} ${BINARY_DATA} ${WEB_FONTS})
    target_compile_options(ostinato_editor PRIVATE -w)
    target_link_libraries(ostinato_editor PRIVATE ostinato_processor)
    circuit_forge_editor(ostinato_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    add_executable(ostinato_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(ostinato_module PRIVATE ostinato_processor)
    circuit_forge_module(ostinato_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET ostinato_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE.txt" "${BUNDLE}/LICENSE" VERBATIM)
endif()
