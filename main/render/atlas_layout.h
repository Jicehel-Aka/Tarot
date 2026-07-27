/*
  render/atlas_layout.h — geometrie de l'atlas de cartes (Tarot de Jicehel).

  L'atlas CARDS.BIN est une grille BGR565 de 14 colonnes x 6 lignes, cartes 60x80.
  L'ORDRE est identique a l'encodage tarot_core (card.hpp), donc :
        index atlas == tarot::Card   (0..77)
        srcX = (id % 14) * 60 ,  srcY = (id / 14) * 80
  Aucune table de correspondance necessaire.
  Index 78 = DOS de carte (TAROT_BACK).
*/
#pragma once
#include <stdint.h>

namespace tcards {

constexpr int CARD_W    = 60;
constexpr int CARD_H    = 80;
constexpr int ATLAS_COLS= 14;
constexpr int ATLAS_ROWS= 6;
constexpr int ATLAS_W   = ATLAS_COLS * CARD_W;   // 840
constexpr int ATLAS_H   = ATLAS_ROWS * CARD_H;   // 480

constexpr int TAROT_BACK = 78;                   // dos de carte (index reserve)

// Bande gauche visible quand les cartes sont empilees en eventail.
constexpr int REVEAL_W   = 20;                   // 320/20 = 16 cartes par rangee

// Coordonnees source dans l'atlas pour un index carte (0..78).
inline void src_xy(int card_index, int& sx, int& sy) {
    sx = (card_index % ATLAS_COLS) * CARD_W;
    sy = (card_index / ATLAS_COLS) * CARD_H;
}

} // namespace tcards
