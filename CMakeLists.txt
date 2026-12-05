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
#  LVGL (git submodule) configured by ./lv_conf.h
#
#  The LVGL Editor overwrites lv_conf.h with the config picked from
#  manifest.json. Without the Editor, edit it directly.
# ---------------------------------------------------------------------------
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/lvgl/CMakeLists.txt")
  message(FATAL_ERROR "The lvgl submodule is missing. Run:\n  git submodule update --init")
endif()

set(LV_CONF "${CMAKE_SOURCE_DIR}/lv_conf.h")
set(LV_BUILD_CONF_PATH "${LV_CONF}" CACHE PATH "" FORCE)

# LVGL reads lv_conf.h into the CONFIG_LV_* variables used below with a Python
# script, and links what lv_conf.h enables, e.g. SDL2 when LV_USE_SDL is set.
# With MSVC the script also needs the pcpp Python package.
find_package(Python COMPONENTS Interpreter QUIET)
set(_python_ok ${Python_Interpreter_FOUND})
if(_python_ok AND MSVC)
  execute_process(COMMAND ${Python_EXECUTABLE} -c "import pcpp"
                  RESULT_VARIABLE _pcpp_result OUTPUT_QUIET ERROR_QUIET)
  if(NOT _pcpp_result EQUAL 0)
    set(_python_ok FALSE)
  endif()
endif()

if(_python_ok)
  set(LV_BUILD_SET_CONFIG_OPTS ON CACHE BOOL "parse lv_conf.h" FORCE)
else()
  message(WARNING
    "Fallback mode: Python 3 was not found (or the pcpp package WITH msvc), so "
    "lv_conf.h is read with a simple regex instead a more reliable mechanizm."
    "Install Python 3 (with MSVC also run: `pip install pcpp`) and configure again.")
  set(LV_BUILD_SET_CONFIG_OPTS OFF CACHE BOOL "parse lv_conf.h" FORCE)

  # The same symbols LVGL's scripts/generate_cmake_variables.py exports.
  file(STRINGS "${LV_CONF}" _conf_lines
       REGEX "^#define +(LV_USE|LV_BUILD|LV_[0-9A-Z_]+_USE)[0-9A-Z_]* +[01] *$")
  foreach(_line IN LISTS _conf_lines)
    string(REGEX REPLACE "^#define +([0-9A-Z_]+) +([01]) *$" "\\1;\\2" _pair "${_line}")
    list(GET _pair 0 _name)
    list(GET _pair 1 _value)
    set(CONFIG_${_name} ${_value})
  endforeach()

  # LVGL declares some of these with option() and a default. Let option()
  # keep the values set above instead of replacing them with that default.
  set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
  # Configure again when lv_conf.h changes.
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LV_CONF}")
endif()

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
