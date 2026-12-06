# Fichiers de test (synthétiques)

Les fichiers de ce dossier sont **fabriqués par un calcul**, pas enregistrés sur des personnes :

- `synthetique_arc_gauche.csv` : un quart de cercle vers la gauche, tracé par une formule, avec quatre
  échantillons immobiles au début et des temps irréguliers ;
- `reference_pretraitement.txt` : le vecteur que `ml/pretraitement.py` en tire, relu par les tests
  Python **et** par le test C++ pour vérifier que les deux prétraitements sont identiques à 1e-9 près.

Ils se régénèrent avec `python -m ml.generer_reference` (depuis la racine du dépôt). Ils ne sont
jamais mélangés aux vraies données, qui sont dans `donnees/brutes/`.
