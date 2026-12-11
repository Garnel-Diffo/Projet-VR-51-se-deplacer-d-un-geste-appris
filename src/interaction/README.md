# src/interaction : objets, déplacements, geste

Responsable : A pour `deplacement/` et `objets/` (pour `objets/`, changement proposé le 11 décembre,
voir `EQUIPE.md`).

| Fichier | Contenu | Jalon |
|---------|---------|-------|
| `geometrie.hpp` | le repère de la scène, le lacet (positif = vers la gauche), les vecteurs | S2 |
| `deplacement/deplacement.*` | le déplacement continu aux touches : avancer et reculer en continu, tourner par pas de 30 degrés autour de la tête, sans sortir de la pièce (décisions D2 et D5) | S2 |
| `objets/objets.*` | le catalogue et la disposition des objets (lus dans `donnees/piece/`), viser, saisir, déplacer, pivoter, poser (décision D6) | S2 |
| à venir | manette virtuelle, enregistreur de gestes, déplacement par geste appris ; sauvegarde et rechargement de la pièce | S3, S5 |

Le code de reconnaissance (prétraitement, passage avant) est dans `src/geste/`. Le programme qui
assemble tout dans le simulateur est `src/piece/salle.cpp`.

## Pourquoi ces modules ne dépendent pas du kit

Le déplacement et les objets ne connaissent que des nombres (positions, lacets, cotes) : ils se
testent sans le kit du moteur, à chaque `python outils/lancer_les_tests.py --exiger-cpp`
(`tests/cpp/test_deplacement.cpp`, `tests/cpp/test_objets.cpp`). Le programme de la salle fait le
lien avec NKXR (les actions « deplacer », « pivoter », « saisir » et la pose « viser ») et avec
NKRenderer (les modèles et le dessin). Comme `src/piece/cotes.cpp`, ces modules utilisent encore la
bibliothèque standard : à reprendre avec les types du moteur avant la livraison (décision D3).

## Le repère du corps

Le simulateur donne la tête dans l'espace STAGE (origine au sol). Le programme pose cet espace dans
la pièce : c'est le **corps** (une position au sol et un lacet). Se déplacer, c'est déplacer le
corps ; la tête suit. Le rayon de la main (la pose « viser ») passe par le même corps : on vise
donc toujours dans la pièce, où qu'on se soit déplacé.

## Les commandes dans le simulateur

| Commande | Action NKXR | Effet |
|----------|-------------|-------|
| souris | (tête du simulateur) | regarder |
| flèche haut / bas | `deplacer` (MOVE) | avancer / reculer à 1,4 m/s |
| flèche gauche / droite | `deplacer` (MOVE) | tourner de 30 degrés, un pas par appui |
| clic droit tenu | `saisir` (GRAB) | saisir l'objet visé, le déplacer en visant |
| J / L | `pivoter` (MOVE_RIGHT) | faire pivoter l'objet tenu |
| relâcher le clic droit | `saisir` (GRAB) | poser l'objet (ou le voir revenir, s'il était rouge) |

Le clic gauche (SELECT, la gâchette) reste libre : il servira à tracer les gestes (`docs/gestes.md`).
