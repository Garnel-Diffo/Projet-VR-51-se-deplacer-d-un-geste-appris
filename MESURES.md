# Mesures

Chaque chiffre du projet est ici avec **sa machine, sa méthode et sa date**. Un chiffre qui n'est pas
dans ce fichier n'est pas un résultat du projet. Les cases vides sont des mesures pas encore faites.

## Machines de l'équipe

| Nom | Membre | Processeur | Mémoire | Carte graphique | Système | Note |
|-----|--------|------------|---------|-----------------|---------|------|
| A | A (lead) | Intel Core i5-5300U, 2 cœurs / 4 threads | 8 Go | Intel HD 5500 (intégrée) | Windows 10 (19045) | machine lente : toute mesure est donnée avec ce contexte |
| B|  B(binôme) | Intel Core i7-3540M à 3,0 GHz (2 cœurs physiques, 4 threads) | 8 Go de RAM|Intel(R) HD graphics 4000  |Windows 10 Professionnel 64 bits (build 19045) | machine qui derange tres souvent|

## Prétraitement des traces (S1)

| Mesure | Valeur | Machine | Méthode | Date |
|--------|--------|---------|---------|------|
| Écart maximal entre le vecteur de 96 valeurs calculé par le C++ et celui du Python, sur une trace synthétique | 3,33e-16 (tolérance exigée : 1e-9) | A | `python outils/lancer_les_tests.py --exiger-cpp` ; C++ compilé par `zig c++` 0.16.0 (clang) en C++17, Python 3.12.10 ; le test affiche « ecart maximal au vecteur de reference » | 2026-12-06 |
| Nombre de tests de parité et de contrôle | 20 tests Python, 26 contrôles C++, 0 échec | A | même commande | 2026-12-06 |

**Portée.** Cette parité est mesurée sur **une trace synthétique** (fabriquée, étiquetée comme telle
dans `tests/fixtures/README.md`), pas sur des gestes de personnes : aucun enregistrement réel
n'existe encore. Elle prouve que les deux codes calculent la même chose, pas que le réseau reconnaît
quoi que ce soit.

## Temps d'image (S1, à faire par chaque membre sur sa machine)

Le cadre demande le temps d'image mesuré **par chaque membre sur sa propre machine**. Remplir une
ligne par membre, avec la commande exacte employée (voir `src/piece/README.md` pour l'outil de
mesure quand il existe). Ne pas recopier le chiffre de l'autre machine.

| Membre | Machine | Scène mesurée | Temps d'image médian (ms) | Percentile 95 (ms) | Nombre de trames | Méthode | Date |
|--------|---------|---------------|---------------------------|--------------------|------------------|---------|------|
| A | A | maquette sans objets : murs, porte, fenêtres, tableau, carrelage, mètre virtuel (passage 1) | 48,2 | 49,6 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 8,0, p95 14,6 ; `docs/releves/releve_vide_1.txt` | 2026-12-13 |
| A | A | maquette sans objets : murs, porte, fenêtres, tableau, carrelage, mètre virtuel (passage 2) | 28,4 | 36,6 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 15,3, p95 160,7 ; `docs/releves/releve_vide_2.txt` | 2026-12-13 |
| A | A | maquette avec ses 14 objets (passage 1) | 51,3 | 54,4 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 7,2, p95 17,4 ; `docs/releves/releve_objets_1.txt` | 2026-12-13 |
| A | A | maquette avec ses 14 objets (passage 2) | 29,5 | 37,5 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 8,4, p95 17,0 ; `docs/releves/releve_objets_2.txt` | 2026-12-13 |
| A | A | salle estimée d'après photos, sans objets : murs, porte, fenêtres, carrelage (66 éléments muraux) | 57,4 | 59,1 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 8,5, p95 17,9 ; `docs/releves/releve_photos_vide.txt` | 2026-12-13 |
| A | A | salle estimée avec ses 140 objets (passage 1) | 78,5 | 81,0 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 14,6, p95 29,8 ; `docs/releves/releve_photos_pleine_1.txt` | 2026-12-13 |
| A | A | salle estimée avec ses 140 objets (passage 2) | 78,7 | 81,9 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 12,7, p95 32,5 ; `docs/releves/releve_photos_pleine_2.txt` | 2026-12-13 |
| A | A | salle estimée, 140 objets, **sans** les deux panneaux de texte (passage 1) | 70,7 | 84,0 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 14,7, p95 34,2 ; `docs/releves/releve_photos_sans_panneaux_1.txt` | 2026-12-18 |
| A | A | salle estimée, 140 objets, **avec** les deux panneaux de texte (passage 1) | 79,3 | 85,2 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 15,5, p95 27,7 ; `docs/releves/releve_photos_avec_panneaux_1.txt` | 2026-12-18 |
| A | A | salle estimée, 140 objets, **sans** les deux panneaux (passage 2) | 72,4 | 80,5 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 12,0, p95 31,0 ; `docs/releves/releve_photos_sans_panneaux_2.txt` | 2026-12-18 |
| A | A | salle estimée, 140 objets, **avec** les deux panneaux (passage 2) | 69,2 | 81,2 | 60 | GPU (requêtes de minutage DirectX 11) ; CPU : 13,2, p95 27,8 ; `docs/releves/releve_photos_avec_panneaux_2.txt` | 2026-12-18 |
| B | B | salle estimée avec ses 140 objets et les deux panneaux | non mesuré | non mesuré | 0 | Kit R3D 1.1.0 (`Kits/R3D/R3D.jenga`) absent sur la machine B : construction Jenga et `salle releve` non exécutés | 2026-12-20 |

**Commande (A).** `salle releve fichier.txt --depot <dépôt> --piece donnees/maquette` (avec
`--sans-objets` pour les lignes sans objets), depuis le dossier des nuanceurs : sans fenêtre, 640 x 720
par œil, 4 images par seconde imposées, 8 images d'échauffement puis 60 relevées.

**Ce qu'on peut en dire.** La même scène donne 48,2 puis 28,4 ms de GPU sans objets, 51,3 puis
29,5 ms avec : un facteur 1,7 entre deux passages à quelques minutes d'écart. La cause n'est pas
vérifiée (supposée : la fréquence de la carte intégrée, à cadence imposée aussi basse). Seul l'ordre de
grandeur est solide : 30 à 50 ms de GPU par image, loin des 13,9 ms qu'il faudrait pour 72 images par
seconde. Les 14 objets ajoutent 1 à 3 ms, moins que l'écart entre deux passages. Ces temps portent sur
la maquette, pas sur la salle réelle.

**Salle estimée d'après photos.** Même commande avec `--piece donnees/releve_photos`. Les deux
passages de la salle pleine s'accordent à 0,2 ms près. Les 140 objets ajoutent environ 21 ms de GPU à
la salle vide (un seul passage pour elle). 78,5 ms, c'est 5,6 fois les 13,9 ms d'une image à 72 Hz :
c'est le point de départ de l'optimisation de S4.

**Les deux panneaux de texte (S3).** Quatre passages alternés, sans puis avec les panneaux
(`--sans-panneaux`), dans la même salle : 70,7 puis 79,3 ms, et 72,4 puis 69,2 ms. Les panneaux
ajoutent 8,6 ms dans le premier couple et en **retirent** 3,2 dans le second : **leur coût ne se
distingue pas de l'écart entre deux passages** (de l'ordre de 5 à 10 ms). On ne peut donc pas dire
qu'il est nul, seulement qu'il est trop petit pour cette mesure. Le panneau de commandes compte 454
rectangles ; le programme dessine aussi les 140 objets. On note aussi que la même salle, mesurée le
13 décembre à 78,5 ms, donne 70,7 ms le 18 : les passages ne sont pas comparables d'un jour à l'autre.

## Prédiction de pose active et inactive (S1)

| Membre | Machine | Prédiction | Erreur ou retard mesuré | Méthode | Date |
|--------|---------|------------|--------------------------|---------|------|
| | | active | | | |
| | | inactive | | | |

## Pièce (S1)

| Mesure | Valeur | Méthode | Date |
|--------|--------|---------|------|
| Écart maximal entre les cotes de `docs/PIECE.md` et la scène (limite : 2 cm) | | test sur les cotes | |

## Les deux yeux : le relief (S1, vérifié en S2)

Méthode : `salle capturer image.png --depuis 5.6,-0.4,45 2> journal.txt` (640 x 720 par œil, écart
interpupillaire 0,063 m, regard incliné de 20 degrés vers le bas), puis
`python outils/mesurer_relief.py image.png journal.txt --depot <dépôt>`. Le script recalcule, à partir
de la caméra de chaque œil écrite dans le journal, où le haut rouge du mètre debout (x = largeur / 2,
y = 0,95 m, 2 cm du mur du fond) doit tomber dans chaque image, et mesure le centre de ses pixels
rouges. La disparité est x gauche - x droite. Salle d'essai de 6 x 6 m (la hauteur 2,80 m y est une
valeur de test, pas une mesure) ; le repère est au fond, à environ 6,2 m des yeux.

| Version du programme | Œil gauche : prévu / mesuré (px) | Œil droit : prévu / mesuré (px) | Disparité prévue | Disparité mesurée | Machine | Date |
|----------------------|----------------------------------|---------------------------------|------------------|-------------------|---------|------|
| première version (un tampon de commandes pour les deux yeux) | 514,35 / 508,68 | 508,63 / 508,68 | 5,73 px | **0,00 px** | A | 2026-12-11 |
| corrigée (un tampon par œil, soumis avant l'œil suivant) | 514,35 / 514,38 | 508,63 / 508,68 | 5,73 px | **5,70 px** | A | 2026-12-11 |

**Ce que ça montre.** Dans la première version, l'œil gauche tombait exactement là où tombait l'œil
droit : il était dessiné avec la caméra de l'œil droit, donc sans relief. La cause : sous DirectX 11,
le tampon de commandes du moteur est rejoué seulement à la soumission, alors que la caméra et les
matrices des objets sont écrites tout de suite, aux mêmes endroits pour les deux yeux. Le défaut se
voyait aussi sur l'armoire, dessinée dans l'œil gauche avec la matrice d'un autre objet quand l'ordre
de tri des deux yeux différait. Après correction, chaque œil tombe à 0,12 px au plus de sa prévision.
Ce n'est qu'un repère, à une seule distance : la disparité à d'autres distances n'est pas mesurée.

## La souris brute avec le simulateur (décision D1, S2)

Méthode : `salle souris` (fenêtre 960 x 540 au premier plan, personne ne touche la souris). Le
programme s'envoie 40 déplacements relatifs de (6, 2) comptes par `SendInput`, un par image, et lit
les déplacements bruts (`NkMouseRawEvent`) comme le fera la manette virtuelle.

| Mesure | Valeur | Machine | Date |
|--------|--------|---------|------|
| Envoyé | 240 et 80 comptes, en 40 déplacements | A | 2026-12-11 |
| Reçu par l'application | 240 et 80 comptes, en 40 événements | A | 2026-12-11 |
| Rotation de la tête du simulateur | lacet -34,377 degrés, tangage -11,459 degrés | A | 2026-12-11 |
| Rotation attendue (0,0025 rad par compte, la sensibilité écrite dans `NkXrSimulatorBackend.cpp`) | lacet -34,377 degrés, tangage -11,459 degrés | A | 2026-12-11 |

**Ce que ça montre.** L'application et le simulateur reçoivent chacun tous les déplacements : la
manette virtuelle de D1 est possible. La tête tourne aussi pendant le tracé ; c'est noté dans D1,
à traiter en S3. Les déplacements sont envoyés par le programme, pas par une main : la vitesse et
l'accélération d'un vrai geste ne sont pas testées ici.

## Le panneau lisible (décision D10, S3)

Méthode : `salle capturer image.png --depot <dépôt> --piece <pièce> --depuis X,Z,LACET 2> journal.txt`
(640 x 720 par œil, champ horizontal de l'œil lu dans le journal, focale 514 pixels), puis
`python outils/mesurer_panneau.py image.png journal.txt`. Le script recalcule, avec la caméra de chaque
œil, où tombe le centre de chaque cellule de la police et lit la luminance de l'image à cet endroit
(seuil 128) : il dit combien de cellules sont à la valeur prévue, et où tombe le cadre du texte.

**Étalonnage du critère de lisibilité.** Cinq panneaux portant le même texte (« ABCDE / FGHIJ / KLMNO »),
lettres de 7, 9, 11, 14 et 18 cm, au fond de la salle estimée, vus de trois distances
(`docs/releves/etalonnage_panneaux.csv` et `.txt`) :

| Pixels par cellule (largeur x hauteur) | Cellules relues à la bonne valeur | Panneau, distance |
|----------------------------------------|-----------------------------------|-------------------|
| 0,58 x 0,62 | 76,0 % | lettre 7 cm, 9,6 m |
| 0,74 x 0,80 | 85,7 % | lettre 9 cm, 9,6 m |
| 0,80 x 0,87 | 90,3 % | lettre 7 cm, 6,9 m |
| 0,91 x 0,98 | 97,2 % | lettre 11 cm, 9,6 m |
| 1,03 x 1,12 | 100,0 % | lettre 9 cm, 6,9 m |
| 1,16 x 1,25 et au-delà (neuf autres mesures) | 100,0 % | |

Machine A, 2026-12-18. Recadrages agrandis : `docs/images/etalonnage_*_pixel_par_cellule.png`. **Ce que
ça dit** : dans notre rendu, le texte se relit entièrement à partir de 1,0 pixel par cellule ; sous 0,9
il se défait. Le critère de 1,5 pixel garde de la marge. **Ce que ça ne dit pas** : la lecture par une
personne dans un casque, plus floue que cette image.

**Les panneaux des deux pièces** (`docs/releves/panneaux_lisibilite.txt`, machine A, 2026-12-18) :

| Pièce | Panneau | Depuis | Pixels par cellule | Cellules relues | Cadre du texte, prévu contre mesuré |
|-------|---------|--------|--------------------|-----------------|-------------------------------------|
| salle estimée | `etat` | l'entrée (position de départ), 9,3 m | 1,58 x 1,58 | 100,0 % | à 0,4 px au plus |
| salle estimée | `etat` | 6,0 m | 2,65 x 2,86 | 100,0 % | à 0,4 px au plus |
| salle estimée | `commandes` (mur de droite, vu de biais) | 3,3 m | 2,71 x 2,97 | 100,0 % | à 3,9 px au plus |
| maquette | `etat` | 5,1 m | 2,81 x 3,00 | 100,0 % | à 0,3 px au plus |
| maquette | `commandes` (mur de droite, vu de biais) | 2,9 m | 2,51 x 2,77 | 100,0 % | à 3,4 px au plus |

Ces mesures ont aussi servi à trouver deux défauts, corrigés avant la version commitée : un panneau de
commandes flottant dans l'allée cachait le panneau du fond (relu à 66 % seulement depuis l'entrée) ;
un panneau posé à 5 cm du tableau était caché derrière lui (relu à 18 % : on voyait le blanc du
tableau à la place du fond sombre). L'écart de 3
à 4 pixels du cadre d'un panneau vu de biais n'est pas expliqué (le cadre mesuré est celui de pixels
allumés, le prévu celui d'un rectangle projeté) ; les cellules, elles, sont à la bonne place.

## Le son placé (décision D11, S3)

Méthode : `salle son journal.txt --depot <dépôt> --piece <pièce>` (sans fenêtre : pilote audio `Null`,
48 000 Hz, rendu hors ligne dans un tampon, une seconde d'échauffement avant chaque mesure). La source
`balise` (440 Hz, pulsation 2 Hz, volume 0,8, distances 1 et 12 m) ; l'auditeur est placé à 24
endroits ; le niveau est la moyenne quadratique de l'échantillon, à gauche et à droite.
Machine A, 2026-12-18, `docs/releves/son_maquette.txt` et `son_releve_photos.txt`.

| Mesure | Maquette | Salle estimée |
|--------|----------|---------------|
| Côté juste (positions où le côté est défini) | 14 sur 14 | 14 sur 14 |
| Le niveau ne remonte jamais quand on s'éloigne | oui | oui |
| Silence au-delà de la distance maximale | 2 sur 2 | 1 sur 1 |
| Pulsation (fenêtres de 50 ms) | de 0,0058 à 0,407 | de 0,0057 à 0,404 |
| Deux mesures identiques (répétabilité) | 0,16 % | 0,01 % |
| Pire écart de niveau au modèle | 8,2 % | 8,2 % |
| Pire écart d'angle gauche / droite | 0,9 degré | 0,9 degré |

**Où est l'écart au modèle.** À 1 m et en deçà : moteur 8 % plus bas que le modèle. De 2 à 8 m : 0 à
3 % plus haut. Sur les côtés (regard à 90 degrés et au-delà) : 3 % plus bas. L'écart d'angle ne
dépasse pas 0,9 degré. **Limite constatée** : devant et derrière ne se distinguent pas (une source
exactement derrière donne un côté numériquement indéterminé, nous n'avons mesuré que ±135 et ±150
degrés, qui sonnent comme 90). Le son réel dans `salle jouer` n'a pas été écouté.

## Le coût de la stéréo (décision D12, S4)

Méthode : `salle cout fichier.txt --depot <dépôt> --piece donnees/releve_photos --cadence 0` (sans fenêtre,
640 x 720 par œil, les images s'enchaînent sans attente). Le programme mesure **six conditions dans le
même processus**, par blocs de 12 trames après 3 d'échauffement, 5 tours, l'ordre des conditions inversé un
tour sur deux : `stereo` (deux yeux, salle dessinée boîte par boîte, comme avant), `mono` (l'œil gauche
seulement), `stereo-vide` et `mono-vide` (aucun objet soumis : le coût fixe d'une image), `stereo-fusion` et
`mono-fusion` (la salle fixe fusionnée, décision D13). Le temps GPU vient des requêtes de minutage de
DirectX 11, comme pour les autres lignes de ce fichier. Machine A, 2026-12-26.
Fichiers : `docs/releves/s4/cout_*.txt` (une ligne par trame) et `*_resume.txt` (le résumé du programme).

| Salle, passage | Deux yeux (ms) | Un œil (ms) | Rapport (plage sur les tours) | Image vide, deux yeux / un œil (ms) | Rapport |
|----------------|----------------|-------------|-------------------------------|-------------------------------------|---------|
| Estimée, passage 1 | 39,291 | 19,616 | 2,00 (1,97 à 2,05) | 2,486 / 1,214 | 2,05 |
| Estimée, passage 2 | 45,350 | 22,892 | 1,98 (1,96 à 2,13) | 2,847 / 1,394 | 2,04 |
| Estimée, passage 3 | 40,691 | 19,980 | 2,04 (2,01 à 2,09) | 2,536 / 1,242 | 2,04 |
| Maquette | 26,835 | 13,431 | 2,00 (1,96 à 2,88) | 2,511 / 1,221 | 2,06 |

(Médianes de 60 trames par condition, GPU, salle dessinée boîte par boîte ; les trois passages de la salle
estimée sont à quelques minutes d'écart.)

**Ce que ça dit.** (1) **Deux yeux coûtent deux fois un œil**, à 2 ou 4 % près, dans les quatre séries, sur
la salle estimée comme sur la maquette : aucune part du travail n'est partagée entre les deux yeux dans ce
moteur (chaque œil a sa cible, son tampon de commandes et son passage). (2) Le coût fixe d'une image vide
est petit (2,5 ms pour deux yeux) ; le dessin de la scène est la quasi-totalité du temps : 15,8 fois
l'image vide, soit **94 % des 39,3 ms**. (3) Sur la salle estimée, la scène sans ses 140 objets coûte 28,1
ms au lieu de 39,6 : les objets en prennent 29 % (`essai_sans_objets`, un seul essai).

**Ce que ça ne dit pas.** (1) Les 39,3 ms ne sont **pas** les 77,6 ms du relevé à 4 images par seconde
imposées (`MESURES.md`, section « Temps d'image ») : à cette cadence la carte graphique se repose entre deux
images et travaille plus lentement ; ici elle est occupée en permanence. Les deux sont vrais pour leur
protocole ; celui de `cout` est le plus proche d'un casque qui demande 72 images par seconde. (2) Le passage
2 est 15 % plus lent que le passage 1 (45,4 contre 39,3 ms) : l'alternance dans le processus protège le
**rapport** entre conditions (2,00 et 1,98), pas le temps absolu d'un processus à l'autre, qui change avec
l'état de la carte (échauffement, autre programme). Donner un temps absolu = donner une plage : 39 à 45 ms.
(3) 13,9 ms sont nécessaires pour 72 images par seconde ; nous en sommes à **2,8 à 3,3 fois** ce budget sur
cette machine. (4) Une seule machine (A, carte HD 5500). Celle de B (HD 4000) est à mesurer par B. (5) Toutes
les séries de cette semaine (coût, fusion, réglages du moteur) ont été prises **avec les deux panneaux
`etat` et `commandes`** : le panneau `reconnaissance` (décision D15) a été ajouté après, et la salle
estimée a donc maintenant un élément de plus qu'à la mesure.

### Le coût de la stéréo sur la machine B (à remplir par B, S4)

Même commande, trois passages, à quelques minutes d'écart, sur la machine B. Les cellules vides sont à
remplir avec les chiffres des fichiers `*_resume.txt` (copiés dans `docs/releves/s4/`) : ne rien y mettre
qui ne vienne pas d'une exécution.

| Salle, passage | Deux yeux (ms) | Un œil (ms) | Rapport (plage sur les tours) | Image vide, deux yeux / un œil (ms) | Rapport | Date |
|----------------|----------------|-------------|-------------------------------|-------------------------------------|---------|------|
| Estimée, passage 1 | | | | | | |
| Estimée, passage 2 | | | | | | |
| Estimée, passage 3 | | | | | | |

## L'optimisation de la salle fixe : une seule fusion au lieu de 212 appels de dessin (décision D13, S4)

Avant : chaque boîte de la salle fixe (6 murs, les joints du carrelage, les 66 éléments muraux, le mètre
virtuel : **212 boîtes**) est soumise une par une, pour chaque œil, à chaque image. Après : les boîtes de
même teinte sont fusionnées au chargement en **31 maillages** (2 544 triangles, les mêmes). Mesure : les
conditions `stereo` / `stereo-fusion` et `mono` / `mono-fusion` de `salle cout`, alternées dans le même
processus (voir plus haut). Lire « avant » = boîte par boîte, « après » = fusionné.

| Passage | Temps de CPU de l'image, deux yeux (ms) | Un œil (ms) | Enregistrement du graphe de dessin, deux yeux (ms) | GPU, deux yeux (ms) |
|---------|------------------------------------------|-------------|------------------------------------------------------|---------------------|
| Estimée, 1 | 9,661 -> 5,847 (-39 %) | 4,687 -> 2,166 (-54 %) | 4,869 -> 2,159 (-56 %) | 39,291 -> 39,192 |
| Estimée, 2 | 19,622 -> 10,083 (-49 %) | 8,309 -> 3,750 (-55 %) | 9,136 -> 4,354 (-52 %) | 45,350 -> 47,914 |
| Estimée, 3 | 17,446 -> 8,951 (-49 %) | 6,986 -> 3,480 (-50 %) | 8,670 -> 3,541 (-59 %) | 40,691 -> 39,952 |
| Maquette (112 boîtes en 17 maillages) | 6,294 -> 3,450 (-45 %) | 2,983 -> 1,162 (-61 %) | 2,566 -> 0,850 (-67 %) | 26,835 -> 25,356 |

**Ce que ça dit.** Le **CPU** de l'image est divisé par environ 2 (de -39 % à -49 % sur la salle estimée) dans
les quatre séries ; l'écart entre passages (9,7 contre 19,6 ms avant) est celui de l'état de la machine, et
le rapport avant/après tient. Le **GPU ne bouge pas** (39,29 contre 39,19 ms au passage 1 ; à +5,7 % au
passage 2 et -1,8 % au passage 3, dans le bruit des passages) : **le goulot est dans le nombre de pixels
dessinés, pas dans le nombre d'appels**. La fusion libère du CPU (2 à 10 ms par image) pour le reste du
programme (les gestes, la reconnaissance), elle ne fait pas gagner de temps GPU.

**Contrôle que l'image est la même.** `tests/cpp/test_boites.cpp` (48 contrôles) : aucune boîte perdue ni
comptée deux fois, 24 sommets et 36 indices par boîte, même aire de triangles, chaque boîte à sa place dans
son groupe. Et deux captures de la salle estimée, avec puis sans fusion (`salle capturer`, même position) :
sur 921 600 pixels, **7 pixels** (isolés, sur des arêtes fines) diffèrent de plus de 16 niveaux ; 47 704
pixels diffèrent d'**un seul** niveau ; l'écart moyen est de 0,036 niveau par canal ; la différence amplifiée 4
fois est dans `docs/images/fusion_difference_x4.png`. Une première version, sans le bon sens des triangles,
donnait un plafond blanc et un sol sombre (17,7 % des pixels à plus de 16 niveaux) : le moteur dessine
comme face avant celle qu'on voit **dans le sens des aiguilles d'une montre** (constaté ainsi, pas lu dans
une documentation) ; le test le vérifie maintenant.

**Mesure à 4 images par seconde imposées** (continuité avec les lignes de la section « Temps d'image »,
`salle releve`, 60 trames, `docs/releves/s4/releve_photos_*.txt`) :

| Passage | Boîte par boîte : GPU / CPU (ms) | Fusionnée : GPU / CPU (ms) |
|---------|----------------------------------|----------------------------|
| 1 | 77,562 / 14,976 | 77,602 / 10,498 |
| 2 | 84,169 / 13,789 | 79,204 / 12,636 |
| 3 | 119,242 (passage perturbé, la carte a ralenti) / 15,380 | 79,103 / 9,386 |

Le GPU est à 77 à 79 ms avec ou sans fusion, comme les 78,5 ms du 13 décembre ; le CPU baisse dans les trois
paires (de 13,8 à 15,4 ms vers 9,4 à 12,6 ms). Un autre passage fusionné (121 ms de GPU) a aussi été
perturbé et écarté : `docs/releves/s4/perturbes/`.

## Ce qui n'a pas fait baisser le temps GPU (décision D14, S4)

Chaque ligne est un processus de `salle cout --cadence 0 --bloc 8 --tours 3` ; le tableau donne la médiane de
la condition `stereo-fusion` (deux yeux, salle fusionnée), en ms de GPU, 24 trames. Première série, faite
d'une traite le 2026-12-26 entre 22 h 33 et 22 h 35 (`docs/releves/s4/reglages/essai_*`).

| Réglage | GPU (ms) | Lecture |
|---------|----------|---------|
| aucun (référence) | 38,90 | |
| sans le sous-système des ombres (`--sans-ombres`) | 39,11 | rien : aucun objet ne projette d'ombre |
| sans ombres ni particules ni animation | 39,03 | rien |
| éclairage direct simple (`--forward`) | 38,96 | rien |
| préréglage de qualité 2 (`--qualite 2`) | 38,60 | rien |
| préréglage de qualité 1 (`--qualite 1`) | 44,31 | **plus lent** (+14 %) |
| éclairage ambiant à 0 ou à 0,4 (`--ibl`, deuxième série) | 39,72 et 39,57 contre 39,65 | rien |
| image intermédiaire en 8 bits (`--sans-hdr`, deuxième série) | 39,55 contre 39,65 | rien |
| surfaces qui ne reçoivent pas d'ombres (`--sans-reception`) | 39,9 ; 42,5 ; 51,3 | aucun gain sous la référence propre de 39,3 (la carte variait de 40 à 56 pendant l'essai) |
| sans les 140 objets (`--sans-objets`) | 27,34 | -30 % : les objets pèsent ce poids |
| **taille de l'image à 70 % (`--echelle 700`)** | **26,24** | **-33 %** |
| **taille de l'image à 50 % (`--echelle 500`)** | **12,96** | **-67 %** |

Les préréglages et les options du moteur ne changent rien au temps GPU : le dessin d'une image de 640 x 720
par œil est limité par le travail **par pixel** du nuanceur du moteur, que nos réglages n'atteignent pas.
La seule action trouvée est de **dessiner moins de pixels**.

**Mais la taille de l'image coûte en lisibilité (D10).** Pour le panneau `etat` vu depuis l'entrée de la
salle estimée (`salle capturer --echelle N`, puis `outils/mesurer_panneau.py`, 2026-12-26,
`docs/releves/s4/lisibilite_echelle.txt`) :

| Taille de l'image | Pixels par cellule (critère de D10 : 1,5) | Cellules relues à la bonne valeur |
|-------------------|--------------------------------------------|-----------------------------------|
| 100 % (640 x 720 par œil) | 1,70 x 1,83 | 100 % |
| 85 % | 1,44 x 1,55 | 100 % |
| 70 % | 1,19 x 1,28 | 100 % |
| 50 % | 0,85 x 0,91 | 95 % (et le texte se défait) |

À 70 %, le programme relit tout le texte mais le critère de 1,5 pixel n'est plus tenu : on gagne un tiers du
GPU en perdant la marge de lisibilité que D10 s'était donnée. **Limite de ce tableau.** La première série
est la seule où les 13 essais se suivent dans le même état de la carte. Les deux répétitions faites ensuite
(trois fois chaque taille, ordres différents, `docs/releves/s4/perturbes/balayage_*`) sont inutilisables :
la carte a donné de 52,6 à 121,2 ms pour la **même** taille de 100 % (la machine chauffait), et rejouer
70 % et 50 % après une pause a donné 44,7 et 26,8 ms au lieu de 26,2 et 13,0. Les chiffres du tableau
ci-dessus sont donc un ordre de grandeur d'une bonne passe, à refaire à froid, et pas une valeur sûre. Le
rapport 2,00 entre deux yeux et un œil, lui, tient dans tous les passages, parce qu'il est mesuré dans le
même processus.

## Le filtre de tête (HRTF) essayé et comparé (décision D15, S4)

Méthode : la même que pour le son placé (`salle son`, pilote `Null`, 48 000 Hz, 24 positions de l'auditeur
autour de la balise), trois fois : sans filtre (comme en S3), avec le filtre de tête synthétique du moteur
tel quel (`--hrtf`), et avec ce filtre et la tête prise en compte (`--hrtf-tete`, voir plus bas). Les
journaux ont maintenant deux colonnes de plus : le **retard** de l'oreille droite sur la gauche, en
échantillons (par intercorrélation entre -96 et +96 ; positif : le son arrive d'abord à gauche), et la
**corrélation** de ce pic. Machine A, 2026-12-26, `docs/releves/s4/son_*_hrtf*.txt`. Le jeu de filtres est
celui que fabrique le moteur (`GenerateSyntheticHrtf` : tête sphérique de 8,75 cm de rayon, 128
échantillons, un azimut tous les 10 degrés, 9 élévations, sans pavillon d'oreille). Aucun jeu mesuré
(`.nkhrtf`) n'est disponible.

| Mesure (salle estimée) | Sans filtre | Filtre tel quel | Filtre, tête prise en compte |
|------------------------|-------------|-----------------|------------------------------|
| Côté juste (positions où le côté est défini) | 14 sur 14 | **6 sur 14** | 14 sur 14 |
| Retard entre les oreilles à 90 degrés | sans objet (une oreille est muette) | 0 si la tête tourne ; 40 échantillons (0,83 ms) si on tourne autour de la source | 39 à 40 échantillons dans les deux cas |
| Oreille opposée à 90 degrés (niveau, source à 2 m) | 0,000 (silence) | 0,106 à 0,108 si on tourne autour ; 0,251 (comme l'autre) si la tête tourne | 0,106 à 0,111 contre 0,246 à 0,252 à l'oreille proche |
| Pire écart de niveau au modèle | 7,6 % | 24,9 % | 23,5 % |
| Pire écart d'angle gauche/droite au modèle | 0,9 degré | 45,0 degrés | 35,5 degrés |
| Devant (45 degrés) contre derrière (135 degrés), même côté : oreille opposée, retard | 0,099 contre 0,000 (derrière sonne comme à 90 degrés) ; 0 | 0,143 contre 0,158 ; 27 contre 22 échantillons | 0,140 contre 0,158 ; 27 contre 22 échantillons |

**Ce que ça dit.**
1. **Le moteur ignore l'orientation de la tête quand le filtre est actif.** Les 8 positions « regard »
   (l'auditeur tourne sur place) donnent le même signal aux deux oreilles : 6 côtés justes sur 14. Dans les
   sources publiques du moteur (`NkAudioEngineCore.cpp`, `atan2(dx, -dz)`), l'azimut du filtre est celui de
   la source dans le repère du **monde**. Pour un casque, c'est un défaut sérieux : le son ne bougerait pas
   quand on tourne la tête.
2. **Contournement de notre côté** (`SonPlace::PlacerAuditeur`, option `--hrtf-tete`) : l'auditeur du moteur
   reste à l'origine tourné vers -z, et chaque source est placée à `DansLeRepereDeLaTete(...)`
   (`src/interface/son.cpp`, testé). Résultat : 14 côtés justes sur 14, et « regard » et « autour »
   donnent les mêmes valeurs aux mêmes azimuts (40 échantillons de retard à 90 degrés dans les deux cas).
3. **Ce que le filtre ajoute** : un **retard entre les oreilles** (jusqu'à 0,83 ms) et une oreille opposée
   qui n'est **pas muette** (7 dB plus bas environ, au lieu du silence du modèle par niveaux) : c'est plus
   proche d'une vraie tête. C'est aussi pourquoi les écarts au « modèle » augmentent : le modèle de
   `son.cpp` coupe l'oreille opposée à 90 degrés, il ne représente pas ce que fait une tête.
4. **Devant et derrière ne se distinguent toujours pas** : sans filtre, une source à 135 degrés sonne
   comme à 90 degrés (oreille opposée à 0) ; avec le filtre, les deux positions donnent 5 échantillons de
   retard et 0 à 6 % de niveau global d'écart (de +2,2 à +5,8 % et de -0,1 à -4,9 % d'un passage à l'autre,
   sur le même programme), de l'ordre du pas de 10 degrés du jeu de filtres et de la variation entre deux
   exécutions. Une tête sphérique sans pavillon n'en fait pas : c'est attendu, et ça demande un jeu mesuré.

**Limites.** (1) Seul le jeu synthétique du moteur a été essayé ; (2) **personne n'a écouté** : rien ici ne
dit que le rendu est meilleur à l'oreille, ni qu'il est agréable au casque ; (3) le retard est mesuré sur un
ton pur de 440 Hz, donc connu à une période (109 échantillons) près : l'ordre de grandeur et le signe sont
sûrs, la valeur exacte ne l'est pas ; (4) 40 échantillons font 0,83 ms, au-dessus des 0,66 ms que donne un
rayon de 8,75 cm pour un son venant exactement de côté (27 % de plus) : le filtre passe-bas de l'oreille
opposée retarde aussi la phase d'un ton à 440 Hz, ce qui l'explique peut-être, sans que nous l'ayons
vérifié ;
(5) une seule source par essai ; deux exécutions du même programme diffèrent de 1 à 3 % sur les niveaux
(avec le filtre, le contrôle « le niveau ne remonte jamais » a même répondu NON dans une exécution :
0,3 % de remontée entre 0,58 et 1,04 m, dans le palier où la distance minimale fixe le gain). Le défaut du
moteur (côté juste 6 sur 14 avec le filtre tel quel) est constaté sur les deux salles
(`docs/releves/s4/son_maquette_*` : 14, 6 et 14 sur 14).

## Déplacements et reconnaissance (S3 à S6)

| Mesure | Valeur | Machine | Méthode | Date |
|--------|--------|---------|---------|------|
| Taux de reconnaissance sur des personnes laissées de côté | | | validation par personne, `docs/plan-evaluation.md` | |
| Délai entre la fin du geste et le début du déplacement (médiane, p95) | | | | |
| Coût de la stéréo (S4) | deux yeux = 2,00 fois un œil (1,97 à 2,05 selon le tour), soit 19,7 ms de GPU en plus sur 39,3 : trois passages à 2,00, 1,98 et 2,04 | A | `salle cout`, voir « Le coût de la stéréo » plus bas ; `docs/releves/s4/cout_releve_photos_*_resume.txt` | 2026-12-26 |
| Optimisation mesurée avant et après (S4) | fusion de la salle fixe (212 boîtes en 31 maillages) : temps de CPU de l'image stéréo 9,7 puis 19,6 puis 17,4 ms, devenus 5,8 puis 10,1 puis 9,0 ms ; GPU inchangé (39,3 contre 39,2 ms) | A | `salle cout`, six conditions en alternance dans le même processus ; voir « L'optimisation de la salle fixe » | 2026-12-26 |
| Filtre de tête (HRTF), essayé et comparé (S4) | voir « Le filtre de tête » : côté juste 14 sur 14 sans filtre, 6 sur 14 avec le filtre tel quel, 14 sur 14 avec le filtre et la tête prise en compte | A | `salle son`, `--hrtf`, `--hrtf-tete` | 2026-12-26 |
| Temps de la tâche chronométrée, par mode et par personne (S5) | | | `docs/ETUDE.md` | |
| Optimisation de `evaluer_lopo` (S4, machine B) | médiane de 5 passages sur 15 personnes synthétiques (750 essais) : **15 307,09 ms** avant (`[23305.52, 15307.09, 13321.47, 14823.73, 18651.27]`), **8 466,81 ms** après (`[7636.2, 7442.86, 8684.16, 9036.05, 8466.81]`), soit ×1,81 plus rapide (-44,7 %) | B | `time.perf_counter` sur données synthétiques, `cProfile` (525 000 appels à `distance_carree` = 97,5 % du temps avant) ; voir D16 | 2026-12-27 |
