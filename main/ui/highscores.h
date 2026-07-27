#pragma once
#include <cstdint>
// API identique a pAKAman, implementation neutre pour le Tarot (pas de table v1).
struct HighscoreEntry { char name[9]; int32_t score; };
constexpr int MAX_SCORES = 6;
void highscores_init();
void highscores_refresh();
void highscores_submit(int32_t score);
void highscores_show();
