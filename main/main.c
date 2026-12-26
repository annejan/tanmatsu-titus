// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Titus the Fox and Moktar (OpenTitus) for the Tanmatsu: brings up the
// badge, reports a crash of the previous run, finds the game data on the SD
// card, asks which of the two games when both are there, and hands over to
// the game (components/titus). From tanmatsu-tyrian's main.c.
//
// The order is the port kit's (examples/minimal/main/main.c): the crash
// record first, then the SD log, the build stamp and the report. A run after
// a crash only reports it and goes back to the launcher. A message closes on
// a key press only.

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bsp/device.h"
#include "bsp/display.h"
#include "bsp/input.h"
#include "bsp/rtc.h"
#include "bsp/storage.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "pax_fonts.h"
#include "pax_gfx.h"
#include "pax_text.h"
#include "tpk_crashlog.h"
#include "tpk_heartbeat.h"
#include "tpk_sdlog.h"
#include "tt_engine.h"
#include "tt_tanmatsu.h"

static const char TAG[] = "main";

// A picture as large as the panel, turned the way the panel is, with the
// title on it. Only before the game owns the display.
static bool screen_begin(pax_buf_t* fb, size_t* h_res, size_t* v_res) {
    bsp_display_color_format_t format = 0;
    bsp_display_endianness_t   endian = 0;
    if (bsp_display_get_parameters(h_res, v_res, &format, &endian) != ESP_OK) {
        return false;
    }
    pax_buf_init(fb, NULL, *h_res, *v_res, PAX_BUF_16_565RGB);
    pax_buf_reversed(fb, endian == BSP_DISPLAY_ENDIAN_BIG);
    switch (bsp_display_get_default_rotation()) {
        case BSP_DISPLAY_ROTATION_90:
            pax_buf_set_orientation(fb, PAX_O_ROT_CCW);
            break;
        case BSP_DISPLAY_ROTATION_180:
            pax_buf_set_orientation(fb, PAX_O_ROT_HALF);
            break;
        case BSP_DISPLAY_ROTATION_270:
            pax_buf_set_orientation(fb, PAX_O_ROT_CW);
            break;
        default:
            break;
    }
    pax_background(fb, 0xFF000000);
    pax_draw_text(fb, 0xFFD0A040, pax_font_sky_mono, 24, 48, 40, "Titus the Fox");
    return true;
}

static void screen_end(pax_buf_t* fb, size_t h_res, size_t v_res, const char* footer) {
    pax_draw_text(fb, 0xFFA0A0A0, pax_font_sky_mono, 16, 48, pax_buf_get_height(fb) - 56, footer);
    bsp_display_blit(0, 0, h_res, v_res, pax_buf_get_pixels(fb));
    bsp_display_wait(UINT32_MAX);
    pax_buf_destroy(fb);
}

static void show_screen(const char* message, const char* footer) {
    pax_buf_t fb    = {0};
    size_t    h_res = 0, v_res = 0;
    if (screen_begin(&fb, &h_res, &v_res)) {
        pax_draw_text(&fb, 0xFFFFFFFF, pax_font_sky_mono, 16, 48, 80, message);
        screen_end(&fb, h_res, v_res, footer);
    }
}

// Shows a message until a key goes down, then returns to the launcher.
static void fatal_message(const char* message) {
    ESP_LOGE(TAG, "%s", message);
    tpk_sdlog_flush();
    show_screen(message, "Press any key to return to the launcher");
    QueueHandle_t queue = NULL;
    if (bsp_input_get_queue(&queue) == ESP_OK) {
        // A key that was down when the game stopped is released about now:
        // that is not an answer. A mouse sends no scancodes.
        vTaskDelay(pdMS_TO_TICKS(500));
        xQueueReset(queue);
        bsp_input_event_t event;
        while (xQueueReceive(queue, &event, portMAX_DELAY) == pdTRUE) {
            if (event.type == INPUT_EVENT_TYPE_SCANCODE &&
                (event.args_scancode.scancode & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) == 0) {
                break;
            }
        }
    }
    tpk_sdlog_stop();
    bsp_device_restart_to_launcher();
}

// The BSP owns the SD card. A card that was busy in the launcher a moment ago
// can need a second try.
static esp_err_t mount_sd_card(void) {
    esp_err_t err = ESP_FAIL;
    for (int attempt = 0; attempt < 3; attempt++) {
        err = bsp_storage_mount(BSP_STORAGE_TYPE_SDCARD, TT_SD_MOUNT);
        if (err == ESP_OK) {
            return ESP_OK;
        }
        ESP_LOGW(TAG, "SD mount attempt %d failed: %s", attempt + 1, esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    return err;
}

static bool exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

#define DATA_HELP                                              \
    "Copy the folders FOX and MOKTAR of Titus the Fox to the\n" \
    "folder " TT_FOLDER " on the SD card. The GOG release has them:\n" \
    "see the README."

// The two games of the GOG release, in its folders. The files of one game
// may also lie in the folder itself.
typedef struct {
    const char* dir;
    const char* saves;
    const char* title;
} game_t;

static const game_t games[] = {
    {TT_GAME_DIR "/FOX", TT_SAVE_DIR "/titus", "Titus the Fox: To Marrakech and Back"},
    {TT_GAME_DIR "/MOKTAR", TT_SAVE_DIR "/moktar", "Lagaf': Les Aventures de Moktar"},
    {TT_GAME_DIR, TT_SAVE_DIR, "The game in " TT_FOLDER},
};
#define GAMES ((int)(sizeof(games) / sizeof(games[0])))

static bool game_there(const game_t* game) {
    char path[80];
    snprintf(path, sizeof(path), "%s/LEVEL0.SQZ", game->dir);
    return exists(path);
}

// The number of a game, or -1: back to the launcher.
static int choose_game(const int* found, int count) {
    // For a run with nobody there: game.txt with the number of the line.
    FILE* f      = fopen(TT_GAME_DIR "/game.txt", "r");
    int   number = 0;
    if (f != NULL) {
        const bool ok = fscanf(f, "%d", &number) == 1 && number >= 1 && number <= count;
        fclose(f);
        if (ok) {
            return found[number - 1];
        }
    }
    QueueHandle_t queue = NULL;
    if (count == 1 || bsp_input_get_queue(&queue) != ESP_OK) {
        return found[0];
    }
    int  at     = 0;
    bool redraw = true;
    for (;;) {
        if (redraw) {
            char text[300];
            int  n = snprintf(text, sizeof(text), "Which game?\n\n");
            for (int i = 0; i < count; i++) {
                n += snprintf(text + n, sizeof(text) - (size_t)n, "%s %d  %s\n\n", i == at ? ">" : " ", i + 1,
                              games[found[i]].title);
            }
            show_screen(text, "Arrows and Enter, or a number. Esc: the launcher");
            redraw = false;
        }
        bsp_input_event_t event;
        if (xQueueReceive(queue, &event, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        if (event.type == INPUT_EVENT_TYPE_ACTION && event.args_action.state &&
            event.args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON) {
            return -1;
        }
        if (event.type != INPUT_EVENT_TYPE_SCANCODE) {
            continue;
        }
        const uint32_t code = event.args_scancode.scancode;
        if (code == BSP_INPUT_SCANCODE_ESC) {
            return -1;
        } else if (code == BSP_INPUT_SCANCODE_ENTER || code == BSP_INPUT_SCANCODE_SPACE) {
            return found[at];
        } else if (code >= BSP_INPUT_SCANCODE_1 && code < BSP_INPUT_SCANCODE_1 + (uint32_t)count) {
            return found[code - BSP_INPUT_SCANCODE_1];
        } else if (code == BSP_INPUT_SCANCODE_ESCAPED_GREY_DOWN || code == BSP_INPUT_SCANCODE_ESCAPED_GREY_UP) {
            at     = (at + (code == BSP_INPUT_SCANCODE_ESCAPED_GREY_DOWN ? 1 : count - 1)) % count;
            redraw = true;
        }
    }
}

void app_main(void) {
    const bool crashed = tpk_crashlog_pending();

    // Never erase NVS here: the launcher's settings (WiFi) live in it.
    nvs_flash_init();

    const bsp_configuration_t bsp_configuration = {
        .display =
            {
                .requested_color_format = BSP_DISPLAY_COLOR_FORMAT_16_565RGB,
                .num_fbs                = 2,  // the PPA draws into one while the other is on screen
            },
    };
    esp_err_t res = bsp_device_initialize(&bsp_configuration);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize the BSP: %s", esp_err_to_name(res));
        bsp_device_restart_to_launcher();
        return;
    }

    if (mount_sd_card() != ESP_OK) {
        if (crashed) {
            bsp_device_restart_to_launcher();
        }
        fatal_message("No SD card found.\n\n" DATA_HELP);
        return;
    }

    mkdir(TT_GAME_DIR, 0777);
    mkdir(TT_SAVE_DIR, 0777);
#ifndef TT_RELEASE
    // No serial console on the Tanmatsu: the log goes to the card.
    tpk_sdlog_start(TT_GAME_DIR "/log.txt", TT_GAME_DIR "/log.old.txt");
#endif
    esp_log_level_set("BADGE_HID_HOST", ESP_LOG_WARN);

    // The build stamp changes at every link: it names the build of this log.
    const esp_app_desc_t* app = esp_app_get_description();
    char                  elf[17];
    esp_app_get_elf_sha256(elf, sizeof(elf));
    ESP_LOGI(TAG, "OpenTitus for Tanmatsu %s, ELF %s", app->version, elf);

    // A crash early in start-up must not take its own report with it.
    tpk_crashlog_report();
    tpk_crashlog_report_stall();
    tpk_sdlog_flush();
    if (crashed) {
        // For a test with nobody there: does nothing without a record.
        tpk_heartbeat_note_crash(TT_RECORD);
        // This run only reports the crash of the previous one.
        tpk_sdlog_stop();
        bsp_device_restart_to_launcher();
        return;
    }

    int found[GAMES], count = 0;
    for (int i = 0; i < GAMES; i++) {
        if (game_there(&games[i])) {
            found[count++] = i;
        }
    }
    if (count == 0) {
        fatal_message("Game data not found.\n\n" DATA_HELP);
        return;
    }
    const int number = choose_game(found, count);
    if (number < 0) {
        tpk_sdlog_stop();
        bsp_device_restart_to_launcher();
        return;
    }
    const game_t* game = &games[number];
    mkdir(game->saves, 0777);
    tt_tanmatsu_set_folders(game->dir, game->saves);
    const char* missing = tt_missing_file();
    if (missing != NULL) {
        char text[400];
        snprintf(text, sizeof(text), "Game data not found: %s\n\n%s", missing, DATA_HELP);
        fatal_message(text);
        return;
    }

    // The first screen of the game says the year.
    bsp_rtc_update_time();

    show_screen("Loading...", "Power button: leave the game");
    tpk_sdlog_flush();
    tt_tanmatsu_start(fatal_message);
}
