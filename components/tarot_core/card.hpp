// tarot_core/card.hpp - modele de carte, portable C++17, sans dependance AKA.
// Encodage carte : uint8_t 0..77
//   0..55  : cartes de couleur. suit = id/14 (0 Coeur,1 Carreau,2 Trefle,3 Pique)
//            rang = id%14 -> 0..13 = 1,2,..,10,Valet,Cavalier,Dame,Roi (force croissante)
//   56..76 : atouts 1..21          (atout = id-55)
//   77     : Excuse
#pragma once
#include <cstdint>
#include <string>

namespace tarot {

using Card = uint8_t;
constexpr Card EXCUSE = 77;
constexpr Card PETIT  = 56;   // atout 1
constexpr Card VINGT1 = 76;   // atout 21
constexpr int  DECK_SIZE = 78;

enum Suit : uint8_t { COEUR=0, CARREAU=1, TREFLE=2, PIQUE=3, ATOUT=4, NONE=5 };

constexpr bool is_excuse (Card c){ return c==EXCUSE; }
constexpr bool is_trump  (Card c){ return c>=56 && c<=76; }
constexpr bool is_suited (Card c){ return c<56; }
constexpr bool is_bout   (Card c){ return c==PETIT || c==VINGT1 || c==EXCUSE; }

constexpr Suit suit_of(Card c){
    if (c==EXCUSE) return NONE;
    if (is_trump(c)) return ATOUT;
    return Suit(c/14);
}
// force interne a une couleur : 0..13 (1 faible ... Roi fort)
constexpr int suit_rank(Card c){ return c%14; }
// numero d'atout 1..21
constexpr int trump_num(Card c){ return c-55; }

// valeur en DEMI-points (entier) : Roi/bout=9, Dame=7, Cavalier=5, Valet=3, autres=1
constexpr int points2(Card c){
    if (c==EXCUSE) return 9;
    if (is_trump(c)) return (c==PETIT || c==VINGT1) ? 9 : 1;
    int r = c%14;                 // 0..13
    if (r==13) return 9;          // Roi
    if (r==12) return 7;          // Dame
    if (r==11) return 5;          // Cavalier
    if (r==10) return 3;          // Valet
    return 1;                     // 1..10
}

inline std::string suit_name(Suit s){
    switch(s){case COEUR:return "Coeur";case CARREAU:return "Carreau";
              case TREFLE:return "Trefle";case PIQUE:return "Pique";
              case ATOUT:return "Atout";default:return "-";}
}
inline std::string card_name(Card c){
    if (c==EXCUSE) return "Excuse";
    if (is_trump(c)) return "A" + std::to_string(trump_num(c));
    static const char* R[14]={"1","2","3","4","5","6","7","8","9","10","V","C","D","R"};
    return std::string(R[c%14]) + " " + suit_name(suit_of(c));
}

} // namespace tarot
