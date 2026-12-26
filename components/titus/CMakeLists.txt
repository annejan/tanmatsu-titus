# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# OpenTitus, the free engine for Titus the Fox and Moktar, as an ESP-IDF
# component. sources.cmake lists what is built of the unchanged upstream
# (opentitus/, a submodule).

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
set(changed ${CMAKE_CURRENT_BINARY_DIR}/changed)
if(CMAKE_BUILD_EARLY_EXPANSION)
    # ESP-IDF reads this file twice; the first pass must make nothing.
    set(TT_CHANGED_SRCS)
else()
    tt_make_changed_sources(${changed})
endif()

idf_component_register(
    SRCS ${TT_SRCS} ${TT_CHANGED_SRCS} ${TT_ENGINE_PORT_SRCS} ${TT_PORT_SRCS} ${TT_SURFACE_SRCS}
         port/tt_input.c port/tt_tanmatsu.c
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS ${TT_SHIM} ${TT_INCS}
    PRIV_REQUIRES esp_timer esp_pm badge-bsp
                  tpk_display tpk_audio tpk_sdlog tpk_crashlog tpk_badge_hid tpk_profiler tpk_heartbeat
    LDFRAGMENTS linker.lf
)
if(CMAKE_BUILD_EARLY_EXPANSION)
    return()
endif()

# Upstream's code is not ours to fix: no warnings for it.
set_property(SOURCE ${TT_SRCS} ${TT_CHANGED_SRCS} ${TT_ENGINE_PORT_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${TT_ENGINE_OPTIONS})
set_property(SOURCE ${changed}/opentitus.c APPEND PROPERTY COMPILE_DEFINITIONS main=opentitus_main)

if(TT_RELEASE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TT_RELEASE=1)
endif()
