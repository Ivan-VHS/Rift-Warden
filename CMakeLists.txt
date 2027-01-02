cmake_minimum_required(VERSION 3.20)

# Use the static MSVC CRT so the standalone Windows package does not rely on a
# separately installed Visual C++ Redistributable.
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(RiftWarden VERSION 0.1.0 LANGUAGES C)

include(CTest)
include(FetchContent)

set(RW_RUNTIME_ART_ARCHIVE "${CMAKE_CURRENT_SOURCE_DIR}/assets/runtime_art_v1.zip")
set(RW_RUNTIME_ART_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/runtime-art")
file(GLOB RW_RUNTIME_ART_CHUNKS "${CMAKE_CURRENT_SOURCE_DIR}/assets/runtime_art_v1.zip.b64.part*")
if(EXISTS "${RW_RUNTIME_ART_ARCHIVE}")
    file(ARCHIVE_EXTRACT INPUT "${RW_RUNTIME_ART_ARCHIVE}" DESTINATION "${RW_RUNTIME_ART_DIRECTORY}")
elseif(RW_RUNTIME_ART_CHUNKS)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    execute_process(
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_runtime_art.py"
            --assets-dir "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            --output-dir "${RW_RUNTIME_ART_DIRECTORY}"
        RESULT_VARIABLE RW_RUNTIME_ART_RESULT
        OUTPUT_VARIABLE RW_RUNTIME_ART_OUTPUT
        ERROR_VARIABLE RW_RUNTIME_ART_ERROR
    )
    if(NOT RW_RUNTIME_ART_RESULT EQUAL 0)
        message(FATAL_ERROR "Runtime concept-art pack validation/extraction failed: ${RW_RUNTIME_ART_ERROR}")
    endif()
    message(STATUS "${RW_RUNTIME_ART_OUTPUT}")
else()
    message(WARNING "Runtime art pack is not present; the game will use its procedural fallback renderer.")
endif()

option(RW_FETCH_HOPE_YOU_RISE "Fetch and link the pinned HopeYouRise engine" ON)
option(RW_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(RW_FETCH_HOPE_YOU_RISE)
    set(HYR_ENABLE_JOLT_PHYSICS OFF CACHE BOOL "Disable optional Jolt backend for the first deterministic slice" FORCE)
    set(HYR_BUILD_TOOLS OFF CACHE BOOL "Do not build unrelated HYR tools" FORCE)

    FetchContent_Declare(
        hope_you_rise
        URL https://codeload.github.com/Ivan-VHS/HopeYouRise/zip/92032e44766981381f6ac9f379370caafe64c26a13e6047b396f973875dffa9d
        SOURCE_SUBDIR src/engine/hyr
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    # HopeYouRise has its own engine test matrix. Do not build that
    # internal test suite as part of this consumer application; Rift Warden
    # builds and runs its own adapter, renderer and gameplay regression tests.
    set(RW_SAVED_BUILD_TESTING "${BUILD_TESTING}")
    set(BUILD_TESTING OFF CACHE BOOL
        "Disable HopeYouRise's internal tests in the Rift Warden consumer build" FORCE)
    FetchContent_MakeAvailable(hope_you_rise)
    set(BUILD_TESTING "${RW_SAVED_BUILD_TESTING}" CACHE BOOL
        "Build Rift Warden regression tests" FORCE)
endif()

add_library(rift_warden_core STATIC
    src/fixed_duel.c
    src/campaign.c
    src/visual_mesh.c
    src/arena_geometry.c
    src/world_visual_assets.c
    include/rift_warden/fixed_duel.h
    include/rift_warden/campaign.h
    include/rift_warden/visual_mesh.h
    include/rift_warden/arena_geometry.h
    include/rift_warden/world_visual_assets.h
)
target_include_directories(rift_warden_core PUBLIC include)
target_compile_features(rift_warden_core PUBLIC c_std_17)
set_target_properties(rift_warden_core PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(NOT MSVC)
    target_link_libraries(rift_warden_core PUBLIC m)
endif()

if(TARGET hyr)
    target_sources(rift_warden_core PRIVATE
        src/hyr_input_adapter.c
        src/hyr_visual_renderer.c
        include/rift_warden/hyr_visual_renderer.h
        src/hyr_world_render.c
        src/art_catalog.c
        include/rift_warden/hyr_world_render.h
        include/rift_warden/art_catalog.h
    )
    target_link_libraries(rift_warden_core PUBLIC hyr)
    target_compile_definitions(rift_warden_core PUBLIC
        RW_HAS_HYR=1
        RW_RUNTIME_ART_DIRECTORY="${RW_RUNTIME_ART_DIRECTORY}"
    )
endif()

if(MSVC)
    target_compile_options(rift_warden_core PRIVATE /W4 /sdl)
else()
    target_compile_options(rift_warden_core PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(RW_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(rift_warden_core PUBLIC
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(rift_warden_core PUBLIC -fsanitize=address,undefined)
endif()

if(BUILD_TESTING)
    add_executable(rift_warden_tests tests/test_fixed_duel.c)
    target_link_libraries(rift_warden_tests PRIVATE rift_warden_core)
    if(MSVC)
        target_compile_options(rift_warden_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(rift_warden_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME rift-warden-fixed-duel COMMAND rift_warden_tests)

    add_executable(rift_warden_campaign_tests tests/test_campaign.c)
    target_link_libraries(rift_warden_campaign_tests PRIVATE rift_warden_core)
    if(MSVC)
        target_compile_options(rift_warden_campaign_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(rift_warden_campaign_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
        )
    endif()
    add_test(NAME rift-warden-seven-chambers-campaign COMMAND rift_warden_campaign_tests)

    if(TARGET hyr)
        add_executable(rift_warden_hyr_input_tests tests/test_hyr_input_adapter.c)
        target_link_libraries(rift_warden_hyr_input_tests PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(rift_warden_hyr_input_tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(rift_warden_hyr_input_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME rift-warden-hyr-input COMMAND rift_warden_hyr_input_tests)

        add_executable(rift_warden_hyr_world_tests tests/test_hyr_world_render.c)
        target_link_libraries(rift_warden_hyr_world_tests PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(rift_warden_hyr_world_tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(rift_warden_hyr_world_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME rift-warden-hyr-world-render COMMAND rift_warden_hyr_world_tests)
        set_tests_properties(rift-warden-hyr-world-render PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        )

        add_executable(rift_warden_art_catalog_tests tests/test_art_catalog.c)
        target_link_libraries(rift_warden_art_catalog_tests PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(rift_warden_art_catalog_tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(rift_warden_art_catalog_tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME rift-warden-runtime-art-catalog COMMAND rift_warden_art_catalog_tests)

        add_executable(rift_warden_hyr_mesh_tests tests/test_hyr_visual_renderer.c)
        target_link_libraries(rift_warden_hyr_mesh_tests PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(rift_warden_hyr_mesh_tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(rift_warden_hyr_mesh_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        endif()
        add_test(NAME rift-warden-hyr-mesh-renderer COMMAND rift_warden_hyr_mesh_tests)
    endif()

    add_executable(rift_warden_visual_mesh_tests tests/test_visual_mesh.c)
    target_link_libraries(rift_warden_visual_mesh_tests PRIVATE rift_warden_core)
    if(MSVC)
        target_compile_options(rift_warden_visual_mesh_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(rift_warden_visual_mesh_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME rift-warden-visual-mesh COMMAND rift_warden_visual_mesh_tests)
    set_tests_properties(rift-warden-visual-mesh PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

    add_executable(rift_warden_geometry_tests tests/test_arena_geometry.c)
    target_link_libraries(rift_warden_geometry_tests PRIVATE rift_warden_core)
    if(MSVC)
        target_compile_options(rift_warden_geometry_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(rift_warden_geometry_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME rift-warden-arena-geometry COMMAND rift_warden_geometry_tests)
endif()

install(TARGETS rift_warden_core ARCHIVE DESTINATION lib)
install(DIRECTORY include/rift_warden DESTINATION include)
install(DIRECTORY data/ DESTINATION share/rift-warden)


# Native Windows desktop application. Rift Warden remains an independent
# user-space game; DAK integration is a later, separate release gate.
if(WIN32)
    if(NOT TARGET hyr)
        message(FATAL_ERROR
            "The native Rift Warden desktop host requires HopeYouRise. "
            "Configure with -DRW_FETCH_HOPE_YOU_RISE=ON.")
    endif()

    if(DEFINED ENV{GITHUB_SHA} AND NOT "$ENV{GITHUB_SHA}" STREQUAL "")
        set(RW_BUILD_GIT_SHA "$ENV{GITHUB_SHA}")
    else()
        set(RW_BUILD_GIT_SHA "local")
    endif()

    add_executable(rift_warden WIN32 src/win32_main.c)
    target_link_libraries(rift_warden PRIVATE
        rift_warden_core
        user32
        gdi32
        shell32
    )
    target_compile_definitions(rift_warden PRIVATE
        WIN32_LEAN_AND_MEAN
        UNICODE
        _UNICODE
        RW_BUILD_GIT_SHA="${RW_BUILD_GIT_SHA}"
    )
    target_compile_features(rift_warden PRIVATE c_std_17)
    set_target_properties(rift_warden PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(rift_warden PRIVATE /W4 /sdl /utf-8)
    else()
        target_compile_options(rift_warden PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()

    add_custom_command(TARGET rift_warden POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:rift_warden>/assets"
        COMMENT "Copying Rift Warden OBJ/MTL assets beside the executable"
        VERBATIM
    )

    if(BUILD_TESTING)
        add_test(
            NAME rift-warden-desktop-self-test
            COMMAND $<TARGET_FILE:rift_warden> --self-test
        )
        set_tests_properties(rift-warden-desktop-self-test PROPERTIES
            WORKING_DIRECTORY "$<TARGET_FILE_DIR:rift_warden>"
        )
    endif()

    install(TARGETS rift_warden RUNTIME DESTINATION .)
    install(DIRECTORY assets/ DESTINATION assets)
endif()
