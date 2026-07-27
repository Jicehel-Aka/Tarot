// tarot_core/tarot_core.cpp
#include "tarot_core.hpp"
#include <random>
#include <algorithm>
#include <numeric>

namespace tarot {

int bid_multiplier(Bid b){ switch(b){case PETITE:return 1;case GARDE:return 2;
    case GARDE_SANS:return 4;case GARDE_CONTRE:return 6;default:return 0;} }
const char* bid_name(Bid b){ switch(b){case PASSE:return "Passe";case PETITE:return "Petite";
    case GARDE:return "Garde";case GARDE_SANS:return "Garde Sans";
    case GARDE_CONTRE:return "Garde Contre";default:return "?";} }

TableConfig table_config(int nb){
    switch(nb){ case 3:return{24,6}; case 4:return{18,6}; case 5:return{15,3};
                default:return{0,0}; }
}

Deal deal_cards(int nb, uint64_t seed){
    TableConfig cfg = table_config(nb);
    std::vector<Card> deck(DECK_SIZE);
    std::iota(deck.begin(), deck.end(), 0);
    std::mt19937_64 rng(seed);
    std::shuffle(deck.begin(), deck.end(), rng);

    Deal d; d.nb_players=nb; d.hands.assign(nb, {});
    int rounds = cfg.hand_size/3;              // paquets de 3 par joueur
    int total_packets = rounds*nb;
    int idx=0;
    for(int pk=0; pk<total_packets; ++pk){
        int player = pk % nb;
        for(int k=0;k<3;k++) d.hands[player].push_back(deck[idx++]);
        // chien constitue une carte a la fois, sur des ecarts internes (jamais 1er ni dernier paquet)
        if((int)d.chien.size()<cfg.chien_size && pk+1<=cfg.chien_size)
            d.chien.push_back(deck[idx++]);
    }
    for(auto& h: d.hands) std::sort(h.begin(), h.end());
    std::sort(d.chien.begin(), d.chien.end());
    return d;
}

BidResult resolve_bidding(const std::vector<Bid>& choices){
    int taker=-1; Bid best=PASSE;
    for(int p=0;p<(int)choices.size();++p)
        if(choices[p]>best){ best=choices[p]; taker=p; }
    return { taker, best };
}

bool ecart_is_legal(const Hand& src, const std::vector<Card>& ecart,
                    int chien_size, std::string* why){
    auto fail=[&](const char* m){ if(why)*why=m; return false; };
    if((int)ecart.size()!=chien_size) return fail("nombre de cartes ecartees incorrect");
    // toutes presentes et distinctes dans src
    Hand tmp=src;
    for(Card c: ecart){
        auto it=std::find(tmp.begin(),tmp.end(),c);
        if(it==tmp.end()) return fail("carte ecartee absente de la main");
        tmp.erase(it);
        if(c==EXCUSE) return fail("Excuse non ecartable");
        if(is_bout(c)) return fail("bout non ecartable");
        if(is_suited(c) && suit_rank(c)==13) return fail("Roi non ecartable");
    }
    // atouts ecartables seulement si force : le reste de la main (tmp) ne doit contenir
    // aucune carte non-atout/non-roi ecartable a leur place.
    int trumps_in_ecart=0; for(Card c: ecart) if(is_trump(c)) trumps_in_ecart++;
    if(trumps_in_ecart>0){
        int spare=0;                 // cartes basses non-atout, non-roi encore en main
        for(Card c: tmp)
            if(is_suited(c) && suit_rank(c)!=13) spare++;
        if(spare>0) return fail("atout ecarte alors que des cartes basses restent disponibles");
    }
    return true;
}

Suit led_suit(const Trick& t){
    for(const auto& p: t) if(!is_excuse(p.card)) return suit_of(p.card);
    return NONE;
}

static int max_trump_in(const Trick& t){
    int m=0; for(const auto& p: t) if(is_trump(p.card)) m=std::max(m,trump_num(p.card));
    return m;
}

int trick_winner(const Trick& t){
    Suit ls = led_suit(t);
    int wT=-1, mT=-1, wL=-1, mL=-1;
    for(const auto& p: t){
        Card c=p.card;
        if(is_excuse(c)) continue;
        if(is_trump(c)){ if(trump_num(c)>mT){ mT=trump_num(c); wT=p.player; } }
        else if(suit_of(c)==ls){ if(suit_rank(c)>mL){ mL=suit_rank(c); wL=p.player; } }
    }
    return (wT>=0)? wT : wL;
}

static void add_excuse(Hand& out, const Hand& hand){
    if(std::find(hand.begin(),hand.end(),EXCUSE)!=hand.end() &&
       std::find(out.begin(),out.end(),EXCUSE)==out.end())
        out.push_back(EXCUSE);
}

Hand legal_moves(const Hand& hand, const Trick& trick){
    if(trick.empty()) return hand;               // meneur : libre
    Suit ls = led_suit(trick);
    if(ls==NONE) return hand;                    // seulement l'Excuse posee : libre

    Hand trumps; for(Card c: hand) if(is_trump(c)) trumps.push_back(c);
    int maxT = max_trump_in(trick);

    auto trump_choice=[&](){
        Hand over; for(Card c: trumps) if(trump_num(c)>maxT) over.push_back(c);
        Hand res = over.empty()? trumps : over;  // surcouper si possible, sinon fournir atout
        add_excuse(res, hand);
        return res;
    };

    if(ls==ATOUT){
        if(!trumps.empty()) return trump_choice();
        return hand;                             // pas d'atout : libre
    }
    // couleur normale demandee
    Hand led; for(Card c: hand) if(is_suited(c)&&suit_of(c)==ls) led.push_back(c);
    if(!led.empty()){ add_excuse(led, hand); return led; }   // fournir
    if(!trumps.empty()) return trump_choice();               // couper / surcouper
    return hand;                                             // defausse libre
}

// ----------------- HandRunner -----------------
HandRunner::HandRunner(int nb, std::vector<Hand> hands, int taker,
                       std::array<bool,5> isTeamA,
                       std::vector<Card> ecart_or_chien, ChienDest dest)
: nb_(nb), hands_(std::move(hands)), taker_(taker), teamA_(isTeamA){
    if(dest==CHIEN_TO_TAKER) wonA_ = std::move(ecart_or_chien);
    else                     wonB_ = std::move(ecart_or_chien);
    leader_=0; to_play_=0;                       // le joueur 0 entame
}

bool HandRunner::done() const {
    if(!trick_.empty()) return false;
    for(auto& h: hands_) if(!h.empty()) return false;
    return true;
}

Hand HandRunner::legal(int player) const {
    if(player!=to_play_) return {};
    return legal_moves(hands_[player], trick_);
}

bool HandRunner::play(int player, Card c){
    if(player!=to_play_) return false;
    Hand lm = legal_moves(hands_[player], trick_);
    if(std::find(lm.begin(),lm.end(),c)==lm.end()) return false;
    auto& h=hands_[player];
    h.erase(std::find(h.begin(),h.end(),c));
    trick_.push_back({player,c});
    to_play_ = (player+1)%nb_;
    if((int)trick_.size()==nb_) settle_trick();
    return true;
}

void HandRunner::settle_trick(){
    int w = trick_winner(trick_);
    int wt = teamA_[w]?0:1;                       // 0=A,1=B
    bool last=true; for(auto& h: hands_) if(!h.empty()){ last=false; break; }

    int pe=-1; for(auto& p: trick_) if(is_excuse(p.card)) pe=p.player;
    auto& win = wt==0? wonA_ : wonB_;

    if(pe>=0 && !last){
        int peTeam = teamA_[pe]?0:1;
        auto& keep = peTeam==0? wonA_ : wonB_;
        for(auto& p: trick_){ if(is_excuse(p.card)) keep.push_back(p.card); else win.push_back(p.card); }
        excuse_kept_by_ = peTeam;
    } else {
        for(auto& p: trick_) win.push_back(p.card);   // (dernier pli : Excuse perdue au gagnant)
    }

    if(last){ for(auto& p: trick_) if(p.card==PETIT) petit_bout_team_ = wt; }

    leader_=w; to_play_=w; trick_.clear();
    if(last && excuse_kept_by_>=0) restitute_excuse();
}

void HandRunner::restitute_excuse(){
    auto& from = excuse_kept_by_==0? wonA_ : wonB_;
    auto& to   = excuse_kept_by_==0? wonB_ : wonA_;
    for(size_t i=0;i<from.size();++i)
        if(points2(from[i])==1){ to.push_back(from[i]); from.erase(from.begin()+i); return; }
}

int HandRunner::bouts_taker() const {
    int n=0; for(Card c: wonA_) if(is_bout(c)) n++; return n;
}
int HandRunner::points2_taker() const {
    int s=0; for(Card c: wonA_) s+=points2(c); return s;
}

// ----------------- scoring -----------------
int target2(int bouts){
    switch(bouts){ case 0:return 112; case 1:return 102; case 2:return 82; default:return 72; }
}

ScoreResult score_deal(const ScoreInput& in){
    ScoreResult r{}; r.delta.fill(0); r.delta2.fill(0);
    int t2 = target2(in.bouts);
    int diff2 = in.points2_taker - t2;
    r.made = diff2>=0;
    r.ecart2 = std::abs(diff2);

    int mult = bid_multiplier(in.contract);
    int base2 = 50 + r.ecart2;                     // (25 + ecart) en demi-points
    int sign = r.made? +1 : -1;
    int U2 = sign * base2 * mult;                  // valeur de donne, du point de vue preneur

    if(in.petit_au_bout_team==0)      U2 += 20*mult;   // petit au bout preneur
    else if(in.petit_au_bout_team==1) U2 -= 20*mult;   // ... defense
    static const int PG[4]={0,20,30,40};
    int pg2 = PG[in.poignee_level]*2;                  // poignee : prime fixe (hors mult)
    if(in.poignee_team==0)      U2 += pg2;
    else if(in.poignee_team==1) U2 -= pg2;

    bool has_partner = (in.partner>=0 && in.partner!=in.taker);
    int num_def=0;
    for(int p=0;p<in.nb_players;++p){
        if(p==in.taker) continue;
        if(has_partner && p==in.partner) continue;
        r.delta2[p] -= U2; ++num_def;
    }
    if(has_partner){ r.delta2[in.taker]+=2*U2; r.delta2[in.partner]+=1*U2; }
    else           { r.delta2[in.taker]+= num_def*U2; }

    for(int p=0;p<in.nb_players;++p) r.delta[p]=r.delta2[p]/2;
    return r;
}

} // namespace tarot
