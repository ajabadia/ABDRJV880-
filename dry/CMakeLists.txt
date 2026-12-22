cmake_minimum_required(VERSION 3.22)
project(ABDRJV880 VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(ABDSHARED_BUILD_AUTOUPDATER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_HARDWAREDRIVERS OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_BANKMANAGER OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_AUDIOCOMPARATOR OFF CACHE BOOL "" FORCE)
set(ABDSHARED_BUILD_PLUGINWRAPPER ON CACHE BOOL "" FORCE)

if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code")
endif()
set(ABDSHARED_CODE_DIR "${ABDSHARED_CODE_DIR}" CACHE PATH "Path to ABDShared Code directory")
get_filename_component(ABDSHARED_SOURCE_ROOT "${ABDSHARED_CODE_DIR}" DIRECTORY)
add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
set(JV880_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include("${JV880_ROOT}/DspSources.cmake")

add_library(abdrjv880_engine STATIC ${ABDRJV880_ADAPTER_SOURCES})
target_compile_definitions(abdrjv880_engine PRIVATE ABDRJV880_HAS_WORKSPACE_SEEDER=1)
target_include_directories(abdrjv880_engine PUBLIC "${JV880_ROOT}/Source" "${ABDSHARED_CODE_DIR}" "${ABDSHARED_SOURCE_ROOT}/SDKs/choc")
if(MSVC)
    target_compile_options(abdrjv880_engine PRIVATE /W4 /wd4324 /permissive- /Zc:__cplusplus /Zc:inline)
else()
    target_compile_options(abdrjv880_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(abdrjv880_engine PUBLIC ABDShared::StructuredRompler ABDShared::SynthEngines ABDShared::SynthCore ABDShared::DspCore ABDShared::DspEffects ABDShared::DiagnosticProbe ABDShared::PluginWrapper)

abd_add_synth_plugin(
    TARGET ABDRJV880
    OUTPUT_NAME "ABDRJV880"
    ENGINE_LIB abdrjv880_engine
    WEBUI_DIST_DIR "${JV880_ROOT}/WebUI/dist"
    WEBUI_SOURCE_DIR "${JV880_ROOT}/WebUI"
    BUNDLE_IDENTIFIER "com.abdsynths.abdrjv880"
    BUNDLE_VERSION "0.1.0"
    VST3_TUID "414244534A56383853594E5448303031"
    AU_MANUFACTURER_NAME "ABD Synths"
    AU_MANUFACTURER_CODE "ABDS"
    AU_SUBTYPE_CODE "JV88"
)

if(WIN32 AND TARGET ABDRJV880_Standalone AND EXISTS "${JV880_ROOT}/Assets/icons/abdrjv880.rc")
    target_sources(ABDRJV880_Standalone PRIVATE "${JV880_ROOT}/Assets/icons/abdrjv880.rc")
endif()

set(JV880_ROM_BANK_SIDECAR "${JV880_ROOT}/Roland_JV880.abdbank")
if(EXISTS "${JV880_ROM_BANK_SIDECAR}")
    foreach(_tgt IN ITEMS ABDRJV880_Standalone ABDRJV880_VST3 ABDRJV880_CLAP)
        if(TARGET ${_tgt})
            add_custom_command(TARGET ${_tgt} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/ABDRJV880"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${JV880_ROM_BANK_SIDECAR}" "$<TARGET_FILE_DIR:${_tgt}>/FactoryBanks/ABDRJV880/Roland_JV880.abdbank"
                COMMENT "Staging Roland_JV880.abdbank sidecar seed next to ${_tgt}"
            )
        endif()
    endforeach()
endif()

add_executable(ABDRJV880_DrySmoke "${JV880_ROOT}/Tests/Jv880DrySmoke.cpp")
target_link_libraries(ABDRJV880_DrySmoke PRIVATE abdrjv880_engine)
target_compile_definitions(ABDRJV880_DrySmoke PRIVATE ABDRJV880_TEST_BANK_PATH="${JV880_ROM_BANK_SIDECAR}")
