cmake_minimum_required(VERSION 3.20)
project(rts_pathfinding LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(math_utils src/math_utils.cpp)
target_include_directories(math_utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(pathfinding_map src/map.cpp)
target_include_directories(pathfinding_map PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pathfinding_map PUBLIC nlohmann_json::nlohmann_json)

add_library(pathfinding src/pathfinding.cpp)
target_include_directories(pathfinding PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pathfinding PUBLIC pathfinding_map math_utils)

add_library(visualization src/visualization.cpp)
target_include_directories(visualization PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(visualization PUBLIC pathfinding)

add_executable(pathfind src/main.cpp)
target_link_libraries(pathfind PRIVATE visualization)  # also brings in pathfinding

# API documentation: `cmake --build build --target docs` writes build/docs/html/index.html.
# The target is only created when Doxygen is installed.
find_package(Doxygen)
if(DOXYGEN_FOUND)
    set(DOXYGEN_PROJECT_NAME "rts-pathfinding")
    set(DOXYGEN_PROJECT_BRIEF "Multi-unit A* pathfinding on RiskyLab Tilemap Editor maps")
    set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs)
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_LATEX NO)
    set(DOXYGEN_USE_MDFILE_AS_MAINPAGE ${CMAKE_CURRENT_SOURCE_DIR}/README.md)
    set(DOXYGEN_IMAGE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/data/results)
    set(DOXYGEN_EXTRACT_ALL NO)
    set(DOXYGEN_EXTRACT_PRIVATE NO)
    set(DOXYGEN_EXTRACT_ANON_NSPACES YES)
    set(DOXYGEN_STRIP_FROM_PATH ${CMAKE_CURRENT_SOURCE_DIR})
    set(DOXYGEN_STRIP_FROM_INC_PATH ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)
    set(DOXYGEN_WARN_NO_PARAMDOC NO)
    doxygen_add_docs(docs
        ${CMAKE_CURRENT_SOURCE_DIR}/README.md
        ${CMAKE_CURRENT_SOURCE_DIR}/claude_summary.md
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        COMMENT "Generating API documentation with Doxygen"
    )
else()
    message(STATUS "Doxygen not found; the 'docs' target is unavailable")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
