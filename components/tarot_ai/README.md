# tarot_ai — IA du Tarot de Jicehel

Pur C++17, dépend uniquement de `tarot_core`. **Toujours sur copies de mains**
(leçon mAKArena : jamais l'état rendu). Décisions par heuristiques ; 3 niveaux
via leviers **bruit d'enchère** + **probabilité de gaffe** (pas seulement la profondeur).

## API (`tarot_ai.hpp`)
- `ai_choose_bid(hand, nb, level, rng)` — Passe→Garde Contre selon une évaluation
  (`ai_hand_strength` : atouts, bouts, Rois, coupes/singletons ; Petit valorisé s'il
  est escorté). Bruit ±6 (EASY) / ±2 (MEDIUM) / 0 (HARD).
- `ai_choose_ecart(main+chien, chien_size)` — écart légal, jamais bout/Roi ; vide les
  couleurs courtes pour créer des coupes ; complète par les atouts bas seulement si forcé.
- `ai_choose_king(main)` — appel au roi (5 j.) : Roi non possédé de sa couleur la plus
  longue ; Dame si les 4 Rois sont en main.
- `ai_choose_card(hand, trick, ctx, level, rng)` — jeu de la carte : chasse aux atouts
  quand on est attaquant fourni, encaisse un Roi au démarrage, coupe/surcoupe au moindre
  coût, donne des points au partenaire maître en fin de pli, garde bouts/Rois et joue
  l'Excuse pour se défausser sans rien perdre. Niveau EASY = 35 % de gaffe, MEDIUM 12 %, HARD 0 %.

## Niveaux
`AI_EASY / AI_MEDIUM / AI_HARD` → `ai_profile()` = { bruit_enchère, gaffe }.

## Tests (`make test` à la racine du bundle)
- Enchère : main monstre ≥ Garde, main faible = Passe, force monstre > faible.
- Écart : jamais bout/Roi, toujours légal (`ecart_is_legal`), bonne taille (3/4 j.).
- Appel au roi : renvoie bien un Roi (ou une Dame) valide.
- Auto-parties complètes 3/4/5 j. : coups légaux, cartes/points conservés, score à somme nulle.
- **Force du jeu de la carte** (donnes identiques, défenseurs EASY vs HARD) : les HARD font
  marquer moins le preneur — vérifié statistiquement sur 4000 donnes.

## À faire (v2)
- Détermination Monte-Carlo (échantillonnage des mains cachées) pour renforcer le niveau HARD.
- Mémoire des cartes tombées (comptage d'atouts/Rois) pour affiner défense et écart.
- Partenaire caché à 5 j. : jouer sans connaître le partenaire tant que le Roi appelé n'est pas tombé.
