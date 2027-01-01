cmake_minimum_required(VERSION 3.20)

project(RiftWarden VERSION 0.2.0 LANGUAGES C)

include(CTest)
include(FetchContent)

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
        GIT_REPOSITORY https://github.com/Ivan-VHS/HopeYouRise.git
        GIT_TAG 3a66ce6fe97b7a393c1bc4d063dd30db9b7eb17caa0ca326ea5c68cd053174c0
        GIT_SHALLOW FALSE
        SOURCE_SUBDIR src/engine/hyr
    )
    FetchContent_MakeAvailable(hope_you_rise)
endif()

add_library(rift_warden_core STATIC
    src/fixed_duel.c
    src/presentation.c
    src/visual_mesh.c
    src/arena_geometry.c
    include/rift_warden/fixed_duel.h
    include/rift_warden/presentation.h
    include/rift_warden/visual_mesh.h
    include/rift_warden/arena_geometry.h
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
        include/rift_warden/hyr_input_adapter.h
        include/rift_warden/hyr_visual_renderer.h
    )
    target_link_libraries(rift_warden_core PUBLIC hyr)
    target_compile_definitions(rift_warden_core PUBLIC RW_HAS_HYR=1)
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
    function(rw_add_test target source test_name)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE rift_warden_core)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME ${test_name} COMMAND ${target})
    endfunction()

    rw_add_test(rift_warden_tests tests/test_fixed_duel.c rift-warden-fixed-duel)
    rw_add_test(rift_warden_presentation_tests tests/test_presentation.c rift-warden-presentation)
    rw_add_test(rift_warden_visual_tests tests/test_visual_mesh.c rift-warden-visual-mesh)
    rw_add_test(rift_warden_geometry_tests tests/test_arena_geometry.c rift-warden-arena-geometry)

    set_tests_properties(rift-warden-visual-mesh PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME rift-warden-content
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_content.py)
        add_test(NAME rift-warden-assets
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_assets.py)
    endif()

    if(TARGET hyr)
        rw_add_test(rift_warden_hyr_input_tests tests/test_hyr_input_adapter.c rift-warden-hyr-input)
        rw_add_test(rift_warden_hyr_visual_tests tests/test_hyr_visual_renderer.c rift-warden-hyr-visual-renderer)
    endif()
endif()

install(TARGETS rift_warden_core ARCHIVE DESTINATION lib)
install(DIRECTORY include/rift_warden DESTINATION include)
install(DIRECTORY data/ DESTINATION share/rift-warden)
install(DIRECTORY assets/ DESTINATION share/rift-warden/assets)
install(FILES audio/cues.v1.json DESTINATION share/rift-warden/audio)
