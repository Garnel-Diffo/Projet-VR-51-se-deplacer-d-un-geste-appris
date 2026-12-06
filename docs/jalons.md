# Plan des six jalons

Projet **VR-51 : se déplacer d'un geste appris**, du 30 novembre 2026 au 10 janvier 2027
(fermeture le dimanche 10 janvier 2027 à 23 h 59, heure de Douala). Chaque jalon se ferme le dimanche
à 23 h 59 ; la plateforme date un commit du jour où elle le voit : **on pousse au plus tard le
samedi soir**.

## Ce que le projet doit montrer

Le tronc commun (cadre du projet) : rebâtir au mètre une pièce réelle, que l'équipe mesure, pour une
personne réelle ; tête et deux yeux justes ; cadence mesurée ; cinq objets chargés, saisis et posés ;
un mode de déplacement ; un panneau et un son placés ; une pièce qui se garde ; une image soumise sans
erreur ; un paquet livré pour le simulateur sous Windows. Tout fonctionne dans le simulateur, sans casque.

Notre sujet (VR-51) : dans la salle du club d'informatique, on ne se déplace plus avec des boutons : on
**trace un geste avec la manette**, et un petit réseau, entraîné par l'équipe, le reconnaît. Quatre
points sont exigés par le sujet :

1. au moins **cinq gestes** enregistrés par l'équipe **et par dix personnes**, **cinquante fois chacun**,
   en données brutes dans le dépôt ;
2. le réseau est **entraîné en Python** et son **passage avant est écrit en C++** par l'équipe, dans
   l'application ;
3. la reconnaissance est **mesurée** : taux de réussite, confusions entre gestes, délai entre la fin du
   geste et le déplacement ;
4. un geste mal reconnu **ne déplace rien**, plutôt qu'un déplacement faux. Le point difficile :
   montrer que le réseau reconnaît aussi les gestes d'une personne qu'il n'a **jamais vue**.

Pour ANI-IA-5089 : une **étude mesurée** de deux modes de déplacement (geste appris contre déplacement
continu, décision D2) sur une tâche chronométrée (toucher quatre repères posés dans la pièce, dans
l'ordre affiché), avec **au moins cinq personnes** ; protocole commité **avant** la première passation.

## Les jalons (objectifs du cadre, et notre part)

| Jalon | Dates | Objectif du cadre | Notre part du sujet | Preuve attendue dans le dépôt |
|-------|-------|-------------------|---------------------|-------------------------------|
| S1 | 30 nov. - 6 déc. | `docs/PIECE.md` (cotes, photos, personne servie) ; pièce vide aux cotes ; tête et deux yeux dans le simulateur ; temps d'image mesuré par chaque membre | prétraitement commun Python et C++ testé, protocole et validateur | `docs/PIECE.md` rempli, `src/piece/`, `MESURES.md`, `src/geste/pretraitement.*` |
| S2 | 7 - 13 déc. | cinq objets chargés, saisis et posés ; le déplacement ; **protocole de l'étude** | déplacement classique ; manette virtuelle vérifiée avec NKXR (décision D1) | `src/interaction/`, `docs/ETUDE.md` (protocole, avant toute passation) |
| S3 | 14 - 20 déc. | panneau lisible dans l'espace, son placé | enregistreur de gestes, essai à blanc dans l'équipe, début de la collecte | `src/interface/`, enregistreur, premières données réelles |
| S4 | 21 - 27 déc. (léger) | coût de la stéréo mesuré, une optimisation mesurée avant et après | collecte auprès de dix personnes, entraînement Python, passage avant C++ | `donnees/brutes/`, `MESURES.md`, scripts d'entraînement, parité |
| S5 | 28 déc. - 3 janv. (léger) | la pièce se garde et se recharge ; passation des cinq personnes (étude) | rejet des gestes incertains, délai mesuré, passation | sauvegarde de la pièce, `donnees/etude/` |
| S6 | 4 - 10 janv. | paquet, essai de la personne servie (`docs/ESSAI.md`), vidéo, rapport de 6 pages, étude de 4 pages, étiquette `v1.0` | étude finale | release `v1.0`, `RAPPORT.md`, `docs/ETUDE.md`, `docs/ESSAI.md` |

## Risques connus (à regarder chaque semaine)

- **Retard sur S1** : la pièce n'est pas mesurée et ni la scène, ni les deux yeux, ni la cadence ne sont
  faits au 6 décembre. Rattrapage prévu dans la semaine 2, dite dans le journal.
- **Recruter dix personnes** : environ 25 minutes chacune. Commencer à fixer les créneaux dès S3,
  car la collecte tombe pendant les fêtes de fin d'année.
- **Le calendrier de l'étude est serré** : la passation (S5) demande un réseau déjà branché dans
  l'application. Le passage avant C++ est donc visé pour la fin de S4, avec les données déjà collectées.
- **La manette du simulateur** n'a pas de trajectoire propre (décision D1) : la manette virtuelle est
  à vérifier en S2 avant d'enregistrer quoi que ce soit.
- **Le rejet** (un geste douteux ne déplace rien) se règle sur des données réelles : impossible avant les
  données de S4. `docs/plan-evaluation.md` fixe à l'avance comment on le mesure.
- **La bibliothèque standard** : le cadre demande les types du moteur là où il a l'équivalent ; le
  prétraitement C++ est à reprendre avant son intégration (voir D3).
- **Le kit du moteur** n'est pas redistribuable : il n'est pas dans ce dépôt (voir `README.md`).

## Qui fait quoi

Voir [`EQUIPE.md`](../EQUIPE.md) : un responsable par module. Chaque membre doit pouvoir expliquer
**toutes** les parties à la soutenance ; la répartition ne sert qu'à avancer sans se marcher dessus.
