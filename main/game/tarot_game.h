/*
  game/tarot_game.h — etat + machine a etats du Tarot (siege 0 = humain).
  S'appuie sur tarot_core (regles) + tarot_ai (IA) + render/ (affichage).
*/
#pragma once
#include "tarot_core.hpp"
#include "tarot_ai.hpp"
#include "core/input.h"     // Keys
#include <array>
#include <vector>
#include <random>

struct TarotGame {
    enum class Phase { Title, Deal, Bidding, KingCall, Ecart, Playing, TrickEnd, Scoring, GameOver };
    Phase phase = Phase::Title;

    // reglages partie
    int          nb = 4;                 // 3 / 4 / 5
    tarot::AILevel level = tarot::AI_MEDIUM;
    int          target_deals = 5;

    // etat partie
    int dealer = 0;
    int deals_played = 0;
    std::array<int,5> total = {0,0,0,0,0};   // cumul points

    // donne courante
    tarot::Deal deal;
    tarot::Bid  contract = tarot::PASSE;
    int taker = -1, partner = -1;
    std::array<bool,5> teamA = {false,false,false,false,false};
    tarot::Card called_king = 0;
    tarot::HandRunner* hr = nullptr;

    // enchere
    int current_bidder = 0;
    int bids_done = 0;
    tarot::Bid highest = tarot::PASSE;
    int highest_by = -1;
    int bid_cursor = 0;                  // curseur humain (0..4 = PASSE..GC)

    // pli fige pour l'affichage TrickEnd
    tarot::Trick shown_trick;

    // ecart (Petite/Garde)
    tarot::Hand ecart_pool;              // main preneur + chien
    std::vector<uint8_t> ecart_sel;      // 0/1 par carte du pool
    int ecart_needed = 0;

    // selection / affichage
    int sel = 0;                         // carte selectionnee (main humaine ou pool)
    int king_suit = 0;                   // curseur appel roi
    int winner_seat = -1;                // dernier pli
    uint32_t timer_ms = 0;               // temporisation de phase
    bool scored = false;                 // scoring de la donne deja calcule ?
    tarot::ScoreResult last_score = {};

    // menus titre
    int title_cursor = 0;                // 0=joueurs,1=niveau

    std::mt19937 rng{0xC0FFEE};
    int prev_trick_size = 0;
};

void tgame_init(TarotGame& g);
bool tgame_in_progress(const TarotGame& g);
void tgame_new_game(TarotGame& g);      // (re)demarre selon nb/level courants
void tgame_update(TarotGame& g, const Keys& k, uint32_t now_ms);
void tgame_draw(TarotGame& g);
