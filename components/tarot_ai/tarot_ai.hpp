// tarot_ai/tarot_ai.hpp - politiques IA (enchere / ecart / roi / jeu de la carte).
// Pur C++17, dependant seulement de tarot_core. Toujours sur COPIES de mains.
#pragma once
#include "tarot_core.hpp"
#include <array>
#include <random>

namespace tarot {

enum AILevel : uint8_t { AI_EASY=0, AI_MEDIUM=1, AI_HARD=2 };

// Leviers par niveau : bruit sur l'evaluation d'enchere + probabilite de gaffe au jeu.
struct AIProfile { int bid_noise; float blunder; };
AIProfile ai_profile(AILevel lvl);

// --- Enchere ---
int  ai_hand_strength(const Hand& hand, int nb_players);   // score d'evaluation (diagnostic)
Bid  ai_choose_bid(const Hand& hand, int nb_players, AILevel lvl, std::mt19937& rng);

// --- Ecart (Petite/Garde) : main = main du preneur + chien deja integres ---
std::vector<Card> ai_choose_ecart(const Hand& hand_plus_chien, int chien_size);

// --- Appel au roi (5 joueurs) : renvoie la carte appelee ---
Card ai_choose_king(const Hand& taker_hand);

// --- Jeu de la carte ---
struct AICardCtx {
    int nb;                        // nombre de joueurs
    const std::array<bool,5>* teamA;  // appartenance equipe preneur
    int me;                        // siege de l'IA qui doit jouer
};
Card ai_choose_card(const Hand& hand, const Trick& trick,
                    const AICardCtx& ctx, AILevel lvl, std::mt19937& rng);

} // namespace tarot
