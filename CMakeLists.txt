cmake_minimum_required(VERSION 3.21)

########################################################################################################################
## Children of Lilith SKSE
##
## A native replacement for the Papyrus layer of Children of Lilith (Nexus 68638).
## Phase 0 is measurement only: it resolves forms, classifies race / vampire / beast state natively, and
## changes no behaviour. See START_HERE.md.
##
## One source tree, one DLL per runtime. `se` is 1.5.97 only; `flatrim` is SE + AE in one binary.
## Never enable both SE and AE from the `se` preset - use `flatrim` for that.

project(
    ChildrenOfLilithSKSE
    VERSION 0.1.0
    DESCRIPTION "Children of Lilith: native script replacement"
    LANGUAGES CXX)

set(PLUGIN_DLL_NAME "ChildrenOfLilith_SKSE")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

########################################################################################################################
## Runtime selection
########################################################################################################################
option(SKYRIM_SE "Build for Skyrim SE (1.5.97)" ON)
option(SKYRIM_AE "Build for Skyrim AE (1.6.x / 1.7.x)" OFF)
option(SKYRIM_VR "Build for Skyrim VR" OFF)

if(NOT SKYRIM_SE AND NOT SKYRIM_AE AND NOT SKYRIM_VR)
    message(FATAL_ERROR "Enable at least one runtime.")
endif()

# VR is not supported by this project: CommonLibSSE-NG resolves VR relocations as raw offsets
# rather than address-library IDs, and no VR binary exists on this machine to derive them from.
if(SKYRIM_VR)
    message(FATAL_ERROR "VR is not supported by this project. See START_HERE.md.")
endif()

set(ENABLE_SKYRIM_SE ${SKYRIM_SE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ${SKYRIM_AE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)

set(BUILD_TESTS OFF CACHE BOOL "Disable CommonLibSSE tests in consumer builds." FORCE)

add_subdirectory(lib/commonlibsse-ng CommonLibSSE EXCLUDE_FROM_ALL)

include("${CMAKE_CURRENT_SOURCE_DIR}/lib/commonlibsse-ng/cmake/CommonLibSSE.cmake")

set(CommonLibSSE_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/lib/commonlibsse-ng/include")

########################################################################################################################
## Sources
########################################################################################################################
set(headers
    src/PCH.h
    src/Settings.h
    src/Races.h)

set(sources
    src/plugin.cpp
    src/Races.cpp
    src/Settings.cpp)

add_commonlibsse_plugin(${PROJECT_NAME}
    NAME "Children of Lilith SKSE"
    SOURCES ${headers} ${sources}
    AUTHOR "VR3039x"
    USE_ADDRESS_LIBRARY)

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "${PLUGIN_DLL_NAME}")

target_include_directories(${PROJECT_NAME}
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src")

# The PCH is mandatory: CommonLibSSE-NG's generated plugin translation unit depends on it to bring
# in <functional> and the rest of the std library. Keep src/PCH.h small; <format> and <thread> are
# deliberately not in it, because every heavy header multiplies into the .pch file.
target_precompile_headers(${PROJECT_NAME}
    PRIVATE
        src/PCH.h)

########################################################################################################################
## Output
########################################################################################################################
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/dist"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:${PROJECT_NAME}>"
            "${CMAKE_CURRENT_SOURCE_DIR}/dist/${PLUGIN_DLL_NAME}.dll"
    COMMENT "Copying ${PLUGIN_DLL_NAME}.dll to dist/")

# No .pdb is produced by a Release build, so copying one here would fail the post-build step.
