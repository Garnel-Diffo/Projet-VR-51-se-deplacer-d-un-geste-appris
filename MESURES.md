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
| B | B | | | | | | |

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

## Déplacements et reconnaissance (S3 à S6)

| Mesure | Valeur | Machine | Méthode | Date |
|--------|--------|---------|---------|------|
| Taux de reconnaissance sur des personnes laissées de côté | | | validation par personne, `docs/plan-evaluation.md` | |
| Délai entre la fin du geste et le début du déplacement (médiane, p95) | | | | |
| Coût de la stéréo, avant et après optimisation (S4) | | | | |
| Temps de la tâche chronométrée, par mode et par personne (S5) | | | `docs/ETUDE.md` | |
