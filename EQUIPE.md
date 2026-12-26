# Équipe et modules

Équipe de deux, projet VR-51 « Se déplacer d'un geste appris ». Chaque module a **un responsable** :
c'est lui qui le conçoit, le commite et le défend à la soutenance (modification demandée sur place
dans son module, questions sur ses propres commits). Les deux membres lisent le code de l'autre.

| Membre | Compte GitHub | Rôle |
|--------|---------------|------|
| A | `Garnel-Diffo` | propriétaire du dépôt, lead |
| B |`douanlabrunachroique` | binôme |

## Répartition des modules

| Module | Dossier | Responsable | Contenu | Jalon |
|--------|---------|-------------|---------|-------|
| Pièce | `src/piece/` | A | salle aux cotes, mètre virtuel, tête et deux yeux (écart interpupillaire réglable), mesure du temps d'image, coût de la stéréo (`salle cout`) et fusion de la salle fixe | S1, S4 |
| Reconnaissance | `src/geste/`, `tests/cpp/` | A | prétraitement des traces, passage avant du réseau, rejet | S1, S4, S5 |
| Déplacements | `src/interaction/deplacement/` | A | déplacement classique, manette virtuelle, enregistreur de gestes, déplacement par geste | S2, S3, S5 |
| Objets | `src/interaction/objets/`, `outils/modeler_objets.py` | A (changement du 11 décembre, confirmé par B le 20 décembre, voir plus bas) | cinq objets chargés depuis des fichiers, saisis, posés, déplacés, sauvegarde et rechargement de la pièce | S2, S5 |
| Interface et son | `src/interface/`, `outils/mesurer_panneau.py` | A (changement du 18 décembre, confirmé par B le 20 décembre, voir plus bas) | panneau lisible dans l'espace, son placé, filtre de tête essayé | S3, S4 |
| Apprentissage | `ml/`, `outils/valider_donnees.py` | B | validateur de données, entraînement Python, évaluation par personne laissée de côté, texte du panneau « reconnaissance » | S1, S4 |
| Étude et collecte | `docs/protocole-enregistrement.md`, `docs/consentement.md`, `docs/plan-evaluation.md`, `docs/ETUDE.md`, `donnees/` | B | protocole écrit avant la première passation, consentements, suivi des personnes | S1, S2, S5 |

Le prétraitement Python (`ml/pretraitement.py`) est écrit par A avec le prétraitement C++ : les deux
doivent donner le même vecteur (test de parité, voir `docs/architecture.md`), donc ils ne se
modifient qu'ensemble.

## Ce qui est commun

- La pièce mesurée (`docs/PIECE.md`) : les deux membres mesurent et photographient.
- Le temps d'image : **chaque membre le mesure sur sa propre machine** (`MESURES.md`).
- Le journal de bord : un par membre, écrit par lui (`journal/`).
- Le rapport et la vidéo : une partie chacun, la part de chaque membre y est dite.

## État de cette répartition

Proposée par A le 6 décembre 2026, **à confirmer par B**. Une fois confirmée (ou ajustée), B le dit
dans un commit qui modifie ce fichier : la répartition est « arrêtée en S1 » à ce moment-là, pas avant.
B l'a confirmée le 9 décembre (commit `17daee1`).

**Changement proposé par A le 11 décembre 2026 : le module Objets passe de B à A.** En S2, B a pris
l'objectif de l'étude (le protocole, `docs/protocole-etude.md`) et A a écrit les objets en même temps
que le déplacement : la saisie et la pose partagent avec lui la visée, le repère et la pièce
(`src/interaction/geometrie.hpp`). Celui qui a écrit un module le défend à la soutenance : il est donc
plus juste que les objets soient à A. B garde l'interface et le son (S3), l'apprentissage et l'étude.
Confirmé par B le 20 décembre 2026 (commit `f30e925`).

**Changement proposé par A le 18 décembre 2026 : le module Interface et son passe de B à A.** En S3,
le panneau et le son se branchent dans le rendu et la boucle de `src/piece/salle.cpp` (la session du
simulateur, la caméra de chaque œil, la tête qui place l'auditeur), qui est le programme de A, et A les
a écrits avec les modes qui les vérifient (`salle capturer`, `salle son`, `outils/mesurer_panneau.py`).
Celui qui a écrit un module le défend à la soutenance : il est plus juste qu'il soit à A. B garde
l'apprentissage (`ml/`, validateur, évaluation par personne laissée de côté), l'étude et la collecte.
Confirmé par B le 20 décembre 2026 (commit `f30e925`).

## Ce qui touche les deux modules (S4)

Le panneau « reconnaissance » (`donnees/*/panneaux.csv`, ligne `reconnaissance`) montre dans la salle le
résultat de l'évaluation par personne laissée de côté. **Le panneau, sa place, sa mise en page et sa
lisibilité sont à A** (module Interface). **Le texte qu'il affiche est fabriqué par `ml/evaluation.py`**, à B
(module Apprentissage) : tant qu'il n'y a pas de données réelles, le texte dit « PAS ENCORE MESURÉE » et
aucun chiffre ne s'affiche.
