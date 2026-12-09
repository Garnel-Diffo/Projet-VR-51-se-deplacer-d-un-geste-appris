# Mesures

Chaque chiffre du projet est ici avec **sa machine, sa méthode et sa date**. Un chiffre qui n'est pas
dans ce fichier n'est pas un résultat du projet. Les cases vides sont des mesures pas encore faites.

## Machines de l'équipe

| Nom | Membre | Processeur | Mémoire | Carte graphique | Système | Note |
|-----|--------|------------|---------|-----------------|---------|------|
| A | A (lead) | Intel Core i5-5300U, 2 cœurs / 4 threads | 8 Go | Intel HD 5500 (intégrée) | Windows 10 (19045) | machine lente : toute mesure est donnée avec ce contexte |
| bruna|  (binôme) | Intel Core i7-3540M à 3,0 GHz (2 cœurs physiques, 4 threads) | 8 Go de RAM|Intel(R) HD graphics '4000  |Windows 10 Professionnel 64 bits (build 19045) | machine qui derange tres souvent|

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
| A | A | | | | | | |
| B | B | | | | | | |

## Prédiction de pose active et inactive (S1)

| Membre | Machine | Prédiction | Erreur ou retard mesuré | Méthode | Date |
|--------|---------|------------|--------------------------|---------|------|
| | | active | | | |
| | | inactive | | | |

## Pièce (S1)

| Mesure | Valeur | Méthode | Date |
|--------|--------|---------|------|
| Écart maximal entre les cotes de `docs/PIECE.md` et la scène (limite : 2 cm) | | test sur les cotes | |

## Déplacements et reconnaissance (S3 à S6)

| Mesure | Valeur | Machine | Méthode | Date |
|--------|--------|---------|---------|------|
| Taux de reconnaissance sur des personnes laissées de côté | | | validation par personne, `docs/plan-evaluation.md` | |
| Délai entre la fin du geste et le début du déplacement (médiane, p95) | | | | |
| Coût de la stéréo, avant et après optimisation (S4) | | | | |
| Temps de la tâche chronométrée, par mode et par personne (S5) | | | `docs/ETUDE.md` | |
