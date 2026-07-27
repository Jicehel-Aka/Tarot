/*
  game/tarot_i18n.cpp — table 5 langues. Sans accents (police ASCII).
*/
#include "game/tarot_i18n.h"
#include "core/i18n.h"     // i18n::get_language() / Lang

namespace tgi {

// Ordre colonnes : FR, EN, DE, ES, IT (== i18n::Lang)
static const char* TBL[T_COUNT][5] = {
/* T_TITLE        */ {"TAROT DE JICEHEL","TAROT DE JICEHEL","TAROT DE JICEHEL","TAROT DE JICEHEL","TAROT DE JICEHEL"},
/* T_SUBTITLE     */ {"Quatre Royaumes","Four Kingdoms","Vier Koenigreiche","Cuatro Reinos","Quattro Regni"},
/* T_PLAYERS      */ {"Joueurs","Players","Spieler","Jugadores","Giocatori"},
/* T_LEVEL        */ {"Niveau","Level","Stufe","Nivel","Livello"},
/* T_EASY         */ {"Facile","Easy","Leicht","Facil","Facile"},
/* T_MEDIUM       */ {"Moyen","Medium","Mittel","Medio","Medio"},
/* T_HARD         */ {"Difficile","Hard","Schwer","Dificil","Difficile"},
/* T_START        */ {"A: Jouer","A: Play","A: Spielen","A: Jugar","A: Gioca"},
/* T_BID_PROMPT   */ {"Enchere","Bidding","Reizen","Subasta","Dichiarazione"},
/* T_PASS         */ {"Passe","Pass","Weiter","Paso","Passo"},
/* T_PETITE       */ {"Petite","Small","Klein","Pequena","Piccola"},
/* T_GARDE        */ {"Garde","Guard","Garde","Guardia","Guardia"},
/* T_GARDE_SANS   */ {"Garde Sans","Guard w/o","Garde Ohne","Guardia Sin","Guardia Senza"},
/* T_GARDE_CONTRE */ {"Garde Contre","Guard against","Garde Gegen","Guardia Contra","Guardia Contro"},
/* T_TAKER        */ {"Preneur","Taker","Alleinsp.","Tomador","Prenditore"},
/* T_CONTRACT     */ {"Contrat","Contract","Vertrag","Contrato","Contratto"},
/* T_CALL_KING    */ {"Appel au roi","Call a king","Koenig rufen","Llama un rey","Chiama un re"},
/* T_PICK_SUIT    */ {"LR: couleur  A: ok","LR: suit  A: ok","LR: Farbe  A: ok","LR: palo  A: ok","LR: seme  A: ok"},
/* T_ECART_PROMPT */ {"Ecart","Discard","Legen","Descarte","Scarto"},
/* T_ECART_LEFT   */ {"a poser","to pick","zu legen","por poner","da mettere"},
/* T_ECART_BAD    */ {"Interdit (bout/Roi)","Not allowed","Verboten","Prohibido","Vietato"},
/* T_YOUR_TURN    */ {"A vous","Your turn","Du bist dran","Tu turno","Tocca a te"},
/* T_WAIT         */ {"...","...","...","...","..."},
/* T_WON_BY       */ {"Pli pour","Trick to","Stich fuer","Baza para","Presa a"},
/* T_SCORE        */ {"Score","Score","Punkte","Puntos","Punti"},
/* T_DEAL         */ {"Donne","Deal","Runde","Reparto","Mano"},
/* T_MADE         */ {"Contrat gagne","Contract made","Gewonnen","Contrato hecho","Contratto fatto"},
/* T_FAILED       */ {"Contrat chute","Contract failed","Verloren","Contrato caido","Contratto fallito"},
/* T_PETIT_BOUT   */ {"Petit au bout","Petit at end","Kleiner am Ende","Petit al final","Petit in fondo"},
/* T_FINAL        */ {"Partie terminee","Game over","Spielende","Fin de partida","Fine partita"},
/* T_PRESS_A      */ {"A: continuer","A: continue","A: weiter","A: continuar","A: continua"},
/* T_YOU          */ {"Vous","You","Du","Tu","Tu"},
/* T_SEAT         */ {"Siege","Seat","Platz","Asiento","Posto"},
/* T_ALONE        */ {"seul","alone","allein","solo","solo"},
/* T_PARTNER      */ {"Partenaire","Partner","Partner","Companero","Compagno"},
};

const char* T(Str s){
    int l = (int)i18n::get_language();
    if (l < 0 || l > 4) l = 0;
    if (s >= T_COUNT) return "?";
    return TBL[s][l];
}

} // namespace tgi
