/*
  render/table_layout.h — placement des zones de jeu sur l'ecran 320x240.

  Repere : joueur humain = siege 0, en bas. Adversaires en dos, en haut/cotes.
  Le pli en cours s'affiche au centre, une carte par siege.
*/
#pragma once
#include "render/atlas_layout.h"

namespace tlayout {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

// ---- Main du joueur (bas de l'ecran), jusqu'a 2 rangees de 16 cartes ----
struct Slot { int x, y; };

// Calcule la position de la i-eme carte de la main humaine (n cartes).
// Rangees de 16 max, revele 20px ; 2e rangee au-dessus si n>16.
inline Slot hand_slot(int i, int n, int reveal = tcards::REVEAL_W) {
    const int per_row = SCREEN_W / reveal;              // 16
    int row = i / per_row, col = i % per_row;
    int rows = (n + per_row - 1) / per_row;
    int y0 = SCREEN_H - tcards::CARD_H - 2;             // rangee du bas
    int y  = y0 - (rows - 1 - row) * 26;               // rangees empilees (26px de decalage vertical)
    return { col * reveal + 2, y };
}

// ---- Sieges adversaires (dos en eventail) selon le nombre de joueurs ----
// Renvoie le coin haut-gauche de la zone de dos du siege s (1..nb-1).
inline Slot opponent_anchor(int seat, int nb) {
    switch (nb) {
        case 3: return seat == 1 ? Slot{ 4, 2 } : Slot{ 176, 2 };          // 2 adv. en haut
        case 4: if (seat == 1) return { 2, 70 };                            // gauche
                if (seat == 2) return { 90, 2 };                            // haut
                return { 258, 70 };                                         // droite
        default: /* 5 */
                if (seat == 1) return { 2, 90 };
                if (seat == 2) return { 40, 2 };
                if (seat == 3) return { 200, 2 };
                return { 258, 90 };
    }
}

// ---- Emplacement de la carte jouee par le siege s au centre du tapis ----
inline Slot trick_slot(int seat, int nb) {
    const int cx = SCREEN_W / 2 - tcards::CARD_W / 2;   // 130
    const int cy = SCREEN_H / 2 - tcards::CARD_H / 2;   // 80
    if (seat == 0) return { cx, cy + 34 };              // joueur : plus bas
    switch (nb) {
        case 3: return seat == 1 ? Slot{ cx - 40, cy - 20 } : Slot{ cx + 40, cy - 20 };
        case 4: if (seat == 1) return { cx - 46, cy };
                if (seat == 2) return { cx, cy - 34 };
                return { cx + 46, cy };
        default:
                if (seat == 1) return { cx - 52, cy + 6 };
                if (seat == 2) return { cx - 30, cy - 34 };
                if (seat == 3) return { cx + 30, cy - 34 };
                return { cx + 52, cy + 6 };
    }
}

} // namespace tlayout
