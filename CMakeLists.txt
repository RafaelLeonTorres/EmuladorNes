cmake_minimum_required(VERSION 3.21)
project(NesEmu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# .exe sin redistribuibles y optimización entre archivos (el núcleo va ~30 % más rápido)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(CheckIPOSupported)
check_ipo_supported(RESULT IPO_OK)
if(IPO_OK)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()
if(MSVC)  # inline más agresivo: el núcleo va ~10 % más rápido
  string(REPLACE "/Ob2" "/Ob3" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
endif()

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp)
file(GLOB APP_SOURCES CONFIGURE_DEPENDS src/app/*.cpp src/app/ui/*.cpp)

add_library(nescore STATIC ${CORE_SOURCES})
if(MSVC)
  target_compile_options(nescore PUBLIC /W4 /utf-8 /permissive-)
else()
  target_compile_options(nescore PUBLIC -Wall -Wextra)
endif()

# Pruebas sin pantalla: no necesitan SDL
add_executable(headless tests/headless.cpp)
target_link_libraries(headless PRIVATE nescore)
target_compile_definitions(headless PRIVATE _CRT_SECURE_NO_WARNINGS)
add_executable(cpu_nestest tests/cpu_nestest.cpp)
target_link_libraries(cpu_nestest PRIVATE nescore)

# La aplicación. SDL3: primero third_party, luego el del sistema; si no hay, se descarga y compila
set(SDL3_LOCAL "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL3-3.4.22/cmake")
if(EXISTS "${SDL3_LOCAL}/SDL3Config.cmake")
  set(SDL3_DIR "${SDL3_LOCAL}" CACHE PATH "" FORCE)
endif()
find_package(SDL3 3.4 CONFIG QUIET)
if(NOT SDL3_FOUND)
  include(FetchContent)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz)
  FetchContent_MakeAvailable(SDL3)
endif()
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
add_library(imgui STATIC
  ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp ${IMGUI_DIR}/imgui_tables.cpp ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)
if(MSVC)
  target_compile_options(imgui PRIVATE /W0 /utf-8)  # código de terceros
endif()

# Datos de la aplicación (biblioteca y config.ini), sin ventana
add_executable(app_tests tests/app_tests.cpp tests/mapper_tests.cpp src/app/library.cpp src/app/files.cpp src/app/config.cpp src/app/config_controls.cpp src/app/saves.cpp
               src/app/scaling.cpp src/app/input.cpp src/app/rewind.cpp src/app/cheats.cpp)
target_link_libraries(app_tests PRIVATE nescore SDL3::SDL3)

add_executable(NesEmu WIN32 ${APP_SOURCES})
target_link_libraries(NesEmu PRIVATE nescore imgui SDL3::SDL3)
if(WIN32 AND TARGET SDL3::SDL3-shared)
  add_custom_command(TARGET NesEmu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:NesEmu>)
endif()
