// test_tarot.cpp - tests unitaires + auto-parties. Compile hote (g++ -std=c++17).
#include "tarot_core.hpp"
#include <cstdio>
#include <cassert>
#include <numeric>
#include <algorithm>
#include <set>
#include <random>
using namespace tarot;

static int g_pass=0, g_fail=0;
#define CHECK(cond, msg) do{ if(cond){g_pass++;} else {g_fail++; \
    printf("  [FAIL] %s  (%s:%d)\n", msg, __FILE__, __LINE__);} }while(0)

static Trick mk(std::initializer_list<Play> l){ return Trick(l); }

int main(){
    // ---------- 1. valeurs & total du deck ----------
    int tot=0; for(Card c=0;c<DECK_SIZE;++c) tot+=points2(c);
    CHECK(tot==182, "total deck = 91 points (182 demi)");
    CHECK(points2(56)==9 && points2(76)==9 && points2(EXCUSE)==9, "bouts valent 4.5");
    CHECK(points2(13)==9,  "Roi de Coeur vaut 4.5");   // id13 = Roi Coeur
    CHECK(points2(12)==7,  "Dame vaut 3.5");
    CHECK(points2(11)==5,  "Cavalier vaut 2.5");
    CHECK(points2(10)==3,  "Valet vaut 1.5");
    CHECK(points2(0)==1,   "1 de Coeur vaut 0.5");
    CHECK(is_trump(56)&&is_trump(76)&&!is_trump(77), "atouts 1..21, Excuse hors atout");

    // ---------- 2. distribution 3/4/5 ----------
    for(int nb: {3,4,5}){
        Deal d = deal_cards(nb, 12345+nb);
        TableConfig cfg = table_config(nb);
        std::set<Card> seen; int cnt=0;
        for(auto& h: d.hands){ CHECK((int)h.size()==cfg.hand_size,"taille de main"); 
            for(Card c: h){ seen.insert(c); cnt++; } }
        for(Card c: d.chien){ seen.insert(c); cnt++; }
        CHECK((int)d.chien.size()==cfg.chien_size, "taille du chien");
        CHECK(cnt==78 && (int)seen.size()==78, "78 cartes uniques distribuees");
    }

    // ---------- 3. gagnant de pli ----------
    // couleur suivie : plus haute de la couleur demandee
    CHECK(trick_winner(mk({{0,5},{1,9},{2,2}}))==1, "plus haute de la couleur gagne"); // Coeurs 6,10,3
    // atout bat la couleur
    CHECK(trick_winner(mk({{0,13},{1,57},{2,3}}))==1, "atout coupe et gagne");         // Roi Coeur vs A2
    // plus haut atout gagne
    CHECK(trick_winner(mk({{0,57},{1,76},{2,60}}))==1, "plus haut atout gagne");       // A2,A21,A5
    // Excuse ne gagne jamais
    CHECK(trick_winner(mk({{0,EXCUSE},{1,5},{2,2}}))==1, "Excuse ne gagne pas");
    // meneur joue Excuse : la couleur est fixee par la 2e carte
    CHECK(led_suit(mk({{0,EXCUSE},{1,5}}))==COEUR, "Excuse en tete ne fixe pas la couleur");

    // ---------- 4. coups legaux ----------
    // doit fournir la couleur demandee
    {
        Hand h={2,5,30,60};                 // 3C,6C, 3T, A5
        Trick t=mk({{0,9}});                // Coeur demande
        Hand lm=legal_moves(h,t);
        CHECK(lm.size()==2 && std::find(lm.begin(),lm.end(),2)!=lm.end()
              && std::find(lm.begin(),lm.end(),5)!=lm.end(), "obligation de fournir la couleur");
    }
    // pas la couleur -> doit couper
    {
        Hand h={30,31,60};                  // que du Trefle + un atout
        Trick t=mk({{0,9}});                // Coeur demande
        Hand lm=legal_moves(h,t);
        CHECK(lm.size()==1 && lm[0]==60, "defausse impossible : doit couper");
    }
    // atout deja pose -> doit surcouper si possible
    {
        Hand h={58,62,30};                  // A3, A7, 3T
        Trick t=mk({{0,9},{1,60}});         // Coeur puis A5
        Hand lm=legal_moves(h,t);
        CHECK(lm.size()==1 && lm[0]==62, "obligation de surcouper (A7 > A5)");
    }
    // ne peut pas surcouper -> fournit un atout (sous-coupe autorisee)
    {
        Hand h={57,58,30};                  // A2,A3,3T
        Trick t=mk({{0,9},{1,65}});         // Coeur puis A10
        Hand lm=legal_moves(h,t);
        CHECK(lm.size()==2, "sous-coupe autorisee si surcoupe impossible");
    }
    // Excuse toujours jouable
    {
        Hand h={2,EXCUSE}; Trick t=mk({{0,9}});
        Hand lm=legal_moves(h,t);
        CHECK(std::find(lm.begin(),lm.end(),EXCUSE)!=lm.end(), "Excuse jouable meme en devant fournir");
    }

    // ---------- 5. ecart ----------
    {
        Hand src={0,1,2,13,56,76,EXCUSE,30,31,40,41,42}; // avec Roi(13),bouts,excuse
        std::string why;
        CHECK(!ecart_is_legal(src,{13},1,&why), "Roi non ecartable");
        CHECK(!ecart_is_legal(src,{56},1,&why), "Petit non ecartable");
        CHECK(!ecart_is_legal(src,{EXCUSE},1,&why), "Excuse non ecartable");
        CHECK(ecart_is_legal(src,{0},1,&why),  "carte basse ecartable");
        CHECK(!ecart_is_legal(src,{60},1,&why),"atout ecarte alors que basses dispo -> illegal");
    }

    // ---------- 6. cible selon bouts ----------
    CHECK(target2(0)==112&&target2(1)==102&&target2(2)==82&&target2(3)==72, "cibles 56/51/41/36");

    // ---------- 7. scoring chiffre ----------
    {   // 4 joueurs, Garde (x2), preneur 48 pts (96 demi), 2 bouts -> cible 41, ecart +7
        ScoreInput in{}; in.nb_players=4; in.contract=GARDE; in.taker=0; in.partner=-1;
        in.points2_taker=96; in.bouts=2; in.petit_au_bout_team=-1; in.poignee_level=0; in.poignee_team=-1;
        ScoreResult r=score_deal(in);
        CHECK(r.made && r.ecart2==14, "ecart = 7 points");
        // base=(25+7)=32, x2 = 64 par defenseur ; preneur +3*64=192
        CHECK(r.delta[0]==192 && r.delta[1]==-64 && r.delta[2]==-64 && r.delta[3]==-64,
              "4j Garde : preneur +192, defenseurs -64");
        int s=0; for(int p=0;p<4;p++) s+=r.delta2[p]; CHECK(s==0, "somme nulle");
    }
    {   // 5 joueurs avec partenaire, Petite (x1), chute -2 pts, 1 bout -> cible 51
        ScoreInput in{}; in.nb_players=5; in.contract=PETITE; in.taker=0; in.partner=2;
        in.points2_taker=98; in.bouts=1; in.petit_au_bout_team=-1; in.poignee_level=0; in.poignee_team=-1;
        // 98 demi = 49 pts, cible 51 -> chute de 2 (ecart2=4). base=25+2=27 x1=27 -> preneur perd
        ScoreResult r=score_deal(in);
        CHECK(!r.made && r.ecart2==4, "chute de 2 points");
        CHECK(r.delta[0]==-54 && r.delta[2]==-27 && r.delta[1]==27 && r.delta[3]==27 && r.delta[4]==27,
              "5j : preneur -54, partenaire -27, 3 defenseurs +27");
        int s=0; for(int p=0;p<5;p++) s+=r.delta2[p]; CHECK(s==0, "somme nulle");
    }

    // ---------- 8. auto-parties : invariants ----------
    auto self_play=[&](int nb, uint64_t seed)->void{
        Deal d = deal_cards(nb, seed);
        // preneur = joueur 0, seul (teamA = {0}) ; contrat Garde, chien au preneur via ecart
        std::array<bool,5> teamA={false,false,false,false,false}; teamA[0]=true;
        // ecart : le preneur prend le chien, ecarte chien_size cartes basses legales
        TableConfig cfg=table_config(nb);
        Hand h0=d.hands[0]; for(Card c: d.chien) h0.push_back(c);
        std::sort(h0.begin(),h0.end());
        std::vector<Card> ecart;
        for(Card c: h0){ if((int)ecart.size()>=cfg.chien_size) break;
            if(!is_bout(c) && !is_trump(c) && !(is_suited(c)&&suit_rank(c)==13)) ecart.push_back(c); }
        // retire l'ecart de la main du preneur
        for(Card e: ecart) h0.erase(std::find(h0.begin(),h0.end(),e));
        std::vector<Hand> hands=d.hands; hands[0]=h0;

        HandRunner hr(nb, hands, 0, teamA, ecart, CHIEN_TO_TAKER);
        std::mt19937 rng((unsigned)seed);
        int guard=0;
        while(!hr.done() && guard++<10000){
            int p=hr.to_play();
            Hand lm=hr.legal(p);
            assert(!lm.empty());
            Card c=lm[rng()%lm.size()];
            bool ok=hr.play(p,c); assert(ok);
        }
        CHECK(hr.done(), "partie terminee");
        int total=(int)hr.won_A().size()+(int)hr.won_B().size();
        CHECK(total==78, "toutes les cartes dans les tapis");
        int pA=0,pB=0; for(Card c:hr.won_A())pA+=points2(c); for(Card c:hr.won_B())pB+=points2(c);
        CHECK(pA+pB==182, "points conserves (182 demi)");
        CHECK(pA==hr.points2_taker(), "points preneur coherents");
        // scoring : ne doit jamais lever, somme nulle
        ScoreInput in{}; in.nb_players=nb; in.contract=GARDE; in.taker=0; in.partner=-1;
        in.points2_taker=pA; in.bouts=hr.bouts_taker();
        in.petit_au_bout_team=hr.petit_au_bout_team(); in.poignee_level=0; in.poignee_team=-1;
        ScoreResult r=score_deal(in);
        int s=0; for(int p=0;p<nb;p++) s+=r.delta2[p]; CHECK(s==0, "score somme nulle");
    };
    for(int nb: {3,4,5}) for(uint64_t s=0;s<200;++s) self_play(nb, 1000*nb+s);

    // ---------- bilan ----------
    printf("\n==== %d OK, %d FAIL ====\n", g_pass, g_fail);
    return g_fail? 1:0;
}
