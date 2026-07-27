/*
  game/tarot_i18n.h — textes specifiques au Tarot (5 langues), sans accents
  (police ASCII du composant). La langue courante est lue depuis core/i18n
  (i18n::get_language()), donc le menu langue existant pilote aussi ces textes.
*/
#pragma once
#include <cstdint>

namespace tgi {

enum Str : uint16_t {
    T_TITLE=0, T_SUBTITLE,
    T_PLAYERS, T_LEVEL, T_EASY, T_MEDIUM, T_HARD, T_START,
    T_BID_PROMPT, T_PASS, T_PETITE, T_GARDE, T_GARDE_SANS, T_GARDE_CONTRE,
    T_TAKER, T_CONTRACT, T_CALL_KING, T_PICK_SUIT,
    T_ECART_PROMPT, T_ECART_LEFT, T_ECART_BAD,
    T_YOUR_TURN, T_WAIT, T_WON_BY, T_SCORE, T_DEAL,
    T_MADE, T_FAILED, T_PETIT_BOUT, T_FINAL, T_PRESS_A,
    T_YOU, T_SEAT, T_ALONE, T_PARTNER,
    T_COUNT
};

const char* T(Str s);

} // namespace tgi
