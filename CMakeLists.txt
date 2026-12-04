cmake_minimum_required(VERSION 3.16)
project(lvgl_simulator C CXX)

# Build with debug symbols by default (so breakpoints work) unless the user
# picked a build type. Multi-config generators (Visual Studio) ignore this.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Folder containing the C code exported from the LVGL Editor.
set(UI_DIR "${CMAKE_SOURCE_DIR}/ui" CACHE PATH "Folder with the UI exported from the LVGL Editor")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(EXECUTABLE_OUTPUT_PATH "${CMAKE_BINARY_DIR}/bin")

# LVGL is UTF-8; MSVC would otherwise read it in the system code page.
if(MSVC)
  add_compile_options(/utf-8)
  # Incremental linking routes every call through a jmp stub that the debugger steps into.
  add_link_options(/INCREMENTAL:NO)
endif()

# ---------------------------------------------------------------------------
#  LVGL (git submodule) configured with Kconfig
#
#  project.defconfig is written by the LVGL Editor from the configs in
#  manifest.json. Without it, DEFCONFIG is used.
# ---------------------------------------------------------------------------
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/lvgl/CMakeLists.txt")
  message(FATAL_ERROR "The lvgl submodule is missing. Run:\n  git submodule update --init")
endif()

if(WIN32)
  set(_default_defconfig "${CMAKE_SOURCE_DIR}/configs/windows.defconfig")
else()
  set(_default_defconfig "${CMAKE_SOURCE_DIR}/configs/sdl2.defconfig")
endif()
set(DEFCONFIG "${_default_defconfig}" CACHE STRING
    "Defconfig, or ;-separated list of fragments, used when there's no project.defconfig")
set(PROJECT_DEFCONFIG "${CMAKE_SOURCE_DIR}/project.defconfig")

set(LV_BUILD_USE_KCONFIG ON CACHE BOOL "use kconfig" FORCE)
if(EXISTS "${PROJECT_DEFCONFIG}")
  message(STATUS "Using ${PROJECT_DEFCONFIG} to build LVGL")
  set(LV_BUILD_DEFCONFIG_PATH "${PROJECT_DEFCONFIG}" CACHE PATH "path to defconfig" FORCE)
else()
  message(STATUS "No project.defconfig found, using ${DEFCONFIG} to build LVGL")
  set(LV_BUILD_DEFCONFIG_PATH "${DEFCONFIG}" CACHE PATH "path to defconfig" FORCE)
endif()

# Sets the CONFIG_LV_* variables used below. LVGL links SDL2 itself when
# CONFIG_LV_USE_SDL is set.
add_subdirectory(lvgl)

set(BACKEND_LIBS "")
if(CONFIG_LV_USE_WINDOWS)
  # LVGL's Win32 driver only needs the Win32 GDI libraries.
  list(APPEND BACKEND_LIBS gdi32 user32)
endif()

set(DEMO_LIBS "")
if(CONFIG_LV_BUILD_DEMOS)
  list(APPEND DEMO_LIBS lvgl::demos)
endif()

# ---------------------------------------------------------------------------
#  UI exported from the LVGL Editor (optional)
#
#  The exported code ships its own CMakeLists.txt that builds a `lib-ui`
#  target. It is picked up automatically when present.
# ---------------------------------------------------------------------------
set(UI_LIB "")
if(EXISTS "${UI_DIR}/CMakeLists.txt")
  message(STATUS "Found exported UI project in: ${UI_DIR}")
  add_subdirectory(${UI_DIR} ${CMAKE_BINARY_DIR}/ui)
  set(UI_LIB lib-ui)
endif()

# ---------------------------------------------------------------------------
#  Application
# ---------------------------------------------------------------------------
add_executable(${PROJECT_NAME} src/main.c src/hal.c)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE lvgl ${DEMO_LIBS} ${UI_LIB} ${BACKEND_LIBS})

# Keep the exe in bin/, not bin/<config>/, where .vscode/launch.json expects it.
set_target_properties(${PROJECT_NAME} PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<0:>")

if(UI_LIB)
  target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_UI=1)
endif()

if(WIN32)
  # Keep a console window so LVGL's log output is visible.
  if(MSVC)
    target_link_options(${PROJECT_NAME} PRIVATE "/SUBSYSTEM:CONSOLE")
  else()
    target_link_options(${PROJECT_NAME} PRIVATE "-mconsole")
  endif()
else()
  target_link_libraries(${PROJECT_NAME} PRIVATE m pthread)
endif()

# Run from the project root so the "A:ui" asset path resolves to ui/.
add_custom_target(run
  COMMAND $<TARGET_FILE:${PROJECT_NAME}>
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  DEPENDS ${PROJECT_NAME}
  VERBATIM)
