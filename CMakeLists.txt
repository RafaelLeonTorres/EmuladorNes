cmake_minimum_required(VERSION 3.21)
project(NesEmu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp)
file(GLOB APP_SOURCES CONFIGURE_DEPENDS src/app/*.cpp)

add_library(nescore STATIC ${CORE_SOURCES})
if(MSVC)
  target_compile_options(nescore PUBLIC /W4 /utf-8 /permissive-)
else()
  target_compile_options(nescore PUBLIC -Wall -Wextra)
endif()

# Pruebas sin pantalla: no necesitan SDL
add_executable(headless tests/headless.cpp)
target_link_libraries(headless PRIVATE nescore)
add_executable(cpu_nestest tests/cpu_nestest.cpp)
target_link_libraries(cpu_nestest PRIVATE nescore)

# La aplicación. Si SDL3 no está instalado, se descarga y compila
find_package(SDL3 3.4 CONFIG QUIET)
if(NOT SDL3_FOUND)
  include(FetchContent)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz)
  FetchContent_MakeAvailable(SDL3)
endif()
add_executable(NesEmu WIN32 ${APP_SOURCES})
target_link_libraries(NesEmu PRIVATE nescore SDL3::SDL3)
if(WIN32 AND TARGET SDL3::SDL3-shared)
  add_custom_command(TARGET NesEmu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:NesEmu>)
endif()
