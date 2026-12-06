# Crédits

Tout ce que l'équipe n'a pas fait avec ses outils de projet : le moteur, les outils de construction
et de test, les données et les médias venus d'ailleurs. À mettre à jour **dans le commit qui ajoute**
l'élément (modèle 3D, son, photo, bibliothèque, code repris), avec sa source et sa licence.

## Moteur et kits

| Élément | Source | Usage dans le projet |
|---------|--------|----------------------|
| Moteur Nkentseu : kit R3D (NKRHI, NKRenderer, fenêtre, événements, mathématiques) | kit du cours daté du 22 octobre 2026 (« Nkentseu Kits ») | fenêtre, rendu, mathématiques de l'application (à partir de S1) |
| Module NKXR (simulateur et backend OpenXR) | sources publiques du dépôt Rihen-Universe/Nkentseu, branche `main`, consultées le 2 décembre 2026 | session XR en simulateur : tête, deux yeux, entrées |

Le kit n'est **pas** recopié dans ce dépôt. Les licences sont celles du moteur : voir son dépôt.

## Outils de construction et de test

| Élément | Version | Usage |
|---------|---------|-------|
| Python | 3.12 | prétraitement, tests, plus tard entraînement |
| Bibliothèque standard Python (`unittest`, `csv`, `math`, `argparse`) | de Python 3.12 | seule dépendance de `ml/` pour l'instant |
| Zig (module `ziglang`, compilateur clang) | 0.16.0 | compile les tests C++ sur la machine de A |
| Git | 2.x | historique du projet |

## Données et médias

| Élément | Source | Licence | Où |
|---------|--------|---------|----|
| _aucun pour l'instant_ | | | |

Les enregistrements de gestes seront ceux des personnes qui les ont faits, avec leur accord écrit
(`docs/consentement.md`), pseudonymisés. Les modèles 3D, sons et photos pris hors de l'équipe seront
listés ici avec leur auteur et leur licence ; les photos de la pièce sont prises par l'équipe
(`docs/PIECE.md`).
