# tarot_core — moteur de règles Tarot FFT (Tarot de Jicehel)

C++17 portable, **zéro dépendance AKA**. Compile et se teste sur hôte (`make test`)
et s'intègre tel quel comme component ESP-IDF (`CMakeLists.txt` fourni).
Séparation volontaire moteur / rendu / IA (leçon mAKArena : l'IA travaillera **toujours
sur des copies de mains**, jamais sur l'état rendu).

## Modèle de carte (`card.hpp`)
Carte = `uint8_t` 0..77.
- `0..55` couleurs : `suit = id/14` (0 Cœur, 1 Carreau, 2 Trèfle, 3 Pique),
  `rang = id%14` → 1,2,…,10,Valet,Cavalier,Dame,Roi (force croissante).
- `56..76` atouts 1..21 (`trump_num = id-55`). `PETIT=56`, `VINGT1=76`.
- `77` Excuse.

Valeurs en **demi-points entiers** (pas de flottant) : bout/Roi=9, Dame=7, Cavalier=5,
Valet=3, autres=1. Total du jeu = **182** (91 points). Cibles preneur selon bouts :
`target2()` → 112/102/82/72 (= 56/51/41/36).

## API (`tarot_core.hpp`)
- `deal_cards(nb, seed)` → mains + chien (3→24/6, 4→18/6, 5→15/**3**), deck mélangé déterministe.
- `resolve_bidding(choices)` → preneur + contrat (Passe/Petite/Garde/Garde Sans/Garde Contre).
- `ecart_is_legal(main+chien, écart, chien_size)` → interdit bouts, Rois, Excuse ; atouts seulement si forcé.
- Jeu de la carte : `led_suit`, `trick_winner`, `legal_moves` (fournir → couper → **surcouper** ; Excuse jouable partout, ne gagne jamais).
- `HandRunner` : déroule une donne pli par pli (API pas-à-pas réutilisable par l'UI),
  gère l'Excuse (conservée + restitution d'une basse ; perdue au dernier pli hors chelem),
  le petit au bout, et constitue les tapis A (preneur) / B (défense).
- `score_deal(ScoreInput)` → `delta`/`delta2` par joueur (somme nulle garantie),
  distribution 3/4/5 joueurs, appel au roi à 5 (partenaire), petit au bout (×mult) et poignée (prime fixe).

## Conventions retenues (ajustables)
- Score interne en **demi-points** ; `delta2[]` est exact et à somme nulle. `delta[]` = `delta2/2`
  (peut valoir un demi-point réel — le comptage FFT le permet). L'affichage final gère le `.5`.
- Petit au bout = +10 ×mult au camp qui gagne le **dernier** pli contenant le Petit.
- Poignée : primes fixes 20/30/40 (simple/double/triple), hors multiplicateur.
- Excuse au dernier pli : perdue au gagnant (cas chelem non traité en v1).

## À faire (v2)
- Annonces **Chelem** (± petit au bout imposé) et **misère**.
- Seuils de **poignée** dépendant du nombre de joueurs (comptage des atouts en main, Excuse substituable).
- Convention exacte d'arrondi du demi-point si tu veux des scores entiers stricts.
- `tarot_ai` : politique d'enchère + jeu de la carte (3 niveaux, leviers bruit/blunder), sur copies de mains.
- Couche `tarot_render` (blit atlas 60×80) + intégration `gb_core`/`gb_graphics` (attend le squelette AKAsseBricks/tAKAtris).

## Tests
`make test` → suite d'assertions (valeurs, distribution, plis, légalité, écart, scoring chiffré)
+ 600 auto-parties aléatoires (200 × 3/4/5 j.) vérifiant conservation cartes/points et score à somme nulle.
