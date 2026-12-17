cmake_minimum_required(VERSION 3.29)
project(CharacterRotation VERSION 1.0.1 LANGUAGES CXX RC)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Character Rotation requires Windows x64.")
endif()

include(FetchContent)
set(D2RLPLUGIN_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Build SDK tests" FORCE)
FetchContent_Declare(
    D2RLoaderPluginSDK
    GIT_REPOSITORY https://github.com/D2RLoader/PluginSDK.git
    GIT_TAG 8d6bf3633554800f0f870d9ae84fc1935ce223a3
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(D2RLoaderPluginSDK)

function(character_rotation_compile_settings target)
    target_link_libraries(${target} PRIVATE D2RLPlugin::D2RLPlugin user32)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_include_directories(${target} PRIVATE src)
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

option(CHARACTER_ROTATION_BUILD_TESTS "Build the native-capture headless regression" OFF)
set(CHARACTER_ROTATION_NATIVE_CAPTURE "" CACHE FILEPATH "Audited native .text capture for regression tests")
if(CHARACTER_ROTATION_BUILD_TESTS)
    if(NOT EXISTS "${CHARACTER_ROTATION_NATIVE_CAPTURE}")
        message(FATAL_ERROR "Set CHARACTER_ROTATION_NATIVE_CAPTURE to the audited .text capture.")
    endif()
    enable_testing()
    add_executable(character_rotation_tests tests/rotation_tests.cpp)
    character_rotation_compile_settings(character_rotation_tests)
    add_test(NAME character_rotation_regression
        COMMAND character_rotation_tests "${CHARACTER_ROTATION_NATIVE_CAPTURE}")
endif()

install(TARGETS character_rotation RUNTIME DESTINATION d2rloader/plugins COMPONENT Runtime)
install(FILES
    README.md CHANGELOG.md LICENSE SDK-LICENSE.txt THIRD_PARTY_NOTICES.md
    HOOK_INVENTORY.md HOOK_INVENTORY_TEMPLATE.md TESTING.md NATIVE_CONTRACT.md VALIDATION.md
    DESTINATION d2rloader/plugins/character-rotation COMPONENT Runtime
)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME character-rotation)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VENDOR MadMike)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_COMPONENTS_ALL Runtime)
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_ARCHIVE_RUNTIME_FILE_NAME "character-rotation-${PROJECT_VERSION}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
include(CPack)
