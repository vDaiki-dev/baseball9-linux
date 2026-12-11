cmake_minimum_required(VERSION 3.16)
project(baseball9-linux LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

add_executable(baseball9 src/main.cpp)
target_include_directories(baseball9 PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(baseball9 PRIVATE ${SDL2_LIBRARIES} m)

install(TARGETS baseball9 RUNTIME DESTINATION bin)
install(DIRECTORY assets DESTINATION share/baseball9)
