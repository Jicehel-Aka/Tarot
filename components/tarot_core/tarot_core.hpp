// tarot_core/tarot_core.hpp - moteur de regles Tarot FFT (3/4/5 joueurs).
#pragma once
#include "card.hpp"
#include <vector>
#include <array>
#include <cstdint>

namespace tarot {

using Hand = std::vector<Card>;

// ------- contrats -------
enum Bid : uint8_t { PASSE=0, PETITE=1, GARDE=2, GARDE_SANS=3, GARDE_CONTRE=4 };
int bid_multiplier(Bid b);          // 1,2,4,6
const char* bid_name(Bid b);

// ------- table -------
struct TableConfig { int hand_size; int chien_size; };
TableConfig table_config(int nb_players);   // 3->24/6, 4->18/6, 5->15/3

// ------- distribution -------
struct Deal {
    int nb_players;
    std::vector<Hand> hands;   // hands[p]
    Hand chien;
};
Deal deal_cards(int nb_players, uint64_t seed);

// ------- enchere -------
// choix[p] = bid annonce par le joueur p (dans l'ordre). Renvoie le preneur (-1 si tous passent)
struct BidResult { int taker; Bid contract; };
BidResult resolve_bidding(const std::vector<Bid>& choices);

// ------- ecart (Petite/Garde) -------
// verifie qu'un ecart de card.size()==chien_size est legal depuis (main+chien).
// Interdit : bouts, rois. Atouts interdits SAUF si force (montre). Excuse interdite.
bool ecart_is_legal(const Hand& hand_plus_chien, const std::vector<Card>& ecart,
                    int chien_size, std::string* why=nullptr);

// ------- pli en cours -------
struct Play { int player; Card card; };
using Trick = std::vector<Play>;

Suit led_suit(const Trick& t);            // NONE si vide ou uniquement Excuse
int  trick_winner(const Trick& t);        // index joueur gagnant (Excuse ne gagne jamais)
Hand legal_moves(const Hand& hand, const Trick& trick);

// ------- deroulement d'une donne -------
enum ChienDest { CHIEN_TO_TAKER, CHIEN_TO_DEFENSE };

class HandRunner {
public:
    // isTeamA[p] = true si joueur p est du cote du preneur.
    // ecart_or_chien = cartes versees au tapis d'une equipe au demarrage :
    //   Petite/Garde  -> ecart du preneur (equipe A)          dest=CHIEN_TO_TAKER
    //   Garde Sans    -> chien intact                          dest=CHIEN_TO_TAKER
    //   Garde Contre  -> chien intact                          dest=CHIEN_TO_DEFENSE
    HandRunner(int nb_players, std::vector<Hand> hands, int taker,
               std::array<bool,5> isTeamA,
               std::vector<Card> ecart_or_chien, ChienDest dest);

    int  to_play()    const { return to_play_; }
    int  leader()     const { return leader_; }
    const Trick& current_trick() const { return trick_; }
    bool done()       const;

    Hand legal(int player) const;         // coups legaux du joueur courant
    bool play(int player, Card c);        // joue une carte ; avance l'etat
    const Hand& hand_of(int player) const { return hands_[player]; }

    // resultats (valides quand done())
    int  bouts_taker()  const;            // 0..3
    int  points2_taker()const;            // demi-points equipe A
    int  petit_au_bout_team() const { return petit_bout_team_; } // -1,0(A),1(B)
    const std::vector<Card>& won_A() const { return wonA_; }
    const std::vector<Card>& won_B() const { return wonB_; }

private:
    void settle_trick();
    int nb_; std::vector<Hand> hands_;
    int taker_; std::array<bool,5> teamA_;
    Trick trick_; int leader_=0, to_play_=0;
    std::vector<Card> wonA_, wonB_;
    int excuse_kept_by_ = -1;   // 0=A,1=B (restitution differee) ; -1 aucun
    int petit_bout_team_ = -1;
    void restitute_excuse();
};

// ------- comptage & score -------
int target2(int bouts);                   // demi-points requis : 112/102/82/72

struct ScoreInput {
    int nb_players;
    Bid contract;
    int taker;                            // index preneur
    int partner;                          // 5j : index partenaire, sinon -1 (ou==taker si seul)
    int points2_taker;                    // demi-points equipe A
    int bouts;                            // 0..3
    int petit_au_bout_team;               // -1 / 0(A) / 1(B)
    int poignee_level;                    // 0,1,2,3 (simple/double/triple)
    int poignee_team;                     // 0(A)/1(B)/-1
};
struct ScoreResult {
    bool made;                            // contrat rempli ?
    int  ecart2;                          // |diff| en demi-points
    std::array<int,5> delta;              // gain/perte par joueur (points entiers)
    std::array<int,5> delta2;             // idem en demi-points (exact, peut etre impair)
};
ScoreResult score_deal(const ScoreInput& in);

} // namespace tarot
