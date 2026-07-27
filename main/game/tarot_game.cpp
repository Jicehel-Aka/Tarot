/*
  game/tarot_game.cpp — machine a etats du Tarot de Jicehel.
  Siege 0 = humain ; sieges 1..nb-1 = IA (tarot_ai). Regles = tarot_core.
  Rendu via render/ (tr_draw_*) et la facade core/graphics.h.
*/
#include "game/tarot_game.h"
#include "game/tarot_i18n.h"
#include "render/tarot_render.h"
#include "render/table_layout.h"
#include "render/atlas_layout.h"
#include "assets/cards_asset.h"    // title_pixels()
#include "core/graphics.h"
#include "core/audio.h"
#include "gb_ll_common.h"     // EXPANDER_KEY_*
#include <algorithm>
#include <cstdio>

using namespace tarot;
using tgi::T;

static const uint16_t TABLE_GREEN = 0x2A22;   // feutrine (BGR565)
static const uint32_t AI_DELAY    = 650;      // ms entre coups IA
static const uint32_t TRICK_SHOW  = 800;      // ms d'affichage du pli gagne

static void fill_band(int x,int y,int w,int h,uint16_t c);   // defini plus bas

// disposition adaptative de la main : 2 rangees decalees si beaucoup de cartes,
// 1 rangee quand il en reste peu. La derniere carte de chaque rangee reste entiere.
struct HL { int rows, per_row, reveal, count; };
static HL hand_layout(int n){
    const int usable = tlayout::SCREEN_W - 6, cw = tcards::CARD_W;
    int rows    = (n > 10) ? 2 : 1;
    int per_row = (rows == 2) ? (n + 1) / 2 : n;
    int reveal  = (per_row > 1) ? (usable - cw) / (per_row - 1) : cw;
    if (reveal > cw) reveal = cw;
    if (reveal < 14) reveal = 14;
    return { rows, per_row, reveal, n };
}
static int g_hand_top_y = 124;   // Y de la rangee du haut : 72 (separe) / 124 (decale)
static void hand_pos(const HL& L, int i, int& x, int& y){
    int row = (L.rows == 2 && i >= L.per_row) ? 1 : 0;
    int idx = (row == 0) ? i : i - L.per_row;
    int rowcount = (row == 0) ? L.per_row : (L.count - L.per_row);
    int rowW = (rowcount - 1) * L.reveal + tcards::CARD_W;
    int x0 = (tlayout::SCREEN_W - rowW) / 2;
    x = x0 + idx * L.reveal;
    int ybot = tlayout::SCREEN_H - tcards::CARD_H - 2;   // 158
    y = (L.rows == 2) ? (row == 0 ? g_hand_top_y : ybot) : ybot;
}

static inline bool hit(const Keys& k, uint32_t m){ return (k.pressed & m) != 0; }
static inline void click(){ g_sfx.play_tone(660.f, 30, 0.5f); }
static inline void buzz(){  g_sfx.play_tone(160.f, 90, 0.5f); }

// libelles localises des contrats
static const char* contract_name(Bid b){
    switch(b){ case PETITE:return T(tgi::T_PETITE); case GARDE:return T(tgi::T_GARDE);
        case GARDE_SANS:return T(tgi::T_GARDE_SANS); case GARDE_CONTRE:return T(tgi::T_GARDE_CONTRE);
        default:return T(tgi::T_PASS); }
}

// ----------------------------------------------------------------- cycle de vie
void tgame_init(TarotGame& g){ g.phase = TarotGame::Phase::Title; }
bool tgame_in_progress(const TarotGame& g){
    using P = TarotGame::Phase;
    return g.phase!=P::Title && g.phase!=P::GameOver;
}

void tgame_new_game(TarotGame& g){
    g.dealer=0; g.deals_played=0; g.total={0,0,0,0,0};
    delete g.hr; g.hr=nullptr;
    g.phase = TarotGame::Phase::Deal;
}

// distribue et lance l'enchere
static void start_deal(TarotGame& g){
    uint64_t seed = ((uint64_t)g.rng() << 20) ^ g.rng();
    g.deal = deal_cards(g.nb, seed);
    g.contract=PASSE; g.taker=-1; g.partner=-1;
    g.teamA={false,false,false,false,false};
    delete g.hr; g.hr=nullptr;
    g.current_bidder = (g.dealer+1)%g.nb;
    g.bids_done=0; g.highest=PASSE; g.highest_by=-1;
    g.bid_cursor=1;                       // PETITE par defaut sur le curseur humain
    g.sel=0; g.scored=false;
    g.phase = TarotGame::Phase::Bidding;
}

static void setup_teams(TarotGame& g){
    g.teamA={false,false,false,false,false};
    g.teamA[g.taker]=true;
    if(g.nb==5 && g.partner>=0 && g.partner!=g.taker) g.teamA[g.partner]=true;
}

// construit le HandRunner et passe en jeu
static void begin_play(TarotGame& g, const std::vector<Card>& pile, ChienDest dest, uint32_t now){
    delete g.hr;
    g.hr = new HandRunner(g.nb, g.deal.hands, g.taker, g.teamA, pile, dest);
    g.sel=0; g.prev_trick_size=0; g.phase=TarotGame::Phase::Playing;
    g.timer_ms = now + AI_DELAY;
}

// resout appel au roi (partenaire) puis oriente vers ecart/jeu
static void after_bidding(TarotGame& g, uint32_t now){
    setup_teams(g);
    TableConfig cfg = table_config(g.nb);
    if(g.contract==PETITE || g.contract==GARDE){
        // constitue le pool preneur (main + chien) pour l'ecart
        g.ecart_pool = g.deal.hands[g.taker];
        for(Card c: g.deal.chien) g.ecart_pool.push_back(c);
        std::sort(g.ecart_pool.begin(), g.ecart_pool.end());
        g.ecart_needed = cfg.chien_size;
        g.ecart_sel.assign(g.ecart_pool.size(), 0);
        g.sel=0;
        if(g.taker!=0){                    // ecart IA immediat
            auto ec = ai_choose_ecart(g.ecart_pool, g.ecart_needed);
            Hand red = g.ecart_pool;
            for(Card e: ec) red.erase(std::find(red.begin(),red.end(),e));
            g.deal.hands[g.taker]=red;
            begin_play(g, ec, CHIEN_TO_TAKER, now);
        } else {
            g.phase=TarotGame::Phase::Ecart;
        }
    } else if(g.contract==GARDE_SANS){
        begin_play(g, g.deal.chien, CHIEN_TO_TAKER, now);
    } else { // GARDE_CONTRE
        begin_play(g, g.deal.chien, CHIEN_TO_DEFENSE, now);
    }
}

static void resolve_king(TarotGame& g, uint32_t now){
    for(int p=0;p<g.nb;p++)
        if(std::find(g.deal.hands[p].begin(),g.deal.hands[p].end(),g.called_king)!=g.deal.hands[p].end())
            g.partner=p;
    after_bidding(g, now);
}

// bascule vers l'appel au roi (5j) ou directement vers ecart/jeu
static void take_over(TarotGame& g, uint32_t now){
    g.taker=g.highest_by; g.contract=g.highest;
    if(g.nb==5){
        g.king_suit=0;
        if(g.taker!=0){ g.called_king = ai_choose_king(g.deal.hands[g.taker]); resolve_king(g, now); }
        else { g.phase=TarotGame::Phase::KingCall; }
    } else {
        after_bidding(g, now);
    }
}

// enregistre un coup et gere fin de pli / fin de donne
static void commit_play(TarotGame& g, int p, Card c, uint32_t now){
    // fige le pli si ce coup le complete (pour l'affichage TrickEnd)
    if((int)g.hr->current_trick().size()==g.nb-1){
        g.shown_trick = g.hr->current_trick();
        g.shown_trick.push_back({p,c});
    }
    g.hr->play(p,c);
    if(g.hr->current_trick().empty()){          // un pli vient d'etre resolu
        if(g.hr->done()){ g.phase=TarotGame::Phase::Scoring; g.timer_ms=now; }
        else { g.winner_seat=g.hr->leader(); g.phase=TarotGame::Phase::TrickEnd; g.timer_ms=now+TRICK_SHOW; }
    }
}

static void do_scoring(TarotGame& g){
    ScoreInput in{}; in.nb_players=g.nb; in.contract=g.contract; in.taker=g.taker; in.partner=g.partner;
    in.points2_taker=g.hr->points2_taker(); in.bouts=g.hr->bouts_taker();
    in.petit_au_bout_team=g.hr->petit_au_bout_team(); in.poignee_level=0; in.poignee_team=-1;
    g.last_score = score_deal(in);
    for(int p=0;p<g.nb;p++) g.total[p]+=g.last_score.delta[p];
}

// ----------------------------------------------------------------- update
void tgame_update(TarotGame& g, const Keys& k, uint32_t now){
    using P = TarotGame::Phase;
    switch(g.phase){

    case P::Title:
        if(hit(k,EXPANDER_KEY_UP)||hit(k,EXPANDER_KEY_DOWN)){ g.title_cursor^=1; click(); }
        if(hit(k,EXPANDER_KEY_LEFT)||hit(k,EXPANDER_KEY_RIGHT)){
            int d = hit(k,EXPANDER_KEY_RIGHT)?1:-1;
            if(g.title_cursor==0){ g.nb += d; if(g.nb<3)g.nb=5; if(g.nb>5)g.nb=3; }
            else { int l=(int)g.level+d; if(l<0)l=2; if(l>2)l=0; g.level=(AILevel)l; }
            click();
        }
        if(hit(k,EXPANDER_KEY_A)){ click(); tgame_new_game(g); }
        break;

    case P::Deal:
        start_deal(g);
        break;

    case P::Bidding: {
        if(g.bids_done>=g.nb){                 // tour d'enchere termine
            if(g.highest==PASSE){ g.dealer=(g.dealer+1)%g.nb; g.phase=P::Deal; }
            else take_over(g, now);
            break;
        }
        int p=g.current_bidder;
        if(p==0){                              // humain
            // navigation sur les encheres autorisees (> highest, + PASSE)
            if(hit(k,EXPANDER_KEY_DOWN)){ g.bid_cursor=std::max(0,g.bid_cursor-1); click(); }
            if(hit(k,EXPANDER_KEY_UP)){   g.bid_cursor=std::min(4,g.bid_cursor+1); click(); }
            if(hit(k,EXPANDER_KEY_A)){
                Bid chosen=(Bid)g.bid_cursor;
                if(chosen!=PASSE && chosen<=g.highest){ buzz(); }   // doit surencherir
                else {
                    if(chosen>g.highest){ g.highest=chosen; g.highest_by=0; }
                    g.bids_done++; g.current_bidder=(g.current_bidder+1)%g.nb; click();
                }
            }
        } else if(now>=g.timer_ms){            // IA
            Bid chosen=ai_choose_bid(g.deal.hands[p], g.nb, g.level, g.rng);
            if(chosen<=g.highest) chosen=PASSE;
            if(chosen>g.highest){ g.highest=chosen; g.highest_by=p; }
            g.bids_done++; g.current_bidder=(g.current_bidder+1)%g.nb;
            g.timer_ms=now+AI_DELAY;
        }
        break; }

    case P::KingCall:
        if(hit(k,EXPANDER_KEY_LEFT)){  g.king_suit=(g.king_suit+3)%4; click(); }
        if(hit(k,EXPANDER_KEY_RIGHT)){ g.king_suit=(g.king_suit+1)%4; click(); }
        if(hit(k,EXPANDER_KEY_A)){ g.called_king=(Card)(g.king_suit*14+13); click(); resolve_king(g, now); }
        break;

    case P::Ecart: {   // humain uniquement (IA gere en amont)
        int n=(int)g.ecart_pool.size();
        HL L=hand_layout(n);
        if(hit(k,EXPANDER_KEY_LEFT)){  g.sel=(g.sel-1+n)%n; click(); }
        if(hit(k,EXPANDER_KEY_RIGHT)){ g.sel=(g.sel+1)%n; click(); }
        if(hit(k,EXPANDER_KEY_DOWN) && L.rows==2 && g.sel<L.per_row){ int t=g.sel+L.per_row; if(t<n){g.sel=t;click();} }
        if(hit(k,EXPANDER_KEY_UP)   && L.rows==2 && g.sel>=L.per_row){ g.sel-=L.per_row; click(); }
        if(hit(k,EXPANDER_KEY_A)){     // (de)selectionne la carte courante
            Card c=g.ecart_pool[g.sel];
            if(!g.ecart_sel[g.sel] && (is_bout(c)||(is_suited(c)&&suit_rank(c)==13))){ buzz(); }
            else { g.ecart_sel[g.sel]^=1; click(); }
        }
        int cnt=0; for(uint8_t s: g.ecart_sel) cnt+=s;
        if(hit(k,EXPANDER_KEY_RUN) && cnt==g.ecart_needed){
            std::vector<Card> ec; for(int i=0;i<n;i++) if(g.ecart_sel[i]) ec.push_back(g.ecart_pool[i]);
            std::string why;
            if(ecart_is_legal(g.ecart_pool, ec, g.ecart_needed, &why)){
                Hand red=g.ecart_pool; for(Card e: ec) red.erase(std::find(red.begin(),red.end(),e));
                g.deal.hands[0]=red;
                begin_play(g, ec, CHIEN_TO_TAKER, now);
            } else buzz();
        }
        break; }

    case P::Playing: {
        if(g.hr->done()){ g.phase=P::Scoring; g.timer_ms=now; break; }
        int p=g.hr->to_play();
        if(p==0){
            Hand h=g.hr->hand_of(0); int n=(int)h.size(); if(n==0) break;
            Hand lm=g.hr->legal(0);
            auto ok=[&](int i){ return std::find(lm.begin(),lm.end(),h[i])!=lm.end(); };
            if(g.sel>=n) g.sel=n-1;
            if(g.sel<0 || !ok(g.sel)){ for(int i=0;i<n;i++) if(ok(i)){ g.sel=i; break; } }
            HL L=hand_layout(n);
            if(hit(k,EXPANDER_KEY_LEFT)){  int s=g.sel; for(int t=0;t<n;t++){ s=(s-1+n)%n; if(ok(s))break; } g.sel=s; click(); }
            if(hit(k,EXPANDER_KEY_RIGHT)){ int s=g.sel; for(int t=0;t<n;t++){ s=(s+1)%n; if(ok(s))break; } g.sel=s; click(); }
            if(hit(k,EXPANDER_KEY_DOWN) && L.rows==2 && g.sel<L.per_row){          // -> rangee du bas
                int base=g.sel+L.per_row, best=-1;
                for(int off=0; off<=L.per_row; ++off){ int a=base+off,b=base-off;
                    if(a<n && a>=L.per_row && ok(a)){best=a;break;} if(b>=L.per_row && b<n && ok(b)){best=b;break;} }
                if(best>=0){ g.sel=best; click(); }
            }
            if(hit(k,EXPANDER_KEY_UP) && L.rows==2 && g.sel>=L.per_row){            // -> rangee du haut
                int base=g.sel-L.per_row, best=-1;
                for(int off=0; off<=L.per_row; ++off){ int a=base+off,b=base-off;
                    if(a>=0 && a<L.per_row && ok(a)){best=a;break;} if(b>=0 && b<L.per_row && ok(b)){best=b;break;} }
                if(best>=0){ g.sel=best; click(); }
            }
            if(hit(k,EXPANDER_KEY_A)){
                if(ok(g.sel)){ Card c=h[g.sel]; click(); commit_play(g,0,c,now); } else buzz();
            }
        } else if(now>=g.timer_ms){
            AICardCtx ctx{g.nb,&g.teamA,p};
            Card c=ai_choose_card(g.hr->hand_of(p), g.hr->current_trick(), ctx, g.level, g.rng);
            g.timer_ms=now+AI_DELAY;
            commit_play(g,p,c,now);
        }
        break; }

    case P::TrickEnd:
        if(now>=g.timer_ms){ g.shown_trick.clear(); g.phase=P::Playing; g.timer_ms=now+AI_DELAY; }
        break;

    case P::Scoring:
        if(!g.scored && g.hr){ do_scoring(g); g.scored=true; }
        if(hit(k,EXPANDER_KEY_A)){
            click();
            g.deals_played++; g.dealer=(g.dealer+1)%g.nb;
            delete g.hr; g.hr=nullptr;
            g.phase = (g.deals_played>=g.target_deals)? P::GameOver : P::Deal;
        }
        break;

    case P::GameOver:
        if(hit(k,EXPANDER_KEY_A)){ click(); g.phase=P::Title; }
        break;
    }
}

// ----------------------------------------------------------------- rendu
static void draw_hud(TarotGame& g){
    char buf[80];
    snprintf(buf,sizeof buf,"Donne %d/%d", g.deals_played+1, g.target_deals);
    gfx_text(4,2,buf,COLOR_WHITE);
    if(g.taker>=0){
        snprintf(buf,sizeof buf,"Preneur %s%d  %s", g.taker==0?"":"S", g.taker, contract_name(g.contract));
        gfx_text(4,12,buf,COLOR_YELLOW);
    }
    int n=0; n+=snprintf(buf+n,sizeof buf-n,"%s:%d", T(tgi::T_YOU), g.total[0]);
    for(int p=1;p<g.nb;p++) n+=snprintf(buf+n,sizeof buf-n,"  S%d:%d", p, g.total[p]);
    gfx_text(4,22,buf,COLOR_SILVER);
    if(!tr_atlas_ready())
        gfx_text(4,32,"! CARDS.BIN absent /sdcard/TAROT", COLOR_ORANGE);
}

// ligne d'instructions en HAUT (sous le HUD), jamais sur les cartes
static void instr(const char* s){
    fill_band(0, 32, tlayout::SCREEN_W, 11, 0x0000);
    gfx_text_center(34, s, COLOR_YELLOW);
}

static void rectb(int x,int y,int w,int h,uint16_t c){
    for(int i=0;i<w;i++){ gfx_putpixel16(x+i,y,c); gfx_putpixel16(x+i,y+h-1,c); }
    for(int j=0;j<h;j++){ gfx_putpixel16(x,y+j,c); gfx_putpixel16(x+w-1,y+j,c); }
}
static void dim_card(int x,int y){                 // grise une carte injouable
    for(int j=0;j<tcards::CARD_H;j++)
        for(int i=(j&1);i<tcards::CARD_W;i+=2) gfx_putpixel16(x+i,y+j,0x2104);
}

// legal!=nullptr -> les cartes hors 'legal' sont grisees (coup impossible).
static void draw_hand_multi(const Hand& h, int selected, const Hand* legal=nullptr){
    int n=(int)h.size(); if(!n) return;
    HL L = hand_layout(n);
    for(int i=0;i<n;i++){
        int x,y; hand_pos(L,i,x,y); int lift=(i==selected)?7:0;
        tr_draw_card(x, y-lift, h[i]);
        if(legal && std::find(legal->begin(),legal->end(),h[i])==legal->end())
            dim_card(x, y-lift);
    }
    if(selected>=0 && selected<n){                    // selection : au-dessus + liseré
        int x,y; hand_pos(L,selected,x,y);
        tr_draw_card(x, y-7, h[selected]);
        rectb(x-1, y-8, tcards::CARD_W+2, tcards::CARD_H+2, COLOR_YELLOW);
    }
}

static void draw_table(TarotGame& g, bool trick_frozen){
    gfx_clear(TABLE_GREEN);
    g_hand_top_y = 124;                 // en jeu : rangees decalees (le pli occupe le centre)
    char b[24];
    // adversaires : UN seul dos + nombre de cartes + marque preneur
    for(int s=1;s<g.nb;s++){
        auto a=tlayout::opponent_anchor(s,g.nb);
        tr_draw_back(a.x,a.y);
        snprintf(b,sizeof b,"S%d (%d)", s, (int)g.hr->hand_of(s).size());
        gfx_text(a.x, a.y+tcards::CARD_H+1, b, COLOR_SILVER);
        if(s==g.taker) gfx_text(a.x, a.y-9, "PRENEUR", COLOR_GOLD);
    }
    // roi appele (5 joueurs) en texte, pres du bandeau
    if(g.nb==5 && g.taker>=0){
        static const char* SU[4]={"Co","Ca","Tr","Pi"};
        snprintf(b,sizeof b,"Appel R-%s", SU[suit_of(g.called_king)]);
        gfx_text(176,2,b,COLOR_GOLD);
    }
    // pli : adversaires d'abord, NOTRE carte en DERNIER (jamais masquee)
    const Trick& t = trick_frozen? g.shown_trick : g.hr->current_trick();
    for(const auto& pl: t) if(pl.player!=0){
        auto sl=tlayout::trick_slot(pl.player,g.nb);
        tr_draw_table_card(sl.x,sl.y,pl.card);
    }
    for(const auto& pl: t) if(pl.player==0){
        auto sl=tlayout::trick_slot(0,g.nb);
        tr_draw_table_card(sl.x,sl.y,pl.card);
    }
    // main humaine ; pendant notre tour, on grise les coups impossibles
    int selectable = (g.phase==TarotGame::Phase::Playing && g.hr->to_play()==0)? g.sel : -1;
    Hand lm; const Hand* legalp=nullptr;
    if(g.phase==TarotGame::Phase::Playing && g.hr->to_play()==0){ lm=g.hr->legal(0); legalp=&lm; }
    draw_hand_multi(g.hr->hand_of(0), selectable, legalp);
    if(g.taker==0) gfx_text(4,114,"PRENEUR (vous)",COLOR_GOLD);
    draw_hud(g);
}

static void fill_band(int x,int y,int w,int h,uint16_t c){
    for(int yy=y; yy<y+h; ++yy) for(int xx=x; xx<x+w; ++xx) gfx_putpixel16(xx,yy,c);
}

void tgame_draw(TarotGame& g){
    using P = TarotGame::Phase;
    char buf[64];
    switch(g.phase){

    case P::Title: {
        const uint16_t* ti = title_pixels();
        if (ti) lcd_draw_bitmap(ti, tlayout::SCREEN_W, tlayout::SCREEN_H, 0, 0);
        else {                                   // repli texte si SD/atlas absent
            gfx_clear(TABLE_GREEN);
            gfx_text_center(30, T(tgi::T_TITLE), COLOR_GOLD);
            gfx_text_center(48, T(tgi::T_SUBTITLE), COLOR_SILVER);
        }
        fill_band(0, 202, tlayout::SCREEN_W, 38, 0x0000);   // bandeau reglages lisible
        const char* lv = g.level==AI_EASY?T(tgi::T_EASY):g.level==AI_MEDIUM?T(tgi::T_MEDIUM):T(tgi::T_HARD);
        snprintf(buf,sizeof buf,"%s %s:%d   %s %s:%s",
                 (g.title_cursor==0?">":" "), T(tgi::T_PLAYERS), g.nb,
                 (g.title_cursor==1?">":" "), T(tgi::T_LEVEL), lv);
        gfx_text_center(208, buf, COLOR_WHITE);
        gfx_text_center(226, T(tgi::T_START), COLOR_YELLOW);
        break; }

    case P::Bidding: {
        gfx_clear(TABLE_GREEN);
        g_hand_top_y = 72;                       // enchere : 2 rangees separees, tout visible
        draw_hand_multi(g.deal.hands[0], -1);
        draw_hud(g);
        if(g.highest!=PASSE){
            snprintf(buf,sizeof buf,"Plus haut: S%d %s", g.highest_by, contract_name(g.highest));
            gfx_text_center(44, buf, COLOR_SILVER);
        }
        if(g.current_bidder==0){
            const char* names[5]={T(tgi::T_PASS),T(tgi::T_PETITE),T(tgi::T_GARDE),T(tgi::T_GARDE_SANS),T(tgi::T_GARDE_CONTRE)};
            snprintf(buf,sizeof buf,"Enchere:  < %s >", names[g.bid_cursor]);
            gfx_text_center(56, buf, COLOR_YELLOW);
            instr("HAUT/BAS: contrat   A: valider");
        } else {
            snprintf(buf,sizeof buf,"%s %d ...", T(tgi::T_SEAT), g.current_bidder);
            gfx_text_center(56, buf, COLOR_GRAY);
            instr("Encheres en cours...");
        }
        break; }

    case P::KingCall: {
        gfx_clear(TABLE_GREEN); g_hand_top_y=124; draw_hud(g);
        draw_hand_multi(g.deal.hands[0], -1);
        gfx_text_center(70, T(tgi::T_CALL_KING), COLOR_WHITE);
        Card kc=(Card)(g.king_suit*14+13);
        tr_draw_card(130, 90, kc);                 // apercu du roi appele
        gfx_text_center(180, T(tgi::T_PICK_SUIT), COLOR_YELLOW);
        break; }

    case P::Ecart: {
        gfx_clear(TABLE_GREEN);
        g_hand_top_y = 72;                       // ecart : 2 rangees separees
        int n=(int)g.ecart_pool.size(); HL L=hand_layout(n);
        for(int i=0;i<n;i++){
            int x,y; hand_pos(L,i,x,y);
            int lift=(g.ecart_sel[i]?12:0);
            tr_draw_card(x, y-lift, g.ecart_pool[i]);
            if(i==g.sel) rectb(x-1,y-lift-1,tcards::CARD_W+2,tcards::CARD_H+2,COLOR_YELLOW);
        }
        draw_hud(g);
        int cnt=0; for(uint8_t s: g.ecart_sel) cnt+=s;
        snprintf(buf,sizeof buf,"%s : %d %s", T(tgi::T_ECART_PROMPT), g.ecart_needed-cnt, T(tgi::T_ECART_LEFT));
        gfx_text_center(50, buf, COLOR_WHITE);
        instr("FLECHES + A: (de)selection   RUN: ok");
        break; }

    case P::Playing:
        draw_table(g, /*frozen*/false);
        if(g.hr->to_play()==0) instr("FLECHES: choisir   A: jouer");
        else { snprintf(buf,sizeof buf,"Siege %d joue...", g.hr->to_play()); instr(buf); }
        break;

    case P::TrickEnd:
        draw_table(g, /*frozen*/true);
        snprintf(buf,sizeof buf,"%s %s", T(tgi::T_WON_BY),
                 g.winner_seat==0?T(tgi::T_YOU):"IA");
        gfx_text_center(150, buf, g.teamA[g.winner_seat]&&g.teamA[0]?COLOR_LIGHTGREEN:COLOR_ORANGE);
        break;

    case P::Scoring: {
        gfx_clear(TABLE_GREEN);
        gfx_text_center(24, g.last_score.made?T(tgi::T_MADE):T(tgi::T_FAILED),
                        g.last_score.made?COLOR_LIGHTGREEN:COLOR_ORANGE);
        snprintf(buf,sizeof buf,"%s %d : %d/%d %s  %d/3 %s",
                 T(tgi::T_TAKER), g.taker, g.hr->points2_taker()/2, target2(g.hr->bouts_taker())/2,
                 T(tgi::T_SCORE), g.hr->bouts_taker(), "bouts");
        gfx_text_center(48, buf, COLOR_WHITE);
        for(int p=0;p<g.nb;p++){
            snprintf(buf,sizeof buf,"%s %d : %+d   (%d)", T(tgi::T_SEAT), p, g.last_score.delta[p], g.total[p]);
            gfx_text_center(74+p*14, buf, p==0?COLOR_LIGHTGREEN:COLOR_SILVER);
        }
        if(g.hr->petit_au_bout_team()>=0) gfx_text_center(74+g.nb*14+4, T(tgi::T_PETIT_BOUT), COLOR_GOLD);
        gfx_text_center(210, T(tgi::T_PRESS_A), COLOR_YELLOW);
        break; }

    case P::GameOver: {
        gfx_clear(TABLE_GREEN);
        gfx_text_center(30, T(tgi::T_FINAL), COLOR_GOLD);
        // classement
        int order[5]={0,1,2,3,4};
        std::sort(order, order+g.nb, [&](int a,int b){ return g.total[a]>g.total[b]; });
        for(int i=0;i<g.nb;i++){
            int p=order[i];
            snprintf(buf,sizeof buf,"%d. %s %d : %+d", i+1, (p==0?T(tgi::T_YOU):T(tgi::T_SEAT)), p, g.total[p]);
            gfx_text_center(70+i*16, buf, (i==0)?COLOR_GOLD:COLOR_SILVER);
        }
        gfx_text_center(210, T(tgi::T_PRESS_A), COLOR_YELLOW);
        break; }

    default: break;
    }
}
