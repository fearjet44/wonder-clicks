cmake_minimum_required(VERSION 3.16)
project(parade LANGUAGES C CXX VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARADE_USE_SYSTEM_RAYLIB "Prefer a system-installed raylib (pacman -S raylib)" ON)
option(PARADE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Wayland is required to take the Super key away from Hyprland. The Arch raylib
# package is X11-only, so when the protocols are present we build raylib here.
find_package(PkgConfig QUIET)
set(PARADE_CAN_INHIBIT OFF)
if(PkgConfig_FOUND)
  pkg_check_modules(WAYLAND_CLIENT wayland-client)
endif()
find_program(WAYLAND_SCANNER wayland-scanner)
if(WAYLAND_CLIENT_FOUND AND WAYLAND_SCANNER)
  pkg_get_variable(WAYLAND_PROTOCOLS_DATADIR wayland-protocols pkgdatadir)
  set(PARADE_INHIBIT_XML
      "${WAYLAND_PROTOCOLS_DATADIR}/unstable/keyboard-shortcuts-inhibit/keyboard-shortcuts-inhibit-unstable-v1.xml")
  if(EXISTS "${PARADE_INHIBIT_XML}")
    set(PARADE_CAN_INHIBIT ON)
  endif()
endif()

# ---------------------------------------------------------------------------
# raylib: system package first, unless we need a Wayland build to hold Super.
# ---------------------------------------------------------------------------
set(PARADE_RAYLIB_SOURCE "")
if(PARADE_USE_SYSTEM_RAYLIB AND NOT PARADE_CAN_INHIBIT)
  find_package(raylib 5.0 QUIET)
  if(raylib_FOUND)
    set(PARADE_RAYLIB_SOURCE "system (${raylib_VERSION})")
  endif()
endif()

set(PARADE_BUNDLED_WAYLAND OFF)
if(NOT raylib_FOUND)
  include(FetchContent)
  set(FETCHCONTENT_QUIET OFF)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
  set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
  # Raylib's config parser marks every uncommented SUPPORT_* line as ON, including
  # flags whose value in config.h is 0. Custom frame control makes EndDrawing()
  # skip the screen swap and the input poll, so Hyprland's pings go unanswered
  # and it offers to kill the window. The busy-wait loop also pegs a core.
  set(SUPPORT_CUSTOM_FRAME_CONTROL OFF CACHE BOOL "" FORCE)
  set(SUPPORT_BUSY_WAIT_LOOP OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
  if(PARADE_CAN_INHIBIT)
    set(GLFW_BUILD_WAYLAND ON CACHE BOOL "" FORCE)
    set(PARADE_BUNDLED_WAYLAND ON)
  else()
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
  endif()
  FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
    URL_HASH SHA256=2b3ee1e2120c7a0796b33062c7e9a694dd8a8caa56a96319ac8c8ecf54a90d0b
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    PATCH_COMMAND bash -c "patch -p1 --forward --input=${CMAKE_CURRENT_SOURCE_DIR}/packaging/glfw-wayland-swap.patch || true"
  )
  FetchContent_MakeAvailable(raylib)
  # GLFW is built with Wayland, but raylib's own sources only get _GLFW_X11
  # unless we pass this. Without it GetWindowHandle() stays an X11 call and
  # the Super-key inhibitor never sees the Wayland surface.
  if(PARADE_BUNDLED_WAYLAND)
    target_compile_definitions(raylib PRIVATE _GLFW_WAYLAND)
    set(PARADE_RAYLIB_SOURCE "fetched (6.0, Wayland)")
  else()
    set(PARADE_RAYLIB_SOURCE "fetched (6.0)")
  endif()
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
  src/celebration.cpp
  src/names_config.cpp
  src/vehicles.cpp
  src/princess.cpp
  src/dino_scale.cpp
  src/dinosaurs.cpp
  src/menu_scene.cpp
  src/road_scene.cpp
  src/stage_scene.cpp
  src/dino_scene.cpp
  src/shortcut_inhibit.cpp
)
target_include_directories(parade PRIVATE src)
target_link_libraries(parade PRIVATE raylib)

# Hyprland eats the Super key before an X11 client sees it. A native Wayland
# window can ask the compositor to hand those shortcuts over.
if(PARADE_CAN_INHIBIT)
  set(PARADE_INHIBIT_HEADER "${CMAKE_CURRENT_BINARY_DIR}/keyboard-shortcuts-inhibit-client-protocol.h")
  set(PARADE_INHIBIT_CODE "${CMAKE_CURRENT_BINARY_DIR}/keyboard-shortcuts-inhibit-protocol.c")
  add_custom_command(
    OUTPUT "${PARADE_INHIBIT_HEADER}" "${PARADE_INHIBIT_CODE}"
    COMMAND "${WAYLAND_SCANNER}" client-header "${PARADE_INHIBIT_XML}" "${PARADE_INHIBIT_HEADER}"
    COMMAND "${WAYLAND_SCANNER}" private-code "${PARADE_INHIBIT_XML}" "${PARADE_INHIBIT_CODE}"
    DEPENDS "${PARADE_INHIBIT_XML}"
    VERBATIM
  )
  add_library(parade_inhibit_proto STATIC "${PARADE_INHIBIT_CODE}")
  target_include_directories(parade_inhibit_proto PUBLIC "${CMAKE_CURRENT_BINARY_DIR}")
  target_compile_definitions(parade PRIVATE PARADE_HAS_WAYLAND=1)
  if(PARADE_BUNDLED_WAYLAND)
    target_compile_definitions(parade PRIVATE PARADE_FORCE_WAYLAND=1)
  endif()
  target_include_directories(parade PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" ${WAYLAND_CLIENT_INCLUDE_DIRS})
  target_link_libraries(parade PRIVATE parade_inhibit_proto ${WAYLAND_CLIENT_LIBRARIES})
endif()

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
install(FILES packaging/parade.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)
install(FILES packaging/names.toml DESTINATION ${CMAKE_INSTALL_DATADIR}/parade)

# ---------------------------------------------------------------------------
# Tests (headless unit tests, no raylib required)
# ---------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
  add_executable(parade_names_test
    tests/names_config_test.cpp
    src/names_config.cpp
  )
  target_include_directories(parade_names_test PRIVATE src)
  target_compile_definitions(parade_names_test PRIVATE PARADE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(parade_names_test PRIVATE -Wall -Wextra -Wpedantic)
    if(PARADE_WARNINGS_AS_ERRORS)
      target_compile_options(parade_names_test PRIVATE -Werror)
    endif()
  endif()
  add_test(NAME parade_names_test COMMAND parade_names_test)

  add_executable(parade_dino_scale_test
    tests/dino_scale_test.cpp
    src/dino_scale.cpp
  )
  target_include_directories(parade_dino_scale_test PRIVATE src)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(parade_dino_scale_test PRIVATE -Wall -Wextra -Wpedantic)
    if(PARADE_WARNINGS_AS_ERRORS)
      target_compile_options(parade_dino_scale_test PRIVATE -Werror)
    endif()
  endif()
  if(UNIX AND NOT APPLE AND MATH_LIBRARY)
    target_link_libraries(parade_dino_scale_test PRIVATE ${MATH_LIBRARY})
  endif()
  add_test(NAME parade_dino_scale_test COMMAND parade_dino_scale_test)
endif()
