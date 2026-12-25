cmake_minimum_required(VERSION 3.22)
project(ABDRJV880 VERSION 0.1.0 LANGUAGES C CXX)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(DEFINED ENV{ABDSHARED_CODE_DIR} AND NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "$ENV{ABDSHARED_CODE_DIR}")
endif()
if(NOT DEFINED ABDSHARED_CODE_DIR)
    set(ABDSHARED_CODE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../ABDShared/Code")
endif()
set(ABDSHARED_CODE_DIR "${ABDSHARED_CODE_DIR}" CACHE PATH "Path to ABDShared Code directory")

include("${ABDSHARED_CODE_DIR}/PluginWrapper/PluginWrapper.cmake")
abd_init_dry_project()
add_subdirectory("${ABDSHARED_CODE_DIR}" "${CMAKE_BINARY_DIR}/ABDShared_build")
include("${ABDSHARED_CODE_DIR}/PluginWrapper/SynthFactory.cmake")

set(JV880_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
include("${JV880_ROOT}/DspSources.cmake")

abd_declare_synth_engine(
    TARGET abdrjv880_engine
    ROOT_DIR "${JV880_ROOT}"
    SOURCES ${ABDRJV880_ADAPTER_SOURCES}
    COMPILE_DEFS ABDRJV880_HAS_WORKSPACE_SEEDER=1
    LINK_LIBS ABDShared::StructuredRompler ABDShared::SynthEngines ABDShared::SynthCore ABDShared::DspCore ABDShared::DspEffects ABDShared::DiagnosticProbe ABDShared::PluginWrapper
)

abd_declare_synth_plugin_from_manifest(
    TARGET ABDRJV880
    ROOT_DIR "${JV880_ROOT}"
    ENGINE_LIB abdrjv880_engine
    VERSION "0.1.0"
)

add_executable(ABDRJV880_DrySmoke "${JV880_ROOT}/Tests/Jv880DrySmoke.cpp")
target_link_libraries(ABDRJV880_DrySmoke PRIVATE abdrjv880_engine)
target_compile_definitions(ABDRJV880_DrySmoke PRIVATE ABDRJV880_TEST_BANK_PATH="${JV880_ROOT}/../WORKING FOLDER/ABDSynths/ABDRJV880/Banks/Factory/Roland_JV880.abdbank")

enable_testing()
add_test(NAME ABDRJV880_DrySmoke COMMAND ABDRJV880_DrySmoke)
abd_add_synth_tier1_gate(TARGET ABDRJV880_Tier1Gate PLUGIN_TARGET ABDRJV880 ENGINE_LIB abdrjv880_engine GOLDEN_FILE "${JV880_ROOT}/Tests/fixtures/golden_audio.json")
