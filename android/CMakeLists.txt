cmake_minimum_required(VERSION 3.22)

project(DowntownHoopsAndroid LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED SDL2_SOURCE_DIR)
  message(FATAL_ERROR
    "Set SDL2_SOURCE_DIR to a local SDL2 Android source checkout.")
endif()

add_subdirectory(${SDL2_SOURCE_DIR} SDL2)
add_library(DowntownHoops SHARED ../src/main.cpp)
target_include_directories(DowntownHoops PRIVATE ${SDL2_SOURCE_DIR}/include)
target_link_libraries(DowntownHoops PRIVATE SDL2 SDL2_ttf)
