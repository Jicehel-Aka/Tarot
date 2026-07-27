// tarot_ai/tarot_ai.cpp
#include "tarot_ai.hpp"
#include <algorithm>

namespace tarot {

AIProfile ai_profile(AILevel lvl){
    switch(lvl){
        case AI_EASY:   return { 6, 0.35f };
        case AI_MEDIUM: return { 2, 0.12f };
        default:        return { 0, 0.00f };
    }
}

// ------------------------------------------------------------------ enchere
int ai_hand_strength(const Hand& hand, int /*nb*/){
    int nt=0, force=0;
    int suit_cnt[6]={0,0,0,0,0,0};
    bool has21=false, hasExc=false, hasPetit=false;
    for(Card c: hand){
        if(is_trump(c)){
            nt++; int n=trump_num(c);
            if(n>=15) force+=2;
            if(n>=19) force+=2;
            if(c==PETIT)  hasPetit=true;
            if(c==VINGT1) has21=true;
        } else if(c==EXCUSE){ hasExc=true; }
        else {
            suit_cnt[suit_of(c)]++;
            int r=suit_rank(c);
            if(r==13) force+=5;          // Roi
            else if(r==12) force+=2;     // Dame
            else if(r==11) force+=1;     // Cavalier
        }
    }
    force += nt*2;
    if(has21)   force+=9;
    if(hasExc)  force+=5;
    if(hasPetit) force += (nt>=5? 6 : 2);   // le Petit veut une escorte
    for(int s=0;s<4;s++){
        if(suit_cnt[s]==0) force+=5;         // coupe franche
        else if(suit_cnt[s]==1) force+=2;    // singleton
        else if(suit_cnt[s]==2) force+=1;
    }
    return force;
}

Bid ai_choose_bid(const Hand& hand, int nb, AILevel lvl, std::mt19937& rng){
    int f = ai_hand_strength(hand, nb);
    int noise = ai_profile(lvl).bid_noise;
    if(noise>0){ std::uniform_int_distribution<int> d(-noise,noise); f += d(rng); }
    if(f < 20) return PASSE;
    if(f < 27) return PETITE;
    if(f < 35) return GARDE;
    if(f < 42) return GARDE_SANS;
    return GARDE_CONTRE;
}

// ------------------------------------------------------------------ ecart
std::vector<Card> ai_choose_ecart(const Hand& src, int chien_size){
    // candidats : ni atout, ni Roi, ni bout (Excuse exclue car bout)
    int suit_disc[6]={0,0,0,0,0,0};   // indexe par suit_of() (0..3 utiles)
    for(Card c: src)
        if(is_suited(c) && suit_rank(c)!=13) suit_disc[suit_of(c)]++;
    std::vector<Card> cand;
    for(Card c: src)
        if(is_suited(c) && suit_rank(c)!=13 && !is_bout(c)) cand.push_back(c);
    // priorite d'ecart : vider les couleurs courtes (creer des coupes), puis basses
    std::sort(cand.begin(), cand.end(), [&](Card a, Card b){
        int sa=suit_disc[suit_of(a)], sb=suit_disc[suit_of(b)];
        if(sa!=sb) return sa<sb;                 // couleur la plus courte d'abord
        if(points2(a)!=points2(b)) return points2(a)<points2(b);
        return suit_rank(a)<suit_rank(b);        // rang le plus bas
    });
    std::vector<Card> out;
    for(Card c: cand){ if((int)out.size()>=chien_size) break; out.push_back(c); }
    // force : completer avec les atouts les plus bas non-bout si pas assez de candidats
    if((int)out.size()<chien_size){
        std::vector<Card> tr;
        for(Card c: src) if(is_trump(c) && !is_bout(c)) tr.push_back(c);
        std::sort(tr.begin(),tr.end(),[](Card a,Card b){return trump_num(a)<trump_num(b);});
        for(Card c: tr){ if((int)out.size()>=chien_size) break; out.push_back(c); }
    }
    return out;
}

// ------------------------------------------------------------------ roi (5j)
Card ai_choose_king(const Hand& hand){
    int suit_cnt[6]={0,0,0,0,0,0}; bool hasKing[6]={false,false,false,false,false,false};
    for(Card c: hand) if(is_suited(c)){ suit_cnt[suit_of(c)]++; if(suit_rank(c)==13) hasKing[suit_of(c)]=true; }
    int best=-1;
    for(int s=0;s<4;s++) if(!hasKing[s]){ if(best<0||suit_cnt[s]>suit_cnt[best]) best=s; }
    if(best>=0) return (Card)(best*14+13);          // Roi non possede, couleur la plus longue
    // possede les 4 Rois -> appeler une Dame de sa couleur la plus longue
    int lng=0; for(int s=1;s<4;s++) if(suit_cnt[s]>suit_cnt[lng]) lng=s;
    return (Card)(lng*14+12);
}

// ------------------------------------------------------------------ jeu
static int team_of(const AICardCtx& ctx, int player){ return (*ctx.teamA)[player]?0:1; }

static Card lowest_value(const Hand& legal){
    Card best=legal[0];
    for(Card c: legal){
        if(is_excuse(c)) continue;                       // l'Excuse est geree a part
        if(points2(c)<points2(best) ||
           (points2(c)==points2(best) &&
            ((is_trump(c)?trump_num(c):suit_rank(c)) < (is_trump(best)?trump_num(best):suit_rank(best)))))
            best=c;
    }
    return best;
}
static Card highest_points(const Hand& legal){
    Card best=legal[0];
    for(Card c: legal){ if(is_excuse(c)) continue; if(points2(c)>points2(best)) best=c; }
    return best;
}

// cout d'une carte gagnante : couleur bas cout, atout plus cher, bout tres cher
static int win_cost(Card c){
    if(is_trump(c)) return 14 + trump_num(c) + (is_bout(c)?40:0);
    return suit_rank(c);
}

Card ai_choose_card(const Hand& hand, const Trick& trick,
                    const AICardCtx& ctx, AILevel lvl, std::mt19937& rng){
    Hand legal = legal_moves(hand, trick);
    if(legal.empty()) return hand.empty()? (Card)0 : hand[0];   // garde-fou

    // gaffe : coup legal au hasard
    float bl = ai_profile(lvl).blunder;
    if(bl>0.0f){ std::uniform_real_distribution<float> u(0,1);
        if(u(rng)<bl) return legal[rng()%legal.size()]; }

    bool has_excuse=false; for(Card c: legal) if(is_excuse(c)) has_excuse=true;

    // --- meneur ---
    if(trick.empty()){
        // beaucoup d'atouts et je suis attaquant -> chasse aux atouts (hors Petit/Excuse)
        int nt=0; for(Card c: hand) if(is_trump(c)) nt++;
        bool taker_side = (*ctx.teamA)[ctx.me];
        if(taker_side && nt >= (int)hand.size()/3){
            Card hi=0; int best=-1;
            for(Card c: legal) if(is_trump(c) && !is_bout(c) && trump_num(c)>best){ best=trump_num(c); hi=c; }
            if(best>=0) return hi;
        }
        // sinon encaisser un Roi si possible
        for(Card c: legal) if(is_suited(c) && suit_rank(c)==13) return c;
        // sinon defausser bas (garde l'Excuse)
        return lowest_value(legal);
    }

    // --- suiveur ---
    int cur = trick_winner(trick);
    bool mate_winning = (team_of(ctx,cur)==team_of(ctx,ctx.me));
    bool last = ((int)trick.size()==ctx.nb-1);
    int tval=0; for(auto& p: trick) tval+=points2(p.card);

    // cartes qui gagneraient si posees maintenant
    Hand winners;
    for(Card c: legal){
        Trick t=trick; t.push_back({ctx.me,c});
        if(trick_winner(t)==ctx.me) winners.push_back(c);
    }

    if(mate_winning){
        // partenaire maitre : lui donner des points si je conclus, sinon rester prudent
        if(last) return highest_points(legal);
        if(has_excuse) return EXCUSE;               // se debarrasser sans rien perdre
        return lowest_value(legal);
    }

    // adversaire maitre
    if(!winners.empty()){
        Card cheap=winners[0];
        for(Card c: winners) if(win_cost(c)<win_cost(cheap)) cheap=c;
        bool costly = is_bout(cheap) || (is_trump(cheap) && trump_num(cheap)>=15);
        if(costly && tval < 6) {
            // pli trop maigre pour y claquer un bout/gros atout -> defausser
            if(has_excuse) return EXCUSE;
            return lowest_value(legal);
        }
        return cheap;                                // gagner au moindre cout
    }

    // ne peut pas gagner : jouer l'Excuse si dispo (on la conserve), sinon defausser bas
    if(has_excuse) return EXCUSE;
    return lowest_value(legal);
}

} // namespace tarot
