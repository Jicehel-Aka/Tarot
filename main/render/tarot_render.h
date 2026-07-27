/*
  render/tarot_render.h — dessin des cartes du Tarot de Jicehel sur la console AKA.

  S'appuie sur la facade graphique du modele pAKAman (core/graphics.h) :
  le blit passe par lcd_draw_partial_bitmap(), qui extrait un sous-rectangle de
  l'atlas. Les pixels sont deja en BGR565 (== lcd_color_rgb), aucune conversion.

  L'atlas (CARDS.BIN, 840x480) est charge en PSRAM par assets/cards_asset.cpp,
  puis fourni ici via tarot_render_set_atlas().
*/
#pragma once
#include <stdint.h>
#include "tarot_core.hpp"     // tarot::Card, tarot::Hand

// Fournit le pointeur atlas (BGR565, 840x480) charge en PSRAM.
void tarot_render_set_atlas(const uint16_t* atlas_bgr565);
bool tr_atlas_ready();                 // false -> rendu de repli (texte) actif

// Une carte face visible / un dos, coin haut-gauche en (x,y). 60x80.
void tr_draw_card(int x, int y, tarot::Card c);
void tr_draw_back(int x, int y);

// Main du joueur en eventail horizontal : seule la bande gauche (reveal px) de
// chaque carte apparait, la derniere entierement. La carte 'selected' est
// surelevee de 'lift' px et redessinee au-dessus (entierement lisible).
// Renvoie la largeur totale occupee (px), pratique pour centrer.
int  tr_draw_hand(int x, int y, const tarot::Card* cards, int n,
                  int reveal = 20, int selected = -1, int lift = 8);

// Rangee de dos (main d'un adversaire / chien cache) en eventail.
int  tr_draw_backs(int x, int y, int n, int reveal = 14);

// Carte jouee au centre (tapis) avec petit liseré pour la lisibilite.
void tr_draw_table_card(int x, int y, tarot::Card c);
