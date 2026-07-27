/*
  render/tarot_render.cpp — implementation, au-dessus de core/graphics.h (modele pAKAman).
*/
#include "render/tarot_render.h"
#include "render/atlas_layout.h"
#include "core/graphics.h"    // lcd_draw_partial_bitmap, gfx_* , COLOR_*

using namespace tcards;
using namespace tarot;

static const uint16_t* g_atlas = nullptr;

void tarot_render_set_atlas(const uint16_t* a) { g_atlas = a; }
bool tr_atlas_ready() { return g_atlas != nullptr; }

// ---------- rendu de repli (si CARDS.BIN absent) : carte dessinee en texte ----------
// Couleurs BGR565 (rouge sur bits de poids faible), memes teintes que les badges.
static const uint16_t SUITCOL[4] = { 0x001F /*Coeur rouge*/, 0x07E0 /*Carreau vert*/,
                                     0x07FF /*Trefle jaune*/, 0xF81F /*Pique violet*/ };
static const uint16_t GOLD = 0x053F, CREAM = 0xEF7D, INK = 0x0000, WHITE = 0xFFFF, BACKBLUE = 0xF800;

static void fillr(int x,int y,int w,int h,uint16_t col){
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) gfx_putpixel16(x+i,y+j,col);
}
static void card_short(Card c, char* o){
    if(is_excuse(c)){ o[0]='E'; o[1]='x'; o[2]=0; return; }
    if(is_trump(c)){ int n=trump_num(c);
        if(n>=10){ o[0]='0'+n/10; o[1]='0'+n%10; o[2]=0; } else { o[0]='0'+n; o[1]=0; } return; }
    static const char* R[14]={"A","2","3","4","5","6","7","8","9","10","V","C","D","R"};
    const char* r=R[c%14]; int i=0; while(r[i]){ o[i]=r[i]; i++; } o[i]=0;
}
static void draw_card_fallback(int x,int y,Card c){
    fillr(x,y,CARD_W,CARD_H,CREAM);
    for(int i=0;i<CARD_W;i++){ gfx_putpixel16(x+i,y,INK); gfx_putpixel16(x+i,y+CARD_H-1,INK); }
    for(int j=0;j<CARD_H;j++){ gfx_putpixel16(x,y+j,INK); gfx_putpixel16(x+CARD_W-1,y+j,INK); }
    fillr(x+2,y+2,20,26,INK);                       // badge coin (visible en eventail)
    char buf[4]; card_short(c,buf);
    gfx_text(x+4,y+4,buf,WHITE);
    uint16_t col = (is_excuse(c)||is_trump(c)) ? GOLD : SUITCOL[suit_of(c)];
    fillr(x+5,y+18,12,8,col);                       // pastille = enseigne / atout
}
static void draw_back_fallback(int x,int y){
    fillr(x,y,CARD_W,CARD_H,BACKBLUE);
    for(int i=0;i<CARD_W;i++){ gfx_putpixel16(x+i,y,INK); gfx_putpixel16(x+i,y+CARD_H-1,INK); }
    for(int j=0;j<CARD_H;j++){ gfx_putpixel16(x,y+j,INK); gfx_putpixel16(x+CARD_W-1,y+j,INK); }
    gfx_text(x+18,y+36,"AKA",WHITE);
}

static inline void blit_index(int idx, int x, int y) {
    if (g_atlas) {
        int sx, sy; src_xy(idx, sx, sy);
        lcd_draw_partial_bitmap(g_atlas, ATLAS_W, ATLAS_H, sx, sy, CARD_W, CARD_H, x, y);
    } else if (idx == TAROT_BACK) {
        draw_back_fallback(x, y);
    } else {
        draw_card_fallback(x, y, (Card)idx);
    }
}

void tr_draw_card(int x, int y, tarot::Card c) { blit_index((int)c, x, y); }
void tr_draw_back(int x, int y)                { blit_index(TAROT_BACK, x, y); }

int tr_draw_hand(int x, int y, const tarot::Card* cards, int n,
                 int reveal, int selected, int lift) {
    // Gauche -> droite : la carte de droite recouvre la precedente, laissant sa
    // bande gauche (badge rang+enseigne) visible. La derniere apparait en entier.
    for (int i = 0; i < n; ++i) {
        int cx = x + i * reveal;
        int cy = y - (i == selected ? lift : 0);
        blit_index((int)cards[i], cx, cy);
    }
    if (selected >= 0 && selected < n)          // redessine la selection au-dessus
        blit_index((int)cards[selected], x + selected * reveal, y - lift);
    return (n > 0) ? (x + (n - 1) * reveal + CARD_W) - x : 0;
}

int tr_draw_backs(int x, int y, int n, int reveal) {
    for (int i = 0; i < n; ++i) blit_index(TAROT_BACK, x + i * reveal, y);
    return (n > 0) ? (n - 1) * reveal + CARD_W : 0;
}

void tr_draw_table_card(int x, int y, tarot::Card c) {
    blit_index((int)c, x, y);   // la carte 60x80 est opaque, elle se detache seule
}
