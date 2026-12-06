# Plan des six jalons

Projet **VR-51 : se déplacer d'un geste appris**, du 30 novembre 2026 au 10 janvier 2027
(fermeture le dimanche 10 janvier 2027 à 23 h 59, heure de Douala). Chaque jalon se ferme le dimanche
à 23 h 59 : tout commit utile de la semaine doit être **poussé avant**.

## Ce que le projet doit montrer

Dans une salle de club d'informatique rebâtie au mètre, qui fonctionne dans le simulateur (sans casque),
on ne se déplace plus avec des boutons : on **trace un geste avec la manette**, et un petit réseau,
entraîné par l'équipe, le reconnaît. Quatre points sont exigés par le sujet :

1. au moins **cinq gestes** enregistrés par l'équipe **et par dix personnes**, **cinquante fois chacun**,
   en données brutes dans le dépôt ;
2. le réseau est **entraîné en Python** et son **passage avant est écrit en C++** par l'équipe, dans
   l'application ;
3. la reconnaissance est **mesurée** : taux de réussite, confusions entre gestes, délai entre la fin du
   geste et le déplacement ;
4. un geste mal reconnu **ne déplace rien**, plutôt qu'un déplacement faux. Le point difficile : montrer
   que le réseau reconnaît aussi les gestes d'une personne qu'il n'a **jamais vue**. L'étude doit le
   montrer, pas le supposer.

La tâche chronométrée de l'étude : aller toucher quatre repères posés dans la pièce, dans l'ordre
affiché, avec deux déplacements comparés : le geste appris et un déplacement classique.

## Les jalons

| Jalon | Dates | Objectif | Preuve attendue dans le dépôt |
|-------|-------|----------|-------------------------------|
| 1 | 30 nov. - 6 déc. | Cadrage : dépôt, architecture, gestes, format des données, prétraitement commun Python et C++ | `docs/`, `src/geste/pretraitement.*`, `ml/pretraitement.py`, tests qui passent |
| 2 | 7 - 13 déc. | La salle mesurée au mètre dans le simulateur, déplacement classique, quatre repères et chronomètre | mesures de la salle, application qui s'ouvre, tâche chronométrée avec déplacement classique |
| 3 | 14 - 20 déc. | L'enregistreur de gestes (manette virtuelle), essai à blanc dans l'équipe, validateur de données | enregistreur, premières données réelles de l'équipe, rapport du validateur |
| 4 | 21 - 27 déc. | Collecte auprès de dix personnes, entraînement Python, validation par personne laissée de côté | `donnees/brutes/` complet, scripts d'entraînement et d'évaluation, premiers chiffres |
| 5 | 28 déc. - 3 janv. | Passage avant en C++, parité avec Python, rejet des gestes incertains, délai mesuré | `src/geste/reseau.*`, test de parité, mesure du délai |
| 6 | 4 - 10 janv. | Étude finale (geste appris contre déplacement classique), rapport, vidéo, soutenance | rapport avec chiffres reproductibles, dépôt nettoyé |

## Risques connus (à regarder chaque semaine)

- **Recruter dix personnes** : environ 25 minutes chacune. Commencer à fixer les créneaux dès le jalon 3,
  car la collecte tombe pendant les fêtes de fin d'année.
- **La manette du simulateur** n'a pas de trajectoire propre (voir `docs/architecture.md`) : la manette
  virtuelle de l'application est à vérifier au jalon 2 avant d'enregistrer quoi que ce soit.
- **Le rejet** (un geste douteux ne déplace rien) se règle sur des données réelles : impossible avant le
  jalon 4. Le plan d'évaluation (`docs/plan-evaluation.md`) fixe à l'avance comment on le mesure.
- **Le kit du moteur** n'est pas redistribuable : il n'est pas dans ce dépôt (voir `README.md`).

## Qui fait quoi (proposition de départ, à ajuster ensemble)

Chaque membre doit pouvoir expliquer **toutes** les parties à la soutenance ; la répartition ci-dessous
ne sert qu'à avancer sans se marcher dessus.

- **Lead** (propriétaire du dépôt) : application C++ (fenêtre, salle, session NKXR, manette virtuelle,
  enregistreur, déplacement), prétraitement C++, passage avant C++.
- **Binôme** : protocole et consentement, validateur de données, collecte et suivi des personnes,
  plan d'évaluation, scripts Python d'entraînement et d'évaluation.
- **Ensemble** : relire les parties de l'autre, mesurer la salle, faire passer les personnes, rédiger
  le rapport et préparer la soutenance.
