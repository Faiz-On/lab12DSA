cmake_minimum_required(VERSION 3.16)
project(CoreRelayStarter LANGUAGES C CXX)

option(RELAY_BUILD_WINDOW "Build the raylib starter window" ON)
set(RELAY_RAYLIB_SOURCE_DIR "" CACHE PATH "Optional path to an unpacked raylib source tree")

# ---------------------------------------------------------------- functionality (no raylib)
add_library(relay_support STATIC src/relay_support.cpp)
target_include_directories(relay_support PUBLIC include)
target_compile_features(relay_support PUBLIC cxx_std_17)

# BFS planner, simulation, maze generator
add_library(relay_game STATIC src/relay_game.cpp)
target_link_libraries(relay_game PUBLIC relay_support)

# GameSession: modes, plans, ticks, status messages. The window only talks to this.
add_library(relay_session STATIC src/game_session.cpp)
target_link_libraries(relay_session PUBLIC relay_game)

add_executable(core_relay_console tests/console_check.cpp)
target_link_libraries(core_relay_console PRIVATE relay_game)

add_executable(core_relay_session_check tests/session_check.cpp)
target_link_libraries(core_relay_session_check PRIVATE relay_session)

enable_testing()
add_test(NAME console_checks COMMAND core_relay_console)
add_test(NAME session_checks COMMAND core_relay_session_check)

# ---------------------------------------------------------------- GUI (raylib window)
# The window is only built when the GUI sources (src/gui/) are present.
if(RELAY_BUILD_WINDOW AND NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/gui/widgets.cpp")
    message(STATUS "src/gui/ not found - building the game logic and tests only")
    set(RELAY_BUILD_WINDOW OFF)
endif()

if(RELAY_BUILD_WINDOW)
    if(RELAY_RAYLIB_SOURCE_DIR)
        set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
        add_subdirectory("${RELAY_RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")
    else()
        find_package(raylib CONFIG REQUIRED)
    endif()
    add_executable(core_relay
        src/main.cpp
        src/gui/widgets.cpp
        src/gui/board_view.cpp
        src/gui/panels.cpp
        src/gui/input.cpp)
    target_include_directories(core_relay PRIVATE src)
    target_link_libraries(core_relay PRIVATE relay_session raylib)
    # character sprites are loaded from assets/ next to the executable
    add_custom_command(TARGET core_relay POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:core_relay>/assets")
endif()
