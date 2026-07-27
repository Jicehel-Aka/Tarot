#pragma once
// config.h — constantes globales minimales du Tarot de Jicehel.
// (Le composant graphics.cpp attend SCREEN_W / SCREEN_H ; debug/DBG repris de pAKAman.)
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

extern int debug;                 // defini dans app_main.cpp
#define DBG(code) do { if (debug) { code; } } while (0)
