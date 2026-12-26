# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The port on a PC, without a window: the same engine and SDL stand-in as on
# the badge, with a script for the input (host_platform.c).
#   cmake -S host -B build-host && make -C build-host
#   build-host/tthost <data folder> <output folder> <seconds> [script]
# -DSANITIZE=ON: address and undefined behaviour checks. -DM32=ON: 32 bit, as
# the badge. -DREAL_SDL=ON: SDL 2's own surfaces in place of tt_surface.c.

cmake_minimum_required(VERSION 3.24)
project(tthost C)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(SANITIZE "Address and undefined behaviour sanitizers" OFF)
option(M32 "A 32 bit program" OFF)
option(REAL_SDL "The surfaces of SDL 2" OFF)

include(${CMAKE_CURRENT_LIST_DIR}/../components/titus/sources.cmake)
tt_make_changed_sources(${CMAKE_BINARY_DIR}/changed)

find_package(Threads REQUIRED)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()
if(M32)
    add_compile_options(-m32)
    add_link_options(-m32)
endif()

add_executable(tthost ${TT_SRCS} ${TT_CHANGED_SRCS} ${TT_ENGINE_PORT_SRCS} ${TT_PORT_SRCS} host_platform.c)
if(REAL_SDL)
    find_package(SDL2 REQUIRED)
    target_include_directories(tthost PRIVATE ${CMAKE_CURRENT_LIST_DIR}/real_sdl ${SDL2_INCLUDE_DIRS})
    target_link_libraries(tthost PRIVATE SDL2)
else()
    target_sources(tthost PRIVATE ${TT_SURFACE_SRCS})
    target_include_directories(tthost PRIVATE ${TT_SHIM})
    set_property(SOURCE ${TT_SURFACE_SRCS} APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
endif()
target_include_directories(tthost PRIVATE ${TT_INCS})
set_property(SOURCE ${TT_SRCS} ${TT_CHANGED_SRCS} ${TT_ENGINE_PORT_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${TT_ENGINE_OPTIONS})
set_property(SOURCE ${CMAKE_BINARY_DIR}/changed/opentitus.c APPEND PROPERTY COMPILE_DEFINITIONS main=opentitus_main)
set_property(SOURCE ${TT_PORT_SRCS} host_platform.c APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
target_link_libraries(tthost PRIVATE Threads::Threads m)
