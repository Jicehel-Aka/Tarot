/**
 * @file app_main.cpp
 * @brief Point d'entree Tarot de Jicehel pour la console AKA (ESP32-S3).
 *
 * Architecture identique a pAKAman / AKAsseBricks / mAKArena :
 *   - Materiel via le composant "gamebuino" (gb_core, proprietaire I2C+ADC).
 *   - Couche core (input / graphics / audio / i18n / settings) reutilisee telle quelle.
 *   - Boucle unique ~33 fps : machine a etats du jeu + features globales.
 *
 * Features globales (identiques a pAKAman) :
 *   - Retour au loader OTA : RUN + MENU maintenus 500 ms.
 *   - Capture BMP : MENU maintenu >= 500 ms -> /sdcard/TAROT/SHOTxxxx.BMP.
 *   - Menu moderne (volume, musique, langue, commandes, recalibrage, loader) : MENU court.
 *   - Calibration du joystick au demarrage.
 *
 * Specificite Tarot : l'atlas de cartes (CARDS.BIN, BGR565) est charge en PSRAM
 * au demarrage (cards_load) ; l'ecran-titre et toutes les phases sont dans tarot_game.
 */
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "gb_common.h"
#include "gb_core.h"
#include "gb_ll_common.h"

#include "core/sdcard.h"
#include "core/input.h"
#include "core/graphics.h"
#include "core/audio.h"
#include "core/i18n.h"
#include "core/settings.h"
#include "ui/menu.h"

#include "assets/cards_asset.h"
#include "game/tarot_game.h"

// --- Globals attendus par la couche core (comme pAKAman) ---
int     volume = 200;
int     debug  = 0;                 // requis par config.h / macro DBG
gb_core g_core;

// --- Retour au loader : RUN + MENU 500 ms (reutilise l'etat deja lu) ---
static uint32_t combo_start = 0;
static void checkReturnToLoader(const Keys& k) {
    // Grace au demarrage : on ignore le combo pendant la 1re seconde, le temps que
    // l'expander I2C se stabilise (evite un declenchement sur des lectures fantomes).
    if ((esp_timer_get_time() / 1000) < 1000) { combo_start = 0; return; }

    if (k.RUN && k.MENU) {
        uint32_t now = esp_timer_get_time() / 1000;
        if (!combo_start) combo_start = now;
        else if (now - combo_start >= 500) {
            combo_start = 0;
            const esp_partition_t* loader = esp_partition_find_first(
                ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
            // IMPORTANT : ne redemarrer QUE si la partition loader contient une image
            // valide. Sinon esp_ota_set_boot_partition echoue et un esp_restart()
            // inconditionnel bouclerait ("New image failed verification").
            if (loader && esp_ota_set_boot_partition(loader) == ESP_OK) {
                esp_restart();
            } else {
                printf("Retour loader impossible : OTA_1 vide ou invalide.\n");
            }
        }
    } else combo_start = 0;
}

extern "C" void app_main(void) {
    // 1) Materiel.
    g_core.init();
    gfx_init();

    // 2) Calibration joystick (stick au repos).
    g_core.joystick.calibrate_center();

    // 3) SD + reglages persistants (langue + volume) AVANT audio.
    bool sd_ok = sd_init();
    printf("app_main: sd_init() -> %s\n", sd_ok ? "true" : "false");
    settings_load();

    // 4) Audio.
    audio_game_init();
    audio_set_volume(volume);

    // 5) Entrees + atlas de cartes en PSRAM.
    input_init();
    if (!cards_load())          // /sdcard/TAROT/CARDS.BIN -> PSRAM
        printf("app_main: cartes non chargees (SD absente ?)\n");
    if (!title_load())          // /sdcard/TAROT/TITLE.BIN -> PSRAM (ecran-titre)
        printf("app_main: ecran-titre non charge (repli texte)\n");

    srand((unsigned)esp_timer_get_time());

    static TarotGame g;
    tgame_init(g);              // ecran-titre

    uint32_t menu_press_start = 0;
    bool     menu_shot_done   = false;

    const int64_t FRAME_US = 30000;      // ~33 fps
    int64_t last = esp_timer_get_time();

    while (true) {
        int64_t nowus = esp_timer_get_time();
        if (nowus - last < FRAME_US) { vTaskDelay(1); continue; }
        last = nowus;

        Keys k;
        input_poll(k);
        uint32_t now = esp_timer_get_time() / 1000;

        // (a) Combo loader global.
        checkReturnToLoader(k);

        // (b) MENU seul : court -> menu ; long (>=500 ms) -> capture.
        if (k.MENU && !k.RUN) {
            if (!menu_press_start) { menu_press_start = now; menu_shot_done = false; }
            else if (!menu_shot_done && now - menu_press_start >= 500) {
                menu_shot_done = true;
                char shot[64];
                if (gfx_save_screenshot_bmp(shot, sizeof shot)) {
                    gfx_text_center(115, i18n::T(i18n::STR_SHOT_SAVED), COLOR_YELLOW);
                    gfx_flush();
                    vTaskDelay(pdMS_TO_TICKS(900));
                }
            }
        } else {
            if (menu_press_start && !menu_shot_done) {
                MenuAction act = menu_open(tgame_in_progress(g));
                if (act == MenuAction::StartGame)      tgame_new_game(g);
                else if (act == MenuAction::ReturnTitle) tgame_init(g);
                // Resume : on ne touche pas a l'etat courant.
            }
            menu_press_start = 0;
            menu_shot_done   = false;
        }

        // (c) Machine a etats du Tarot (titre inclus).
        tgame_update(g, k, now);
        tgame_draw(g);

        gfx_flush();
    }
}