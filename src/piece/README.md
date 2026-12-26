# src/piece : la pièce, la tête et les deux yeux

Responsable : A (voir `EQUIPE.md`).

Le programme `salle` met dans le simulateur NKXR la salle aux cotes, ses objets, la tête et les deux
yeux, avec le déplacement et la saisie des objets (`src/interaction/`). Il ne contient aucune
dimension de la pièce : tout est lu dans un dossier du dépôt, `donnees/piece/` (les mesures) par
défaut, ou celui donné par `--piece`. Tant que la salle n'est pas mesurée, on l'essaie avec
`--piece donnees/maquette` (valeurs estimées, décision D8). Un fichier facultatif `murs.csv` ajoute
la porte, les fenêtres et le tableau, posés à plat sur les murs ; une ligne `carreau,0.50` dans
`cotes.csv` dessine les joints du carrelage, un repère de distance quand on avance.

| Fichier | Rôle |
|---------|------|
| `cotes.hpp`, `cotes.cpp` | lit et vérifie `cotes.csv` (refuse une cote absente, nulle ou en double) et `murs.csv`, bâtit le plan de la salle (sol, plafond, quatre murs, éléments muraux). Sans le moteur, testé par `tests/cpp/test_cotes.cpp`. |
| `lecture.hpp` | les petites fonctions de lecture des fichiers de la pièce (rogner, lire un nombre fini, une couleur `#rrggbb`, découper une ligne), partagées par `cotes.cpp`, `src/interface/panneau.cpp` et `src/interface/son.cpp`. |
| `fichier.hpp` | ouvre un fichier dont le chemin contient des caractères non ASCII (le chemin du dépôt de A contient une apostrophe typographique : avant, rien ne s'y lisait). |
| `salle.cpp` | le programme : session NKXR, rendu DirectX 11 des deux yeux, chargement des modèles, les modes ci-dessous. |

## Ce que fait le programme

- **Il refuse de démarrer sur des données fausses** : cote manquante, objet sans modèle, disposition
  impossible (un objet dans un mur, en l'air ou dans un autre), modèle qui s'écarte de plus de 2 cm
  des dimensions mesurées de son objet. Le message dit quel fichier corriger, et la ligne ou l'objet
  en cause.
- **La tête et les deux yeux** viennent du simulateur à chaque image : chaque œil a sa position, son
  orientation et son champ, et il est dessiné dans sa propre cible avec sa propre caméra. L'écart
  interpupillaire se règle (`--ipd`, 0,063 m par défaut). Avec une fenêtre, les deux images sont
  côte à côte.
- **Le mètre virtuel** : un ruban gradué tous les 10 cm au pied du mur du fond (rouge à chaque mètre)
  et un mètre debout de 1 m contre ce mur. Il sert à vérifier les cotes à l'œil sur une capture.
- **Le déplacement** (décision D5) et **la saisie des objets** (décision D6), décrits dans
  `src/interaction/README.md`.

## Les modes

Lancer depuis le dossier qui contient `Resources/` (les nuanceurs du kit), en donnant le dépôt par
`--depot` et, pour la maquette, `--piece donnees/maquette`.

| Mode | Ce qu'il fait |
|------|---------------|
| `salle jouer` | la fenêtre du simulateur. Souris : regarder. Flèche haut et bas : avancer, reculer (1,4 m/s). Flèche gauche et droite : tourner de 30 degrés par appui. Clic droit tenu : saisir l'objet visé et le déplacer ; J et L : le faire pivoter ; relâcher : le poser. Échap : quitter. Le temps d'une trame s'affiche toutes les 120 images. `--trames N --capture image.png` : s'arrête seul et enregistre la dernière image. |
| `salle souris` | la vérification de la décision D1 (la manette virtuelle lira la souris brute pendant que le simulateur la lit) : le programme s'envoie 40 déplacements de souris connus, seulement si sa fenêtre est au premier plan, et compare ce qui est envoyé, ce que l'application reçoit et ce que la tête tourne. Ne pas toucher la souris pendant les quelques secondes de l'essai. |
| `salle capturer image.png` | une image sans fenêtre, œil gauche et œil droit côte à côte. `--depuis X,Z,LACET` place la tête dans la pièce, `--tangage` incline le regard (-20 degrés par défaut). Le journal (sortie d'erreur) donne la caméra de chaque œil, que lit `outils/mesurer_relief.py`. |
| `salle releve fichier.txt` | le temps d'image, sans fenêtre : temps GPU (requêtes de minutage DirectX 11) et temps CPU de chaque trame, à une cadence imposée (`--cadence`, 4 images par seconde par défaut, `--cadence 0` pour enchaîner les images), médiane et 95e centile sur la sortie d'erreur. `--un-oeil` : l'œil gauche seulement ; `--sans-fusion` : la salle fixe boîte par boîte (D13) ; `--echelle N` : la taille de l'image rendue, en millièmes de la taille recommandée. |
| `salle cout fichier.txt` | **le coût de la stéréo** (décision D12) : six conditions mesurées en alternance dans le même processus (deux yeux ou un œil, scène entière ou image vide, salle fixe fusionnée ou boîte par boîte), par blocs de `--bloc` trames (12 par défaut), `--tours` fois (5), l'ordre inversé un tour sur deux. Une ligne par trame dans le fichier ; sur la sortie d'erreur, la médiane et le 95e centile par condition, les rapports (deux yeux contre un œil, fusionnée contre non) et leur régularité tour par tour. Sans fenêtre, `--cadence 0` par défaut conseillé. |
| `salle son journal.txt` | le son placé, sans fenêtre ni haut-parleur : le moteur audio du kit rend le mélange dans un tampon, le programme déplace l'auditeur à 24 endroits autour de la source de `sons.csv` et compare les niveaux gauche et droite mesurés à ceux du modèle de `src/interface/son.hpp` (`--source NOM` choisit la source) ; il relève aussi le retard entre les oreilles et compare devant et derrière. `--hrtf` : avec le filtre de tête synthétique du moteur, tel quel ; `--hrtf-tete` : le même, la tête prise en compte (D15). Voir `src/interface/README.md` et `MESURES.md`. |
| `salle scenario journal.txt` | le déroulé du jalon S2 sans personne : chaque objet est saisi, déplacé et posé par les mêmes fonctions que le jeu (seule la main est pilotée par le programme), puis on avance, recule, tourne et on avance 20 s contre un mur. `--sortie` écrit la disposition finale, `--avant` et `--apres` les captures, `--seuls a,b` ne saisit que les objets cités (les autres restent des obstacles). |

`--sans-objets` donne la salle vide (le programme du jalon S1, sans panneaux). `--sans-panneaux` garde les objets mais retire les panneaux de texte (`panneaux.csv`), `--sans-son` retire le son placé de `jouer` (`sons.csv`). `--sans-fusion` dessine la salle fixe boîte par boîte, comme avant D13 (par défaut les boîtes de même teinte sont fusionnées au chargement : `salle_fixe.hpp`, `boites.hpp`).

**Réglages du moteur pour chercher ce qui coûte du GPU** (D14, aucun n'est actif par défaut ; modes sans fenêtre) : `--qualite 0..5`, `--sans-ombres`, `--sans-effets`, `--forward`, `--ibl N`, `--sans-hdr`, `--sans-reception`, `--echelle N`.

`salle capturer` écrit aussi, pour chaque panneau, sa place dans chaque œil et sa lisibilité (pixels par cellule de la police, portée) : `outils/mesurer_panneau.py` les relit.

## Construire

Le kit du moteur n'est pas dans le dépôt (voir `README.md`). Depuis la racine du dépôt, dans Git Bash :

```
KIT=<dossier du kit R3D> NKXR=<Kernel/Runtime/NKXR/src du moteur> EXT=<en-têtes openxr/ et vulkan/> \
SORTIE=<dossier hors du dépôt>/salle.exe bash outils/construire.sh
```

Le script et ses variables sont décrits dans son en-tête (`outils/construire.sh`). Essayé le
11 décembre sur la machine A, depuis le dossier du dépôt (dont le chemin contient une apostrophe
typographique, sans gêne pour le compilateur) : 32 minutes, parce qu'il recompile aussi les sources
de NKXR, et l'exécutable produit a fait sa capture. Ce premier lancement a pris 12 minutes, alors
qu'une capture prend d'habitude moins d'une minute : la machine était chargée, et un exécutable
neuf est souvent analysé par l'antivirus (cause non vérifiée).

## Vérifications faites

Les chiffres, leur méthode et leur date sont dans `MESURES.md`.

- **Le relief** : `outils/mesurer_relief.py` recalcule, à partir de la caméra de chaque œil, où le
  haut du mètre debout doit tomber dans chaque image, et le mesure. Cette mesure a trouvé un défaut
  de notre première version, corrigé le 11 décembre : les deux yeux étaient dessinés dans un même
  tampon de commandes, rejoué après coup par DirectX 11, si bien que l'œil gauche prenait la caméra
  et les matrices de l'œil droit (plus de relief, et un objet parfois dessiné avec la matrice d'un
  autre). Chaque œil a maintenant son tampon, soumis avant l'œil suivant (`RendLesYeux`).
- **La fusion de la salle fixe** (D13, S4) : `tests/cpp/test_boites.cpp` (rien de perdu, même aire, sens des
  triangles du moteur) et deux captures comparées (7 pixels sur 921 600 diffèrent de plus de 16 niveaux).
  La comparaison a trouvé un défaut de la première version : le moteur dessine comme face avant celle qu'on
  voit dans le sens des aiguilles d'une montre.
- **Le scénario** : les cinq objets saisis, déplacés et posés, le déplacement borné par les murs.
- **La souris brute** (D1) : mode `souris`.
- **La salle estimée d'après photos** (D9) : 140 objets chargés ; scénario sur six d'entre eux, 6 sur 6
  saisis, déplacés et posés (`docs/scenario-releve.txt`) ; une rangée serrée ne laisse pas de place
  libre à un bureau, on déplace les fauteuils.

## Limites

- Sur la machine A (carte graphique intégrée), une image en fenêtre prend de l'ordre de la centaine de
  millisecondes, et le GPU seul 39 ms (images enchaînées) à 78 ms (4 images par seconde imposées) sans
  fenêtre (`MESURES.md`) : loin des 13,9 ms des 72 images par seconde du simulateur. Le confort ne peut pas
  être jugé sur cette machine. S4 : deux yeux coûtent 2,00 fois un œil (D12) ; la fusion de la salle libère
  du CPU mais pas du GPU (D13) ; aucun réglage du moteur n'a fait baisser le GPU, seule la taille de l'image
  le fait, au prix de la lisibilité (D14). La mesure sur la machine de B reste à faire.
- La prédiction de pose active puis inactive (objectif S1) n'est pas encore comparée.
- Le programme n'a tourné qu'avec le simulateur, jamais avec un casque.
