# La salle estimée d'après des photos

**Ce dossier ne contient aucune mesure au mètre ruban.** Les valeurs sont **estimées à partir de
photos de la salle** du club d'informatique, avec pour échelle le carrelage (carreaux d'environ
30 cm, recoupés par la hauteur des bureaux, la taille des écrans et la porte). La disposition (deux
rangées de quatre places de chaque côté, face à face, et des postes le long des murs) est celle que
l'équipe connaît de la salle. Les vraies cotes iront dans `donnees/piece/` (décisions D8 et D9 de
`DECISIONS.md`).

![Plan estimé](../../docs/images/plan_releve_photos.png)

## La voir

Depuis le dossier qui contient `Resources/` (les nuanceurs du kit) :

```
salle jouer --depot <racine du dépôt> --piece donnees/releve_photos --depuis 3.65,-0.35,0
```

| Depuis la porte | Depuis le fond, vers la porte |
|---|---|
| ![](../../docs/images/releve_vue_depuis_la_porte.png) | ![](../../docs/images/releve_vue_depuis_le_fond.png) |

(Chaque image montre l'œil gauche et l'œil droit côte à côte.)

## Les valeurs, et ce qu'elles valent

Repère : « du mur de la porte » se compte vers le fond ; « du mur des fenêtres » se compte depuis le
mur qui est à gauche quand on entre.

| Élément | Valeur (m) | Incertitude | D'où elle vient |
|---------|------------|-------------|-----------------|
| Longueur | 10,0 | ± 1,5 | **Déduite, la moins sûre.** Les photos montrent au moins 6,4 m ; 10 m suppose que la seconde rangée est au-delà du point de vue le plus éloigné. |
| Largeur | 7,30 | ± 0,5 | 2,35 m entre une rangée et chaque mur latéral (deux photos, une de chaque côté) + 4 bureaux de 0,65 m. |
| Hauteur sous plafond | 3,03 | ± 0,08 | ajustement sur les photos |
| Carreaux | 0,30 | ± 0,01 | posés en quinconce en réalité ; le programme les dessine alignés |
| Porte, cadre avec imposte | 1,02 x 2,76, à 0,84 du mur des fenêtres | ± 0,10 | photos |
| Battant de la porte | 0,93 x 2,09 | ± 0,07 | photos |
| Pilier d'angle (porte, fenêtres) | 0,30 x 0,19 | ± 0,05 | photos |
| Trumeau et pilastre face à face | à 2,2 - 2,6 du mur de la porte | ± 0,3 | deux photos différentes, qui s'accordent |
| Fenêtre F1 | 1,25 à 2,20 du mur de la porte | ± 0,25 | photos ; appui caché |
| Fenêtre F2 | à partir de 2,59 ; appui 0,99 | ± 0,20 | photos ; sa fin est hors champ |
| Plateau des bureaux | 0,76 | ± 0,03 | photos |
| Bureau | 0,65 x 0,65 | ± 0,05 | largeur et espacement des écrans |
| Écran, du plateau au haut | 0,47 | ± 0,03 | photos |
| Rangée 1 | 2,2 à 3,5 du mur de la porte | ± 0,4 | photos |
| Rangée 2 | 6,5 à 7,8 du mur de la porte | ± 1,5 | **déduite** |

## Ce qui reste à confirmer sur place

- la longueur (compter les carreaux le long du mur des fenêtres : longueur = nombre x 0,30 m) ;
- le nombre de postes le long de chaque mur, et au fond ;
- le tableau blanc, le bureau de l'animateur, le climatiseur sur pied, la troisième fenêtre et le
  climatiseur du mur de la porte, qui ne viennent d'aucune mesure ;
- **les panneaux et la balise sonore** (S3) : `panneaux.csv` et `sons.csv`. Le panneau `etat` est à 8 cm du
  tableau blanc (estimé), le panneau `commandes` sur le mur de droite après le pilastre (estimé aussi),
  la balise sur le tableau. Aucune de ces positions n'est une mesure ; elles suivent le tableau et le
  mur quand on les corrige (le programme refuse un panneau qui traverse un objet ou un élément mural).

## Passer au mètre ruban

Recopier les cotes mesurées dans `donnees/piece/cotes.csv`, puis les éléments des murs, les objets et
leur disposition, avec les mêmes colonnes qu'ici ; relancer
`python outils/modeler_objets.py` pour les modèles. Reposer ensuite les panneaux et la balise
(`panneaux.csv` et `sons.csv`, colonnes décrites dans `src/interface/README.md`) contre le vrai tableau
et le vrai mur, puis vérifier leur lisibilité depuis l'endroit où se tient la personne
(`outils/mesurer_panneau.py`).
