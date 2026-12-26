# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-3.0-or-later
#
# What is built of the unchanged OpenTitus (opentitus/, a submodule), for the
# badge (CMakeLists.txt) and for a PC (host/CMakeLists.txt). Some files are
# copied into the build folder with a change; the submodule stays as it is.

set(TT_BASE ${CMAKE_CURRENT_LIST_DIR})
set(TT_ENGINE ${TT_BASE}/opentitus)
set(TT_SRC ${TT_ENGINE}/src)

if(NOT EXISTS ${TT_ENGINE}/opentitus.c)
    message(FATAL_ERROR "OpenTitus is missing. Run: git submodule update --init")
endif()

# window.c: port/tt_window.c. opl/: port/tt_opl.c and opl2/.
set(TT_CHANGED opentitus.c audio.c draw.c engine.c menu.c scroll.c sqz.c)
file(GLOB TT_SRCS ${TT_SRC}/*.c)
list(FILTER TT_SRCS EXCLUDE REGEX "/(window|audio|draw|engine|menu|scroll|sqz)\\.c$")

# Replaces text in a copy of an engine file, and stops when the text is not
# there: an update of the engine must not lose a change without a word.
function(tt_change file old new)
    file(READ ${file} text)
    string(FIND "${text}" "${old}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Not found in ${file}: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" text "${text}")
    file(WRITE ${file} "${text}")
endfunction()

# tt_make_changed_sources(<folder>): sets TT_CHANGED_SRCS.
function(tt_make_changed_sources folder)
    file(MAKE_DIRECTORY ${folder}/new)
    foreach(name ${TT_CHANGED})
        set(from ${TT_SRC}/${name})
        if(name STREQUAL "opentitus.c")
            set(from ${TT_ENGINE}/opentitus.c)
        endif()
        # CMake runs again when one of them changes.
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${from})
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy ${from} ${folder}/new/${name})
    endforeach()
    set(new ${folder}/new)

    # The game is told by its files: no game.conf.
    tt_change(${new}/opentitus.c "readconfig(\"game.conf\")" "tt_config()")
    # Esc in a level goes to the menu, and not out of the program.
    tt_change(${new}/opentitus.c "retval = playtitus(retval - 1);
            if (retval < 0)
                state = 0;" "retval = playtitus(retval - 1);
            if (retval == TITUS_ERROR_QUIT && !tt_quit_sent()) {
                g_scroll_px_offset = 0;
                SELECT_MUSIC(15);
            } else if (retval < 0)
                state = 0;")
    tt_change(${new}/opentitus.c "#include \"objects.h\"" "#include \"objects.h\"
#include \"globals.h\"")

    # The music comes from the game's program (port/tt_music.c). Without it
    # the engine follows a null pointer; it plays without sound then.
    tt_change(${new}/audio.c "ifp = fopen(\"music.bin\", \"rb\");" "ifp = NULL;")
    tt_change(${new}/audio.c "if (ifp == NULL) {
            sprintf(lasterror, \"Error: music.bin not found!\\n\");
            return (TITUS_ERROR_FILE_NOT_FOUND);
        } else {" "if (ifp != NULL) {")
    tt_change(${new}/audio.c "load_file(\"music.bin\", &(sdl_player_data.aad.data));
    if (sdl_player_data.aad.data_size < 0) {" "tt_music_load(&(sdl_player_data.aad.data), &seg_reduction);
    if (sdl_player_data.aad.data_size < 0) {
        AUDIOMODE = 0;")
    tt_change(${new}/audio.c "    FX_TIME = 15;" "    if (tt_music_effects() == NULL) return 0;
    FX_TIME = 15;")
    # The effects have a table of their own (port/tt_music.c).
    tt_change(${new}/audio.c "    tmp1 = SFX_OFFSET;" "    raw_data = (unsigned char *)tt_music_effects();
    if (raw_data == NULL) return 0;
    tmp1 = 0;")
    tt_change(${new}/audio.c "#include \"globals.h\"" "#include \"tt_music.h\"
#include \"globals.h\"")
    tt_change(${new}/audio.c "    if (song_type[song_number] == 0) {" "    if (raw_data == NULL) return;
    if (song_type[song_number] == 0) {")

    # The time to wait is unsigned: a picture that is late, or one after a
    # wait for a key, would wait for 49 days.
    tt_change(${new}/draw.c "    uint32_t delay = context->TARGET_CLOCK - now;
    if(delay < 0) {
        delay = tick_delay;
    }" "    int32_t delay = context->TARGET_CLOCK - now;
    if(delay < -100) {
        context->TARGET_CLOCK = now;
    }
    else if(delay <= 0) {
    }")

    # A level's numbers are used before they are set (the friction).
    tt_change(${new}/engine.c "    level.lives = 2;" "    memset(&level, 0, sizeof(level));
    level.lives = 2;")
    tt_change(${new}/engine.c "level.levelid = getlevelid(level.levelnumber);"
        "level.levelid = getlevelid(level.levelnumber);
        tt_level_reached(level.levelnumber);")

    # The code screen has lost its keys since SDL 1.2, and never ends.
    tt_change(${new}/menu.c "                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    return (-1);
                }" "                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    return (0);
                }
                i = tt_code_key(code, i, event.key.keysym.scancode);")
    # 128 KB lost each time.
    tt_change(${new}/menu.c "    return (curlevel);" "    SDL_FreeSurface(image);
    return (curlevel);")

    # The callers free what is there after an error too.
    tt_change(${new}/sqz.c "    FILE *ifp;
" "    FILE *ifp;
    *output = NULL;
")

    # The last level of both games (LEVELG) has its limit at the left side of the map: the
    # right end of the camera's way came before the left one, and the engine
    # looked for a place between them for ever.
    tt_change(${new}/scroll.c "    if(camera_position > rlimit || player_position > rlimit) {" "    if(rlimit < 160) {
        rlimit = 160;
    }
    if(camera_position > rlimit || player_position > rlimit) {")

    # Only a real change touches the file that the compiler reads.
    set(made)
    foreach(name ${TT_CHANGED})
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${new}/${name} ${folder}/${name})
        list(APPEND made ${folder}/${name})
    endforeach()
    set(TT_CHANGED_SRCS ${made} PARENT_SCOPE)
endfunction()

set(TT_PORT_SRCS
    ${TT_BASE}/port/tt_sdl.c
    ${TT_BASE}/port/tt_files.c
    ${TT_BASE}/port/tt_music.c
    ${TT_BASE}/port/tt_opl.c
    ${TT_BASE}/port/tt_pad.c
    ${TT_BASE}/port/tt_script.c
    ${TT_BASE}/port/tt_settings.c
    ${TT_BASE}/port/tt_stats.c
    ${TT_BASE}/opl2/adlibemu.c
)
set(TT_SURFACE_SRCS ${TT_BASE}/port/tt_surface.c)
# These see the engine's headers and are built as engine files.
set(TT_ENGINE_PORT_SRCS ${TT_BASE}/port/tt_window.c ${TT_BASE}/port/tt_config.c)

set(TT_SHIM ${TT_BASE}/shim)
set(TT_INCS ${TT_BASE}/port ${TT_BASE}/opl2 ${TT_ENGINE}/opl)

# The engine was written on x86, where char has a sign. It has a malloc.h of
# its own, which <malloc.h> must not find: -iquote and not an include folder.
set(TT_ENGINE_OPTIONS -w -std=gnu17 -fsigned-char -iquote ${TT_SRC} -include ${TT_BASE}/port/tt_prefix.h)
