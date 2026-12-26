# src/interface : panneau et son placés

Responsable : B au partage du 6 décembre (voir `EQUIPE.md`). Le code de ce dossier a été écrit par A en
S3, parce qu'il se branche dans le rendu de `src/piece/salle.cpp`, le programme de A ; A propose d'en
prendre la responsabilité, et B doit le confirmer ou le refuser dans `EQUIPE.md`.

Objectif S3 : **un panneau lisible dans l'espace** et **un son placé dans la pièce**. Ils se décrivent
dans deux fichiers du dossier de la pièce (comme `murs.csv` et `objets.csv`), jamais dans le code :

| Fichier de la pièce | Ce qu'il décrit |
|---------------------|-----------------|
| `panneaux.csv` | un panneau de texte par ligne : `nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,encre,texte` |
| `sons.csv` | une source de son par ligne : `nom,x_m,y_m,z_m,frequence_hz,volume,distance_min_m,distance_max_m,rythme_hz` |

Les deux existent pour `donnees/maquette/` et `donnees/releve_photos/` ; la pièce mesurée
(`donnees/piece/`) n'existe pas encore, ses positions seront à écrire quand on aura le ruban.
**Toutes les positions écrites aujourd'hui sont des estimations**, comme le reste de ces deux dossiers.

| Fichier | Rôle |
|---------|------|
| `police.hpp`, `police.cpp` | notre police de 5 x 7 cellules (A à Z, 0 à 9, ponctuation, flèches, lettres accentuées du français, œ), le décodage UTF-8 et la mise en capitales. Sans le moteur. |
| `panneau.hpp`, `panneau.cpp` | lit `panneaux.csv`, met le texte en page (retour à la ligne, centrage, grille de cellules), regroupe les cellules allumées en rectangles, vérifie que le panneau ne traverse ni un objet ni un élément mural, calcule la lisibilité (pixels par cellule, portée). Sans le moteur. |
| `son.hpp`, `son.cpp` | lit `sons.csv` et calcule ce qu'on devrait entendre : azimut, gain selon la distance, panoramique, niveaux gauche et droite. Sans le moteur. |
| `panneau_moteur.hpp`, `panneau_moteur.cpp` | fait un maillage par panneau (un carré par rectangle de cellules) et le dessine devant une planche. Avec le kit. |
| `son_moteur.hpp`, `son_moteur.cpp` | joue les sources avec le moteur audio du kit, place l'auditeur à la tête, et sait rendre le mélange dans un tampon pour le mesurer. Avec le kit. |

Les parties « sans le moteur » se testent seules : `tests/cpp/test_panneau.cpp` (98 contrôles),
`tests/cpp/test_son.cpp` (46 contrôles), lancés par `python outils/lancer_les_tests.py --exiger-cpp`.
`outils/mesurer_panneau.py` (12 tests dans `tests/test_mesurer_panneau.py`) relit le texte d'un panneau
dans une capture.

## Le panneau

**Pourquoi notre police et pas le texte du moteur** (décision D10) : le texte est fait de petits carrés
dessinés dans la scène, à une taille en mètres. Le panneau est donc un objet de la pièce à l'échelle 1,
et le nombre de pixels qu'occupe une lettre se calcule (caméra, focale, distance) et se mesure sur une
capture. Une police rasterisée en texture aurait un flou et un filtrage qu'on ne contrôle pas.

**Le panneau est lu de face par une personne dont le regard a le lacet `lacet_deg`** : lacet 0 pour le
mur du fond, -90 pour le mur de droite, +90 pour celui de gauche. Le programme refuse, avec la ligne
du fichier : un caractère que la police ne sait pas faire, un mot plus long qu'une ligne, un panneau
qui sort de la pièce, un panneau tourné vers un mur (moins de 30 cm de pièce devant lui), un nom en
double, un panneau qui traverse un objet ou un élément mural (le tableau et son cadre sortent du mur
de 2 à 5,5 cm selon leur rang dans `murs.csv` ; cette dernière vérification vient d'un défaut trouvé
sur capture : un panneau posé à 5 cm du mur sur le tableau de la salle estimée était à moitié caché).

**Lisibilité.** Critère retenu : **au moins 1,5 pixel par cellule de la police**, soit une capitale de
10,5 pixels de haut dans l'image d'un œil (640 pixels de large). Le journal de `salle capturer` donne,
pour chaque panneau, sa profondeur, les pixels par cellule, la portée (distance au-delà de laquelle on
passe sous le critère) et la hauteur de lettre minimale à cette profondeur.

Étalonnage mesuré le 18 décembre (`docs/releves/etalonnage_panneaux.txt`, cinq panneaux portant le
même texte, lettres de 7 à 18 cm, vus de trois distances ; la liste des panneaux est dans
`docs/releves/etalonnage_panneaux.csv`) : le centre de chaque cellule est relu à la bonne valeur
(allumée ou éteinte) dans **100 % des cas dès 1,0 pixel par cellule**, 97 % à 0,9 pixel, 90 % à 0,8,
86 % à 0,74. Recadrages agrandis dans `docs/images/etalonnage_*.png` : à 1,5 et à 1,0 pixel on lit
ABCDE FGHIJ KLMNO, à 0,9 les lettres se brouillent, à 0,74 elles sont illisibles. **Ce que ça vaut et
ne vaut pas** : c'est la lecture d'un programme et la mienne sur des images agrandies, pas celle d'une
personne dans un casque (optique, flou, 72 images par seconde, mouvements de tête). Le critère de
1,5 pixel garde une marge de 50 % sur ce seuil mesuré. Une personne qui lit le panneau reste à faire
(étude, S5).

**Positions vérifiées** (`docs/releves/panneaux_lisibilite.txt`) : le cadre du texte prévu par le calcul
et celui mesuré sur la capture sont à moins de 0,6 pixel l'un de l'autre pour un panneau vu de face
(panneau « etat » à 9,3, 6 et 5 m), à 4 pixels au plus pour un panneau vu de biais (panneau « commandes »
vu depuis le milieu de la salle, cause non cherchée). Orientation : toutes les cellules sont à la bonne
place, donc rien n'est inversé.

**Refaire la mesure** (depuis le dossier des nuanceurs, avec le kit) :

```
salle capturer image.png --depot <dépôt> --piece donnees/releve_photos --depuis 3.65,-3.9,0 2> journal.txt
python outils/mesurer_panneau.py image.png journal.txt [--panneau etat --recadrage recadrage.png --zoom 4]
```

L'étalonnage se refait dans une copie de `donnees/releve_photos/` hors du dépôt, où
`panneaux.csv` est remplacé par `docs/releves/etalonnage_panneaux.csv` et `sons.csv` retiré ; trois
captures depuis `3.65,-0.35,0`, `3.65,-3.0,0` et `3.65,-6.0,0`.

Deux panneaux dans chaque pièce :
- **`etat`**, sur le tableau du mur du fond, en grosses lettres (18 à 20 cm) : dit que les valeurs sont
  estimées. Lisible depuis l'entrée : 1,58 pixel par cellule à 9,3 m dans la salle estimée (portée
  9,8 m), 2,5 pixels à 5,4 m dans la maquette. Un premier essai en lettres de 17 cm n'en faisait que
  1,34 depuis l'entrée, sous notre critère : `test_panneau.cpp` vérifie maintenant, sur les vrais
  fichiers des deux pièces, que chaque panneau fait au moins 1,5 pixel par cellule depuis l'entrée.
- **`commandes`**, sur le mur de droite, en lettres de 9 à 12 cm : les touches de cette version du
  programme. Lisible à 3 m (2,5 à 2,7 pixels par cellule). Il n'est pas dans l'allée : un premier
  essai, un panneau flottant dans l'allée, cachait le tableau et se traversait en marchant.

## Le son placé

Une source (`balise`, un ton de 440 Hz qui pulse deux fois par seconde) est posée sur le tableau. Le
moteur audio du kit la joue en trois dimensions : l'auditeur est à la position et dans l'orientation
de la tête, mises à jour à chaque image de `salle jouer`.

**Le modèle** (`son.hpp`) : niveau 1 jusqu'à la distance minimale, puis minimale / distance, silence
au-delà de la distance maximale ; panoramique = azimut / 90 degrés (borné) ; niveaux gauche et droite à
puissance constante.

**La mesure** (`salle son journal.txt`, sans fenêtre ni haut-parleur : le moteur rend le mélange dans
un tampon). Elle place l'auditeur à 24 endroits autour de la source (distances de 0,5 à 13 m, regards
de -150 à +150 degrés) et compare ce qu'elle mesure au modèle. Résultats du 18 décembre
(`docs/releves/son_maquette.txt`, `docs/releves/son_releve_photos.txt`) :
- le côté est juste dans 14 positions sur 14 (celles où il est défini) ; le niveau ne remonte jamais
  quand on s'éloigne ; le silence tombe bien au-delà de la distance maximale ; la pulsation est là
  (niveau de 0,006 à 0,41 par fenêtre de 50 ms) ; deux mesures identiques s'accordent à 0,2 % près ;
- **le moteur n'est pas exactement le modèle** : à 1 m et en deçà il est 8 % plus bas, de 2 à 8 m il
  est 0 à 3 % plus haut, sur les côtés 3 % plus bas ; l'écart d'angle gauche / droite est de 0,9 degré
  au plus.

## Le filtre de tête (HRTF), essayé en S4 (décision D15)

Trois réglages, mesurés par `salle son` (maintenant aussi le retard entre les oreilles) :
- sans filtre (défaut) : côté juste 14 sur 14 ;
- `--hrtf` : le filtre synthétique du moteur tel quel (`SonPlace::Ouvrir(..., FiltreDeTete::Moteur)`).
  **Défaut du moteur** : l'azimut du filtre est celui du monde, sans l'orientation de l'auditeur
  (`NkAudioEngineCore.cpp`, `atan2(dx, -dz)`) ; quand on tourne la tête sur place, le son ne bouge pas :
  côté juste 6 sur 14 ;
- `--hrtf-tete` (`FiltreDeTete::Tete`) : l'auditeur du moteur reste à l'origine, tourné vers -z, et chaque
  source est placée dans le repère de la tête par `DansLeRepereDeLaTete` (`son.hpp`, testé) : côté juste
  14 sur 14, retard de 39 à 40 échantillons (0,83 ms) à 90 degrés, oreille opposée à environ -7 dB au
  lieu du silence.

Aucun des deux filtres ne distingue devant et derrière (une tête sphérique sans pavillon n'en fait pas),
et personne n'a écouté : le défaut reste le réglage sans filtre. Chiffres : `MESURES.md`.

## Limites

- **Le moteur ne distingue pas devant et derrière** : une source derrière soi sonne comme à 90 degrés
  de côté, avec ou sans le filtre de tête synthétique (D15) ; un jeu de filtres mesuré (`.nkhrtf`) serait à
  essayer.
- **Le son dans `salle jouer`** passe par le pilote audio du système. Vérifié le 18 décembre : le
  programme (40 images, `--trames 40`) ouvre le pilote WASAPI à 48 000 Hz, trouve les deux panneaux et la
  source, dessine et sort sans erreur. Personne n'a écouté la sortie : la vérification du son est
  celle du rendu en tampon, qui passe par le même moteur.
- Les panneaux sont statiques, sauf `reconnaissance` (S4) dont le texte est fait pour être réécrit par
  `ml/evaluation.py` : il dit « PAS ENCORE MESURÉE » tant qu'il n'y a pas de données réelles. Pas encore de
  légende des gestes. Le texte est en capitales seulement, sans minuscules ; le signe `%` est dans la police
  depuis S4.
- Les positions des panneaux et de la balise sont des estimations d'après des photos ou des valeurs de
  maquette, pas des mesures de la salle.
- Coût de dessin des deux panneaux dans la salle estimée : pas mesurable, noyé dans l'écart entre
  deux passages (`MESURES.md`).
