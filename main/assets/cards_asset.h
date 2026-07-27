/*
  assets/cards_asset.h — chargement de l'atlas de cartes (CARDS.BIN) en PSRAM.
  Modele pAKAman : la SD est montee sur /sdcard, PSRAM via heap_caps.
*/
#pragma once
#include <stdint.h>
#include <stdbool.h>

// Charge /sdcard/TAROT/CARDS.BIN (840x480 BGR565) en PSRAM et le fournit au
// module de rendu (tarot_render_set_atlas). A appeler apres sd_init().
// Retourne false si SD absente ou PSRAM insuffisante -> l'appelant peut
// basculer sur l'atlas embarque en flash (voir INTEGRATION.md).
bool cards_load(const char* path = "/sdcard/TAROT/CARDS.BIN");

// Pointeur atlas courant (PSRAM), ou nullptr si non charge.
const uint16_t* cards_atlas();

// Ecran-titre : charge /sdcard/TAROT/TITLE.BIN (320x240 BGR565) en PSRAM.
bool title_load(const char* path = "/sdcard/TAROT/TITLE.BIN");
const uint16_t* title_pixels();     // nullptr si non charge
