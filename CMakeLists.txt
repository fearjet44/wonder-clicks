cmake_minimum_required(VERSION 3.16)
project(parade LANGUAGES C CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARADE_USE_SYSTEM_RAYLIB "Prefer a system-installed raylib (pacman -S raylib)" ON)
option(PARADE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# ---------------------------------------------------------------------------
# raylib: system package first (Arch / Omarchy ships 5.x), otherwise fetch it.
# ---------------------------------------------------------------------------
set(PARADE_RAYLIB_SOURCE "")
if(PARADE_USE_SYSTEM_RAYLIB)
  find_package(raylib 5.0 QUIET)
  if(raylib_FOUND)
    set(PARADE_RAYLIB_SOURCE "system (${raylib_VERSION})")
  endif()
endif()

if(NOT raylib_FOUND)
  include(FetchContent)
  set(FETCHCONTENT_QUIET OFF)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
  set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
  # Build the bundled GLFW with Wayland when the headers are present so the
  # fetched build behaves like the Arch package on Hyprland.
  find_program(PARADE_WAYLAND_SCANNER wayland-scanner)
  find_path(PARADE_WAYLAND_INCLUDE wayland-client.h)
  if(PARADE_WAYLAND_SCANNER AND PARADE_WAYLAND_INCLUDE)
    set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
  else()
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
  endif()
  set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
  FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
  )
  FetchContent_MakeAvailable(raylib)
  set(PARADE_RAYLIB_SOURCE "fetched (5.5)")
endif()
message(STATUS "Parade: using raylib ${PARADE_RAYLIB_SOURCE}")

# ---------------------------------------------------------------------------
# Game
# ---------------------------------------------------------------------------
add_executable(parade
  src/main.cpp
  src/app.cpp
  src/shapes.cpp
  src/font.cpp
  src/audio.cpp
  src/particles.cpp
  src/big_text.cpp
  src/vehicles.cpp
  src/princess.cpp
  src/menu_scene.cpp
  src/road_scene.cpp
  src/stage_scene.cpp
)
target_include_directories(parade PRIVATE src)
target_link_libraries(parade PRIVATE raylib)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(parade PRIVATE -Wall -Wextra -Wpedantic)
  if(PARADE_WARNINGS_AS_ERRORS)
    target_compile_options(parade PRIVATE -Werror)
  endif()
endif()

if(UNIX AND NOT APPLE)
  find_library(MATH_LIBRARY m)
  if(MATH_LIBRARY)
    target_link_libraries(parade PRIVATE ${MATH_LIBRARY})
  endif()
endif()

# ---------------------------------------------------------------------------
# Install: binary + launcher entry so it shows up in the Omarchy app menu.
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS parade RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/parade.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
