// test_ai.cpp - tests de l'IA + simulateur de donne complet (hote).
#include "tarot_core.hpp"
#include "tarot_ai.hpp"
#include <cstdio>
#include <algorithm>
#include <array>
#include <string>
using namespace tarot;

static int g_pass=0, g_fail=0;
#define CHECK(c,m) do{ if(c)g_pass++; else{g_fail++; printf("  [FAIL] %s (%s:%d)\n",m,__FILE__,__LINE__);} }while(0)

// ---- simulateur de donne complet (sert aussi de reference a l'app) ----
struct SimOut { bool played; int taker; int partner; ScoreResult score; int pointsA2, bouts; };

static SimOut simulate(int nb, uint64_t deal_seed, uint64_t play_seed,
                       std::array<AILevel,5> lvl, int forced_taker=-1, Bid forced=PASSE){
    SimOut o{}; o.played=false; o.taker=-1; o.partner=-1;
    Deal d = deal_cards(nb, deal_seed);
    std::mt19937 setup_rng((unsigned)(deal_seed*2654435761u+1));
    std::mt19937 play_rng((unsigned)play_seed);

    int taker; Bid contract;
    if(forced_taker>=0){ taker=forced_taker; contract=forced; }
    else{
        std::vector<Bid> bids(nb);
        for(int p=0;p<nb;p++) bids[p]=ai_choose_bid(d.hands[p], nb, lvl[p], setup_rng);
        BidResult br=resolve_bidding(bids);
        if(br.taker<0) return o;                 // tous passent -> pas de jeu
        taker=br.taker; contract=br.contract;
    }
    std::array<bool,5> teamA={false,false,false,false,false}; teamA[taker]=true;
    int partner=-1;
    std::vector<Hand> hands=d.hands;
    if(nb==5){
        Card called=ai_choose_king(hands[taker]);
        for(int p=0;p<nb;p++) if(std::find(hands[p].begin(),hands[p].end(),called)!=hands[p].end()) partner=p;
        if(partner>=0 && partner!=taker) teamA[partner]=true; else partner=taker;
    }
    TableConfig cfg=table_config(nb);
    std::vector<Card> pile; ChienDest dest=CHIEN_TO_TAKER;
    if(contract==PETITE || contract==GARDE){
        Hand hp=hands[taker]; for(Card c: d.chien) hp.push_back(c);
        std::sort(hp.begin(),hp.end());
        std::vector<Card> ec=ai_choose_ecart(hp, cfg.chien_size);
        std::string why;
        CHECK(ecart_is_legal(hp,ec,cfg.chien_size,&why), "ecart IA legal");
        for(Card e: ec) hp.erase(std::find(hp.begin(),hp.end(),e));
        hands[taker]=hp; pile=ec; dest=CHIEN_TO_TAKER;
    } else if(contract==GARDE_SANS){ pile=d.chien; dest=CHIEN_TO_TAKER; }
    else { pile=d.chien; dest=CHIEN_TO_DEFENSE; }

    HandRunner hr(nb, hands, taker, teamA, pile, dest);
    AICardCtx ctx{nb,&teamA,0};
    int guard=0;
    while(!hr.done() && guard++<10000){
        int p=hr.to_play(); ctx.me=p;
        Card c=ai_choose_card(hr.hand_of(p), hr.current_trick(), ctx, lvl[p], play_rng);
        bool ok=hr.play(p,c);
        CHECK(ok, "coup IA legal");
        if(!ok) break;
    }
    // invariants
    int total=(int)hr.won_A().size()+(int)hr.won_B().size();
    CHECK(total==78,"cartes conservees");
    int pA=0,pB=0; for(Card c:hr.won_A())pA+=points2(c); for(Card c:hr.won_B())pB+=points2(c);
    CHECK(pA+pB==182,"points conserves");

    ScoreInput in{}; in.nb_players=nb; in.contract=contract; in.taker=taker; in.partner=partner;
    in.points2_taker=pA; in.bouts=hr.bouts_taker(); in.petit_au_bout_team=hr.petit_au_bout_team();
    in.poignee_level=0; in.poignee_team=-1;
    ScoreResult sr=score_deal(in);
    int s=0; for(int p=0;p<nb;p++) s+=sr.delta2[p]; CHECK(s==0,"score somme nulle");

    o.played=true; o.taker=taker; o.partner=partner; o.score=sr; o.pointsA2=pA; o.bouts=hr.bouts_taker();
    return o;
}

int main(){
    // 1) enchere : main monstre vs main faible
    {
        Hand monster={76,75,74,73,72,71,70,69,68, 77,56, 13,55, 0,1,2,14,15}; // 9 gros atouts+21, Exc, Petit, 2 Rois
        std::sort(monster.begin(),monster.end());
        Hand weak;
        for(int s=0;s<4;s++) for(int r=0;r<=3;r++){ if((int)weak.size()<18) weak.push_back((Card)(s*14+r)); }
        std::mt19937 rng(1);
        Bid bm=ai_choose_bid(monster,4,AI_HARD,rng);
        Bid bw=ai_choose_bid(weak,4,AI_HARD,rng);
        CHECK(bm>=GARDE, "main monstre -> au moins Garde");
        CHECK(bw==PASSE, "main faible -> Passe");
        CHECK(ai_hand_strength(monster,4) > ai_hand_strength(weak,4), "force monstre > faible");
    }

    // 2) ecart : jamais bout/Roi, toujours legal, bonne taille
    for(int nb: {3,4}){
        TableConfig cfg=table_config(nb);
        for(uint64_t s=0;s<300;++s){
            Deal d=deal_cards(nb, 7000+s);
            Hand hp=d.hands[0]; for(Card c: d.chien) hp.push_back(c); std::sort(hp.begin(),hp.end());
            auto ec=ai_choose_ecart(hp,cfg.chien_size);
            std::string why; bool legal=ecart_is_legal(hp,ec,cfg.chien_size,&why);
            bool clean=true; for(Card c: ec) if(is_bout(c)||(is_suited(c)&&suit_rank(c)==13)) clean=false;
            CHECK(legal && clean, "ecart IA sans bout/Roi et legal");
        }
    }

    // 3) appel au roi : carte Roi (ou Dame) valide, non triviale
    for(uint64_t s=0;s<200;++s){
        Deal d=deal_cards(5, 9000+s);
        Card k=ai_choose_king(d.hands[0]);
        bool isKingOrQueen = is_suited(k) && (suit_rank(k)==13 || suit_rank(k)==12);
        CHECK(isKingOrQueen, "appel = Roi ou Dame");
    }

    // 4) auto-parties completes : invariants (checks internes) sur 3/4/5 j.
    int played=0;
    for(int nb: {3,4,5}){
        std::array<AILevel,5> lv={AI_MEDIUM,AI_MEDIUM,AI_MEDIUM,AI_MEDIUM,AI_MEDIUM};
        for(uint64_t s=0;s<150;++s){ SimOut o=simulate(nb, 20000+100*nb+s, 55555+s, lv); if(o.played) played++; }
    }
    CHECK(played>0, "des donnes ont ete jouees (enchere non degeneree)");

    // 5) FORCE du jeu de la carte : memes donnes, defenseurs EASY vs HARD.
    //    Preneur = siege 0 (Garde, seul), joue MEDIUM. Defenseurs meilleurs -> preneur marque moins.
    {
        const int N=4000; long sum_easy=0, sum_hard=0; int cnt=0;
        for(int i=0;i<N;++i){
            uint64_t ds=400000+i, ps=900000+i;
            std::array<AILevel,5> easy={AI_MEDIUM,AI_EASY,AI_EASY,AI_EASY,AI_EASY};
            std::array<AILevel,5> hard={AI_MEDIUM,AI_HARD,AI_HARD,AI_HARD,AI_HARD};
            SimOut oe=simulate(4, ds, ps, easy, /*taker*/0, GARDE);
            SimOut oh=simulate(4, ds, ps, hard, 0, GARDE);
            if(oe.played && oh.played){ sum_easy+=oe.score.delta2[0]; sum_hard+=oh.score.delta2[0]; cnt++; }
        }
        double ae=(double)sum_easy/cnt/2.0, ah=(double)sum_hard/cnt/2.0; // en points
        printf("  [info] preneur seat0 : score moyen vs EASY=%.2f  vs HARD=%.2f  (n=%d)\n", ae, ah, cnt);
        CHECK(ah < ae, "defenseurs HARD font mieux que EASY (preneur marque moins)");
    }

    printf("\n==== %d OK, %d FAIL ====\n", g_pass, g_fail);
    return g_fail?1:0;
}
