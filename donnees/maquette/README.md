# La maquette : une salle aux valeurs estimées, en attendant les mesures

**Ce dossier ne contient aucune mesure.** La salle du club n'est pas encore relevée au mètre ruban.
Pour développer et montrer le programme (objets, saisie, pose, déplacement), nous avons écrit une
salle d'informatique vraisemblable, avec des tailles usuelles du commerce. Elle ne remplace pas la
pièce réelle que le cadre demande, et ne compte pas comme une cote. Les mesures iront dans
`donnees/piece/` et `docs/PIECE.md` (décision D8 de `DECISIONS.md`).

## La voir

Depuis le dossier qui contient `Resources/` (les nuanceurs du kit) :

```
salle jouer --depot <racine du dépôt> --piece donnees/maquette
```

Sans `--piece`, le programme lit la pièce mesurée (`donnees/piece/`).

## Plan vu de dessus

1 caractère = 12,5 cm en largeur, 1 ligne = 25 cm en profondeur. `1`, `2`, `3` : tables des postes ;
`B` : bureau de l'animateur ; `E` : écran ; `U` : unité centrale ; `c` : chaise ; `h` : chaise de
l'animateur ; `A` : armoire ; `P` : poubelle ; `F` : fenêtre.

```
      mur avant (z = -6) : = tableau blanc
    +--------------====================--------------+
    |                                                | -6 m
    |                                   hhhh         |
    |                                   hhhh         |
    |33333                          BBBBBBBBBBB      |
    |3EE33                          BBBBBBBBBBB      | -5 m
    F3EE33cccc                                       |
    F3EE33cccc                                       |
    F33333                                      11111|
    F                                           11EE1| -4 m
    F                                       cccc11EE1|
    |                                       cccc11EE1F
    |                                           1UUU1F
    |                                                F -3 m
    |                                           22222F
    F                                       cccc22EE2|
    F                                       cccc22EE2|
    F                                           22222| -2 m
    F                                           22222|
    |                                                |
    |                                                |
    |                                                | -1 m
    |                                                |
    |            PPP                        AAAAAAA  |
    |                                       AAAAAAA  |
    +---       --------------------------------------+  0 m
      mur arriere (z = 0) : l'ouverture est la porte ; on entre ici
```

Le milieu de la salle est laissé libre : c'est là qu'iront les quatre repères de l'étude.

## Les valeurs et d'où elles viennent

| Élément | Longueur x largeur x hauteur (m) | D'où elle vient |
|---------|----------------------------------|-----------------|
| Salle | 6,00 x 6,00 x 3,00 | 6 m sur 6 m : donné par A, à vérifier au ruban ; hauteur : estimation |
| Porte | 0,90 x 2,10 | taille usuelle |
| Trois fenêtres | 1,20 x 1,20, appui à 0,90 | taille usuelle ; positions estimées |
| Tableau blanc | 2,40 x 1,20, bas à 1,10 | taille usuelle |
| Carrelage du sol | carreaux de 0,50 (`carreau` dans `cotes.csv`) | taille usuelle ; repère de distance quand on avance |
| Cadres, montants, poignée (`murs.csv`) | quelques centimètres | habillage, choisi pour la lisibilité |
| Trois tables de poste | 1,20 x 0,60 x 0,75 | taille usuelle |
| Bureau de l'animateur | 1,40 x 0,70 x 0,75 | taille usuelle |
| Trois chaises | 0,45 x 0,48 x 0,85 | taille usuelle |
| Chaise de l'animateur | 0,48 x 0,50 x 0,95 | taille usuelle |
| Trois écrans | 0,55 x 0,18 x 0,43 | taille usuelle d'un écran d'environ 24 pouces avec son pied |
| Unité centrale | 0,20 x 0,45 x 0,43 | taille usuelle d'une tour moyenne |
| Armoire | 0,90 x 0,45 x 1,80 | taille usuelle |
| Poubelle | 0,30 x 0,30 x 0,40 | taille usuelle |

## Passer à la pièce mesurée

Une quinzaine de minutes avec un mètre ruban suffit pour les cotes et les meubles.

1. **La salle** : longueur, largeur, hauteur sous plafond (`donnees/piece/cotes.csv`).
2. **Les murs** (facultatif mais utile pour les dix cotes) : porte et fenêtres, avec leur mur, la
   position de leur milieu, la hauteur du bas, leur largeur et leur hauteur
   (`donnees/piece/murs.csv`, mêmes colonnes qu'ici).
3. **Au moins cinq meubles ou objets** : longueur, largeur, hauteur hors tout et place dans la salle
   (distance à deux murs) (`donnees/piece/objets.csv` et `arrangement.csv`).
4. `python outils/modeler_objets.py` fabrique les modèles, puis `salle jouer` sans `--piece` les
   charge. Le programme refuse une disposition impossible et dit quel objet.
5. Remplir `docs/PIECE.md` avec qui a mesuré et quand, et les photos (dans la release).
6. Reposer les panneaux de texte et la balise sonore (`donnees/piece/panneaux.csv` et `sons.csv`, mêmes
   colonnes qu'ici, voir `src/interface/README.md`) d'après le vrai tableau et les vrais murs, puis
   vérifier leur lisibilité depuis la place de la personne (`outils/mesurer_panneau.py`). Ceux de la
   maquette (`panneaux.csv`, `sons.csv`) sont des positions estimées, comme le reste du dossier.

## Modifier la maquette

Changer les fichiers `.csv`, puis
`python outils/modeler_objets.py --catalogue donnees/maquette/objets.csv --racine .` ; les tests
(`python outils/lancer_les_tests.py`) vérifient que rien ne se traverse et que les modèles sont à
jour.
