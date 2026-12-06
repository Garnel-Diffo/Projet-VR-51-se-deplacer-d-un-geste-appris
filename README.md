# VR-51 : se déplacer d'un geste appris

Projet de réalité virtuelle (cours ANI-IA-5089, ENSPY) : dans une **salle de club d'informatique
rebâtie au mètre**, qui fonctionne dans le **simulateur sans casque**, on ne se déplace plus avec des
boutons. On **trace un geste avec la manette** : un trait vers l'avant pour avancer, un arc pour tourner.
Un petit réseau de neurones, **entraîné en Python par l'équipe**, reconnaît le geste ; son **passage avant
est écrit en C++** dans l'application.

Pour qui : la personne qui anime un club d'informatique et veut faire essayer la réalité virtuelle à
des débutants qui se perdent dans les boutons.

La question de l'étude : **un réseau entraîné sur des gestes connus reconnaît-il ceux d'une personne
qu'il n'a jamais vue ?** Nous le mesurons, nous ne le supposons pas. Un geste mal reconnu **ne
déplace rien**, plutôt qu'un déplacement faux.

## Où en est le projet

| Jalon | Contenu | État |
|-------|---------|------|
| 1 (30 nov. - 6 déc.) | cadrage, architecture, gestes, format de données, prétraitement Python et C++ identiques et testés, protocole | en cours de livraison |
| 2 (7 - 13 déc.) | salle mesurée au mètre dans le simulateur, déplacement classique, tâche chronométrée | à faire |
| 3 (14 - 20 déc.) | enregistreur de gestes, essai à blanc, validateur | à faire |
| 4 (21 - 27 déc.) | collecte auprès de dix personnes, entraînement, validation par personne | à faire |
| 5 (28 déc. - 3 janv.) | passage avant C++, rejet, délai mesuré | à faire |
| 6 (4 - 10 janv.) | étude finale, rapport, vidéo, soutenance | à faire |

**Aucune donnée de personne n'a encore été enregistrée** : `donnees/brutes/` est vide tant que
l'enregistreur (jalon 3) n'existe pas. Aucun chiffre de reconnaissance n'est donc annoncé ici.

## Lancer les tests

Il faut Python 3 (testé avec 3.12, bibliothèque standard seulement pour l'instant). Pour le test
C++, un compilateur C++17 (`clang++`, `g++`) ou `python -m pip install ziglang`.

```
python outils/lancer_les_tests.py
```

Le script lance les tests Python, compile le test C++ et lance les deux. Le test C++ vérifie que le
prétraitement C++ donne le même vecteur que Python, à `1e-9` près (voir `docs/architecture.md`).

## Plan du dépôt

```
README.md                 ce fichier
docs/                     décisions et protocoles (voir ci-dessous)
src/geste/                prétraitement C++ (et, plus tard, le réseau)
ml/                       Python : constantes, prétraitement, (plus tard) entraînement et évaluation
tests/                    tests Python (tests/) et C++ (tests/cpp/), fichiers de test synthétiques
outils/                   lanceur de tests (et, plus tard, validateur de données)
donnees/                  enregistrements réels de gestes, pseudonymisés
journal/                  journaux de bord de l'équipe
```

Documents : [`docs/jalons.md`](docs/jalons.md) (plan et risques),
[`docs/architecture.md`](docs/architecture.md) (conception et constat sur le simulateur),
[`docs/gestes.md`](docs/gestes.md) (les cinq gestes),
[`docs/format-donnees.md`](docs/format-donnees.md) (fichiers de données),
[`docs/regles-equipe.md`](docs/regles-equipe.md) (commits, journal, dates).

## Le moteur

L'application s'appuie sur le moteur Nkentseu étudié en cours (NKWindow, NKEvent, NKRHI, NKRenderer et
le module NKXR, en simulateur). **Le kit du moteur n'est pas dans ce dépôt** : il n'est pas
redistribuable, chaque membre l'installe depuis la page « Nkentseu Kits » du site du cours. Le code
du prétraitement (`src/geste/`, `ml/`) n'en dépend pas et se teste seul.

## Licence

À décider par l'équipe (aucun fichier de licence pour l'instant : tous droits réservés par défaut).
