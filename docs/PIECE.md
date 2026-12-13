# La pièce : plan coté, photos, personne servie

Ce fichier est la référence de la scène. **Chaque valeur vient d'une mesure faite par l'équipe au
mètre ruban** ; une case vide veut dire « pas encore mesuré », jamais « valeur supposée ». Tant qu'une
case de la table des cotes est vide, la scène ne l'utilise pas.

## La pièce

- Pièce : la salle du club d'informatique (sujet VR-51). Nom et lieu : _à renseigner_
- Mesurée par : _A et B, date(s)_
- Instrument : _mètre ruban, graduation au millimètre ?_ (à confirmer ; sert à l'incertitude)
- Origine et axes de la scène : _à fixer_ (proposition : origine au sol, dans le coin à gauche en
  entrant par la porte ; x vers la droite, y vers le haut, z vers l'arrière, comme le repère du
  simulateur NKXR où l'avant est -z)

## La personne servie et l'usage

- Personne servie : celle qui anime le club d'informatique. Nom (ou pseudonyme) : _à renseigner_
- Usage, en une phrase : _à écrire avec elle_ (ex. : faire essayer la réalité virtuelle à des
  débutants sans qu'ils se perdent dans les boutons)
- Accord de la personne pour l'essai et pour être filmée : _à obtenir par écrit_ (voir
  `docs/consentement.md` quand il est dans le dépôt)

## Plan coté (au moins dix cotes)

Cotes en mètres, au centimètre près ou mieux. « Photo » renvoie au nom du fichier dans la release
(les photos ne sont pas dans l'historique du dépôt).

| N° | Cote | Mesure (m) | Mesurée par | Date | Photo |
|----|------|------------|-------------|------|-------|
| 1 | Longueur de la pièce (mur le plus long) | 6,00 | A (valeur donnée par A ; à vérifier au mètre ruban avec B) | 2026-12-06 | |
| 2 | Largeur de la pièce | 6,00 | A (idem) | 2026-12-06 | |
| 3 | Hauteur sous plafond | | | | |
| 4 | Largeur de la porte | | | | |
| 5 | Hauteur de la porte | | | | |
| 6 | Position de la porte (distance au coin le plus proche) | | | | |
| 7 | Largeur d'une fenêtre | | | | |
| 8 | Hauteur de l'appui de fenêtre au sol | | | | |
| 9 | Dimensions du plus grand meuble (longueur x largeur x hauteur) | | | | |
| 10 | Hauteur du plan de travail ou de la table | | | | |
| 11 | | | | | |
| 12 | | | | | |

Pour une pièce qui n'est pas un rectangle (poteau, recoin, mur oblique), ajouter une cote par
particularité et un croquis coté.

## En attendant les mesures : la maquette

Au 13 décembre 2026, seules les deux premières cotes sont données, et pas encore vérifiées au ruban.
Le reste de la table est vide : **la pièce n'est pas mesurée**. Pour développer et montrer le
programme, une salle aux valeurs estimées est à part, dans `donnees/maquette/` (son plan et l'origine
de chaque valeur sont dans son `README.md`, décision D8). Aucune de ses valeurs n'entre dans la table
ci-dessus : une cote n'y est écrite qu'une fois mesurée.

## Croquis

_Croquis vu de dessus avec les cotes numérotées comme ci-dessus._ (image dans la release)

## Photos prises par l'équipe

Au moins une photo par mur et une du sol, prises par l'équipe. Nommage proposé :
`piece-mur-nord.jpg`, `piece-sol.jpg`, `piece-meuble-1.jpg`. Elles sont dans la release (jamais dans
`git`), listées ici :

| Fichier | Ce qu'elle montre | Prise par | Date |
|---------|-------------------|-----------|------|
| | | | |

## Vérification dans la scène (à 2 cm près)

Le cadre exige que la scène reproduise les cotes à 2 cm près, et qu'un **mètre virtuel posé dans la
scène** le montre. La vérification se fait en deux temps :

1. **Par le calcul** : un test lit les cotes ci-dessus et compare les dimensions de la scène (sommets
   des murs) à la mesure. Résultat : voir `MESURES.md`.
2. **Dans la scène** : un mètre gradué posé le long d'un mur, à la vue de la personne servie, et une
   capture montrant la même cote lue dans la scène et mesurée dans la pièce.

| N° | Cote mesurée (m) | Cote dans la scène (m) | Écart (cm) | Méthode |
|----|------------------|------------------------|------------|---------|
| | | | | |

## Les cinq objets (S2)

Cinq meubles ou objets de la pièce, chargés depuis des fichiers, qu'on saisit, pose et déplace.
Pour chacun, on mesure au mètre ruban ses **dimensions hors tout** : longueur (le plus grand côté au
sol), largeur (l'autre côté au sol), hauteur. Elles vont dans `donnees/piece/objets.csv` ; l'outil
`outils/modeler_objets.py` en fabrique le modèle `.obj` (décision D7), et le programme de la salle
refuse un modèle qui s'écarte de plus de 2 cm de ces mesures. Les modèles sont faits par l'équipe :
rien à citer dans `CREDITS.md`.

| N° | Objet (nom dans les fichiers) | Forme du modèle | Longueur x largeur x hauteur (m) | Mesuré par | Date |
|----|-------------------------------|-----------------|----------------------------------|------------|------|
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |
| 4 | | | | | |
| 5 | | | | | |

Formes de modèle possibles : `table` (plateau et quatre pieds), `chaise` (assise, dossier à
l'arrière, quatre pieds), `armoire` et `boite` (un pavé), `ecran` (pied, support et dalle). Seules les
dimensions hors tout sont des mesures ; les proportions internes sont des choix de modèle, écrits dans
l'outil.

La disposition de départ (`donnees/piece/arrangement.csv`) dit où chaque objet est posé au lancement :
c'est une proposition de l'équipe, que la personne servie réaménage, pas un relevé de la pièce.
