# Les cinq gestes

Le vocabulaire est fixé ici une fois pour toutes : les noms de dossiers de `donnees/brutes/`, les
étiquettes du réseau et les actions de déplacement en dépendent. Il est aussi dans `ml/constantes.py`.

## Repère de la manette

Repère de la scène du moteur (celui d'OpenXR) : **x vers la droite, y vers le haut, z vers l'arrière**.
« Vers l'avant » est donc **z négatif**. Les gestes se tracent dans le **plan horizontal** de la main
(x et z) ; `y` reste proche de la hauteur de la main.

Avec la manette virtuelle (voir `docs/architecture.md`), la souris posée sur la table est ce plan :
pousser la souris loin de soi = aller vers l'avant, la glisser vers la droite = aller vers la droite.

## Comment on trace

1. Appuyer sur le bouton gauche de la souris (la gâchette) : le geste commence.
2. Tracer le geste d'un mouvement continu, sans s'arrêter au milieu.
3. Relâcher : le geste est fini, c'est à cet instant que la reconnaissance part.

Amplitude naturelle : 10 à 40 cm sur la table. L'amplitude n'a pas d'importance (le prétraitement
met tout à la même échelle), le **sens** et la **forme** en ont.

## Les gestes (vue de dessus, l'avant de la pièce est en haut)

| Nom (dossier) | Geste | Esquisse | Déplacement associé (valeur de départ) |
|---------------|-------|----------|-----------------------------------------|
| `avancer` | un trait droit vers l'avant | `^` : du bas vers le haut | avancer de 0,5 m |
| `reculer` | un trait droit vers soi | `v` : du haut vers le bas | reculer de 0,5 m |
| `tourner_gauche` | un arc d'environ un quart de cercle qui part vers l'avant et s'incurve vers la gauche | `(` en montant | tourner de 30 degrés vers la gauche |
| `tourner_droite` | le même arc, en miroir, qui s'incurve vers la droite | `)` en montant | tourner de 30 degrés vers la droite |
| `demi_tour` | une épingle : aller vers l'avant, puis revenir vers soi en décalant un peu à droite (un U allongé) | `n` | tourner de 180 degrés |

Les déplacements sont des **valeurs de départ** : on les règle à l'essai au jalon 5, en regardant ce qui
est agréable (un pas trop long fait manquer les repères).

## Pourquoi ces cinq-là

- Ils suffisent pour la tâche chronométrée (aller toucher quatre repères dans l'ordre) : avancer, reculer,
  tourner des deux côtés, faire demi-tour.
- Ils sont **assez différents** pour qu'un réseau les sépare (traits opposés, arcs en miroir, une
  épingle dont le déplacement net est presque nul) et **assez proches** pour que des confusions
  intéressantes existent : `tourner_gauche` et `tourner_droite` sont images l'un de l'autre,
  `avancer` est la première moitié de `demi_tour`. Ces confusions sont ce que l'étude doit mesurer.
- Ils sont faisables à la souris **et** avec une vraie manette : aucun ne demande d'orientation.

## Le « pas de geste »

Il n'y a pas de sixième geste enregistré pour « n'importe quoi ». Un tracé trop court, trop long ou dont
la reconnaissance est incertaine est **rejeté** : rien ne bouge. Les règles de rejet sont :

- à l'entrée (prétraitement) : moins de 5 échantillons, valeur non finie, temps qui ne croît pas, tracé
  de moins de 5 cm ;
- à la sortie (réseau, jalon 5) : confiance du meilleur geste sous un seuil choisi sur des données réelles.

Le plan d'évaluation (`docs/plan-evaluation.md`) dit comment le seuil se choisit et se mesure.
