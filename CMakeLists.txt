cmake_minimum_required(VERSION 3.20)
project(rts_pathfinding LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(math_utils src/math_utils.cpp)
target_include_directories(math_utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(pathfind src/main.cpp)
target_link_libraries(pathfind PRIVATE math_utils)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
