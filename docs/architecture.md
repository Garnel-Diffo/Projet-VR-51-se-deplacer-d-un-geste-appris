# Architecture

## Vue d'ensemble

```
 souris (deltas bruts)
        |
        v
  Manette virtuelle ----> Enregistreur ----> donnees/brutes/Pxx/<geste>/essai_NN.csv
        |                                              |
        | trace d'un geste                             | (mêmes fichiers)
        v                                              v
  Prétraitement C++  <== même algorithme ==>  Prétraitement Python --> entraînement --> poids
        |                                                                               |
        v                                                                               |
  Réseau (passage avant C++)  <------------------ fichier de poids ----------------------+
        |
        v
  Décision : geste reconnu avec assez de confiance ?
        |  oui                              |  non
        v                                   v
  Déplacement du joueur             rien ne bouge (rejet)

  Fenêtre et événements (NKWindow, NKEvent) --> session NKXR simulée --> NKRenderer (DirectX 11)
  --> deux yeux côte à côte, dans la salle rebâtie au mètre
```

## Un constat qui commande la conception : la manette du simulateur

Dans le simulateur de NKXR (le backend « casque simulé »), la souris pilote **la tête**, et la pose
d'une action de main (`NK_XR_USAGE_AIM_POSE`, `NK_XR_USAGE_GRIP_POSE`) est calculée par
`NkXrSimulatorBackend::LocateActionPose` comme **la pose de la tête composée avec un décalage fixe**
(visée : environ 0,18 m à droite, 0,25 m plus bas, 0,40 m devant). La main est donc **rigidement liée
à la tête** : elle n'a pas de trajectoire propre, et on ne peut pas tracer « un trait vers l'avant »
avec elle sans tourner la tête.

Conséquences, que nous assumons :

1. **La manette de l'application est virtuelle.** L'application lit elle-même les deltas bruts de la
   souris (événements `NkMouseRawEvent` de NKEvent) pendant que le bouton gauche (la « gâchette »)
   est enfoncé, et en fait la trajectoire d'une main virtuelle. La souris posée sur la table est le
   plan horizontal de la main : loin de soi = vers l'avant de la pièce.
2. **La tête est figée** (pose fixe du simulateur, réglable par `NK_XR_SIM_POSE`, qui ignore les
   entrées) : le déplacement du joueur est celui de l'application, par-dessus la pose de tête.
3. **Une interface `Manette` unique** (une pose horodatée, un état de gâchette) a deux réalisations :
   la manette virtuelle de la souris (maintenant) et, plus tard, la pose d'action d'un vrai casque par
   OpenXR. Le reconnaisseur de gestes ne voit que cette interface. Le chemin « vrai casque » n'est
   **pas testé** : nous n'avons pas de casque.

Ce qui reste à vérifier au jalon 2 (prototype) : que l'application peut lire les deltas bruts en même
temps que le backend du simulateur, et que la pose figée laisse bien ces événements à l'application.

## Composants

| Composant | Langage | Rôle | État |
|-----------|---------|------|------|
| `src/geste/pretraitement` | C++17 | trace brute vers vecteur de 96 nombres | jalon 1, testé |
| `ml/pretraitement.py` | Python | le même algorithme, pour l'entraînement | jalon 1, testé |
| `src/geste/reseau` | C++17 | passage avant du réseau, sans bibliothèque | jalon 5 |
| `src/app/` | C++17 + kit NK | fenêtre, salle, session NKXR, manette, enregistreur, déplacement | jalons 2 à 5 |
| `ml/` entraînement et évaluation | Python | modèle de référence, réseau, validation par personne | jalon 4 |
| `outils/` | Python | validateur de données, lanceur de tests | jalons 1 et 3 |

## Choix du prétraitement et raisons

Une trace brute est une suite de `(t_ms, x, y, z)` enregistrée de l'appui au relâchement de la gâchette.
Le prétraitement (identique en Python et en C++) la transforme en un vecteur de **32 points × 3 = 96
nombres** :

1. **Contrôles** : au moins 5 échantillons, valeurs finies, temps strictement croissant, longueur du
   tracé d'au moins 5 cm. Sinon la trace est **écartée** avec un statut précis (rien ne bouge).
2. **Translation** : le premier point devient l'origine. Un geste ne dépend pas d'où la main commence.
3. **Rééchantillonnage par abscisse curviligne** : 32 points régulièrement espacés **le long du tracé**,
   par interpolation linéaire. Les personnes ne tracent pas à la même vitesse et la cadence de
   rendu n'est pas constante : mesurer le long du tracé plutôt qu'en temps retire ces deux effets.
4. **Mise à l'échelle** : division par le plus grand côté de la boîte englobante. Une personne qui
   trace en petit et une qui trace en grand donnent le même vecteur.
5. **Pas de rotation** : le sens compte (avancer n'est pas reculer, gauche n'est pas droite).

La durée et la longueur du tracé sont rendues à part (elles servent au rejet et à l'analyse), elles ne
font pas partie du vecteur.

## Parité Python et C++

Le réseau est entraîné sur ce que produit Python et appliqué dans l'application sur ce que produit C++ :
si les deux prétraitements diffèrent d'un cheveu, la précision mesurée en Python ne dit rien de la
précision dans l'application. Le contrat est donc vérifié par un test : `ml/generer_reference.py`
fabrique une trace synthétique (marquée comme telle) et le vecteur attendu ; les tests Python **et** le
test C++ relisent ce même fichier et exigent le même résultat à `1e-9` près.

## Limites connues

- Le prétraitement ne regarde pas la vitesse du geste (perdue par l'abscisse curviligne). Si deux
  gestes ne se distinguent que par le rythme, il faudra ajouter la durée au vecteur : à décider sur les
  confusions mesurées, pas avant.
- La manette virtuelle de la souris n'a pas d'orientation : les trois dimensions sont gardées dans les
  fichiers (`y` vaut la hauteur de la main) pour qu'un vrai casque puisse les remplir.
