cmake_minimum_required(VERSION 3.29)
project(CharacterRotation VERSION 1.0.2 LANGUAGES CXX RC)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Character Rotation requires Windows x64.")
endif()

if(NOT MSVC OR NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "Use Ninja from an x64 MSVC Developer Command Prompt; see BUILD.md.")
endif()

configure_file(cmake/character_rotation_version.h.in generated/character_rotation_version.h @ONLY)
include(FetchContent)
set(D2RLPLUGIN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Build SDK tests" FORCE)
set(CHARACTER_ROTATION_SDK_REVISION 8d6bf3633554800f0f870d9ae84fc1935ce223a3)
FetchContent_Declare(
    D2RLoaderPluginSDK
    GIT_REPOSITORY https://github.com/D2RLoader/PluginSDK.git
    GIT_TAG ${CHARACTER_ROTATION_SDK_REVISION}
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(D2RLoaderPluginSDK)

file(READ "${d2rloaderpluginsdk_SOURCE_DIR}/include/D2RLPlugin/version.h" sdk_version_header)
string(REGEX MATCH "#define D2RL_SDK_VERSION +\"([^\"]+)\"" sdk_version_match "${sdk_version_header}")
set(SDK_VERSION "${CMAKE_MATCH_1}")
string(REGEX MATCH "#define D2RL_PLUGIN_ABI_VERSION +([0-9]+)" sdk_abi_match "${sdk_version_header}")
set(ABI_VERSION "${CMAKE_MATCH_1}")
execute_process(COMMAND "${CMAKE_MAKE_PROGRAM}" --version OUTPUT_VARIABLE NINJA_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
string(REGEX REPLACE "[/\\\\]+$" "" WINDOWS_SDK_VERSION "$ENV{WindowsSDKVersion}")
configure_file(cmake/build-provenance.json.in build-provenance.json @ONLY)

function(character_rotation_compile_settings target)
    target_link_libraries(${target} PRIVATE D2RLPlugin::D2RLPlugin user32)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_include_directories(${target} PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set_target_properties(${target} PROPERTIES
        CXX_EXTENSIONS OFF
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/EHsc;/utf-8>"
        )
        target_link_options(${target} PRIVATE /INCREMENTAL:NO /Brepro)
    endif()
endfunction()

add_library(character_rotation SHARED src/plugin.cpp src/plugin.rc)
character_rotation_compile_settings(character_rotation)
set_target_properties(character_rotation PROPERTIES PREFIX "" OUTPUT_NAME "d2rl-character-rotation")
d2rlplugin_embed_config(
    TARGET character_rotation
    FILE "${CMAKE_CURRENT_SOURCE_DIR}/config/character-rotation.toml"
)

option(CHARACTER_ROTATION_BUILD_TESTS "Build the headless regression" ON)
set(CHARACTER_ROTATION_NATIVE_CAPTURE "" CACHE FILEPATH "Audited native .text capture for regression tests")
if(CHARACTER_ROTATION_BUILD_TESTS)
    enable_testing()
    add_executable(character_rotation_tests tests/rotation_tests.cpp)
    character_rotation_compile_settings(character_rotation_tests)
    add_test(NAME character_rotation_regression
        COMMAND character_rotation_tests)
    if(CHARACTER_ROTATION_NATIVE_CAPTURE)
        if(NOT EXISTS "${CHARACTER_ROTATION_NATIVE_CAPTURE}")
            message(FATAL_ERROR "The optional CHARACTER_ROTATION_NATIVE_CAPTURE file does not exist.")
        endif()
        file(SHA256 "${CHARACTER_ROTATION_NATIVE_CAPTURE}" capture_sha256)
        if(NOT capture_sha256 STREQUAL "7a7a887eb7f49d0731030a94963d27d6a8da2043232efeb9e584866cd7ce53ba")
            message(FATAL_ERROR "Unreviewed native capture.")
        endif()
        add_test(NAME character_rotation_native_capture
            COMMAND character_rotation_tests "${CHARACTER_ROTATION_NATIVE_CAPTURE}")
    endif()
endif()

install(TARGETS character_rotation RUNTIME DESTINATION d2rloader/plugins COMPONENT Runtime)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/packaging/runtime-files.json" runtime_inventory)
string(JSON runtime_count LENGTH "${runtime_inventory}")
math(EXPR runtime_last "${runtime_count} - 1")
foreach(index RANGE ${runtime_last})
    string(JSON document GET "${runtime_inventory}" ${index})
    install(FILES "${document}" DESTINATION d2rloader/plugins/character-rotation COMPONENT Runtime)
endforeach()

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME character-rotation)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VENDOR MadMike)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_COMPONENTS_ALL Runtime)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_ARCHIVE_RUNTIME_FILE_NAME "character-rotation-${PROJECT_VERSION}-windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
include(CPack)
