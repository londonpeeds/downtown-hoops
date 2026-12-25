cmake_minimum_required(VERSION 3.16)
project(DowntownHoops LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)

add_executable(DowntownHoops src/main.cpp)
target_include_directories(DowntownHoops PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(DowntownHoops PRIVATE ${SDL2_LIBRARIES} SDL2_ttf::SDL2_ttf)
