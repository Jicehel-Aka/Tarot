/*
  ui/menu.cpp — Menu Tarot de Jicehel (base pAKAman + option "Abandonner").
  Ajouts vs pAKAman : entree ABANDON (visible seulement en cours de partie) qui
  renvoie MenuAction::ReturnTitle ; entree SCORES masquee (pas de table v1).
  A placer dans main/ui/ du projet Tarot (remplace le menu.cpp copie de pAKAman).
*/
#include "menu.h"
#include "core/graphics.h"
#include "core/input.h"
#include "core/audio.h"
#include "core/i18n.h"
#include "core/settings.h"
#include "highscores.h"
#include "gb_core.h"
#include "gb_ll_common.h"
#include "config.h"
#include <cstdio>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern gb_core g_core;
extern int     volume;

using i18n::T;
using namespace i18n;

enum Item {
    IT_PLAY = 0,   // Jouer / Reprendre
    IT_ABANDON,    // Abandonner la partie (en jeu uniquement) -> retour titre
    IT_MUSIC,
    IT_VOLUME,
    IT_LANGUAGE,
    IT_SCORES,     // masque dans le Tarot v1
    IT_CONTROLS,
    IT_RECALIBRATE,
    IT_LOADER,
    IT_COUNT
};

static bool item_visible(int i, bool in_game){
    if (i == IT_ABANDON) return in_game;   // seulement pendant une partie
    if (i == IT_SCORES)  return false;      // pas de scores dans le Tarot v1
    return true;
}
static int step_sel(int sel, int dir, bool in_game){
    for (int k = 0; k < IT_COUNT; ++k){
        sel = (sel + dir + IT_COUNT) % IT_COUNT;
        if (item_visible(sel, in_game)) return sel;
    }
    return sel;
}
static const char* abandon_label(){
    static const char* L[5] = {"Abandonner","Quit game","Aufgeben","Abandonar","Abbandona"};
    int l = (int)get_language(); if (l < 0 || l > 4) l = 0; return L[l];
}

static void return_to_loader() {
    const esp_partition_t* loader = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
    if (loader && esp_ota_set_boot_partition(loader) == ESP_OK) esp_restart();
}
static void wait_release_B() {
    for (;;) { Keys k; input_poll(k); if (!k.B) break; vTaskDelay(pdMS_TO_TICKS(40)); }
}
static void show_controls() {
    gfx_clear(color_black);
    gfx_text(110, 10, T(STR_CONTROLS), color_yellow);
    gfx_text(20, 45,  "Stick / D-Pad : deplacer", color_white);
    gfx_text(20, 68,  "A : jouer / valider",      color_white);
    gfx_text(20, 91,  "HAUT/BAS : changer rangee",color_white);
    gfx_text(20, 114, "MENU : ce menu",           color_white);
    gfx_text(20, 137, "MENU long : capture",      color_white);
    gfx_text(20, 160, "RUN+MENU : loader",        color_white);
    gfx_text(20, 195, T(STR_BACK), color_yellow);
    gfx_flush();
    for (;;) { Keys k; input_poll(k); if (k.pressed & EXPANDER_KEY_B) break; vTaskDelay(pdMS_TO_TICKS(40)); }
}

static void draw_menu(int sel, bool in_game) {
    gfx_clear(color_black);
    gfx_text(130, 8, T(STR_MENU), color_yellow);
    char buf[40];
    const int x = 40, y0 = 40, dy = 20;
    int row = 0;
    for (int i = 0; i < IT_COUNT; ++i) {
        if (!item_visible(i, in_game)) continue;
        const char* label = "";
        switch (i) {
            case IT_PLAY:        label = T(in_game ? STR_RESUME : STR_PLAY); break;
            case IT_ABANDON:     label = abandon_label(); break;
            case IT_MUSIC:
                snprintf(buf, sizeof buf, "%s: %s", T(STR_MUSIC),
                         T(g_audio_settings.music_enabled ? STR_ON : STR_OFF));
                label = buf; break;
            case IT_VOLUME:
                snprintf(buf, sizeof buf, "%s: %d", T(STR_VOLUME), volume); label = buf; break;
            case IT_LANGUAGE:
                snprintf(buf, sizeof buf, "%s: %s", T(STR_LANGUAGE), T(STR_LANG_NAME)); label = buf; break;
            case IT_CONTROLS:    label = T(STR_CONTROLS); break;
            case IT_RECALIBRATE: label = T(STR_RECALIBRATE); break;
            case IT_LOADER:      label = T(STR_RETURN_LOADER); break;
        }
        uint16_t col = (i == sel) ? color_yellow : color_white;
        if (i == sel) gfx_text(x - 16, y0 + row * dy, ">", color_yellow);
        gfx_text(x, y0 + row * dy, label, col);
        row++;
    }
    gfx_flush();
}

MenuAction menu_open(bool in_game) {
    int sel = IT_PLAY;
    wait_release_B();
    for (;;) {
        Keys k; input_poll(k);
        if (k.pressed & EXPANDER_KEY_DOWN) { sel = step_sel(sel, +1, in_game); snd_keypress.play_tone(660,35,0.5f); }
        if (k.pressed & EXPANDER_KEY_UP)   { sel = step_sel(sel, -1, in_game); snd_keypress.play_tone(660,35,0.5f); }

        if (sel == IT_VOLUME) {
            if (k.pressed & EXPANDER_KEY_LEFT)  { if (volume > 0)   volume -= 16; audio_set_volume(volume); }
            if (k.pressed & EXPANDER_KEY_RIGHT) { if (volume < 255) volume += 16; audio_set_volume(volume); }
        } else if (sel == IT_LANGUAGE) {
            if (k.pressed & (EXPANDER_KEY_LEFT | EXPANDER_KEY_RIGHT)) { next_language(); settings_save(); snd_keypress.play_tone(880,45,0.5f); }
        } else if (sel == IT_MUSIC) {
            if (k.pressed & (EXPANDER_KEY_LEFT | EXPANDER_KEY_RIGHT)) {
                g_audio_settings.music_enabled = !g_audio_settings.music_enabled;
                if (!g_audio_settings.music_enabled) audioPMF.stop();
                settings_save(); snd_keypress.play_tone(700,45,0.5f);
            }
        }

        if (k.pressed & EXPANDER_KEY_A) {
            switch (sel) {
                case IT_PLAY:        settings_save(); return in_game ? MenuAction::Resume : MenuAction::StartGame;
                case IT_ABANDON:     settings_save(); return MenuAction::ReturnTitle;   // abandon -> titre
                case IT_MUSIC:       g_audio_settings.music_enabled = !g_audio_settings.music_enabled;
                                     if (!g_audio_settings.music_enabled) audioPMF.stop();
                                     settings_save(); snd_keypress.play_tone(700,45,0.5f); break;
                case IT_CONTROLS:    show_controls(); break;
                case IT_RECALIBRATE: g_core.joystick.calibrate_center();
                                     gfx_clear(color_black);
                                     gfx_text(60, 110, T(STR_RECALIBRATE), color_yellow);
                                     gfx_flush(); vTaskDelay(pdMS_TO_TICKS(600)); break;
                case IT_LOADER:      return_to_loader(); break;
                default: break;
            }
        }
        if (k.pressed & EXPANDER_KEY_B) {   // B : reprendre si en jeu, sinon retour titre
            settings_save();
            return in_game ? MenuAction::Resume : MenuAction::ReturnTitle;
        }
        draw_menu(sel, in_game);
        vTaskDelay(pdMS_TO_TICKS(60));
    }
}
