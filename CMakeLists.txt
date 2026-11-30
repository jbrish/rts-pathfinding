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

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
