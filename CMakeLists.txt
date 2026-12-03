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

# ---------------------------------------------------------------------------
#  LVGL (git submodule) configured by ./lv_conf.h
# ---------------------------------------------------------------------------
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/lvgl/CMakeLists.txt")
  message(FATAL_ERROR "The lvgl submodule is missing. Run:\n  git submodule update --init")
endif()

set(LV_BUILD_CONF_PATH "${CMAKE_SOURCE_DIR}/lv_conf.h" CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS ON CACHE BOOL "" FORCE)

add_subdirectory(lvgl)

# SDL2 provides the window, mouse and keyboard.
find_package(SDL2 REQUIRED)
target_include_directories(lvgl SYSTEM PUBLIC ${SDL2_INCLUDE_DIRS})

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
target_link_libraries(${PROJECT_NAME} PRIVATE lvgl lvgl::demos ${UI_LIB} ${SDL2_LIBRARIES})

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
