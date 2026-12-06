# src/piece : la pièce, la tête et les deux yeux

Responsable : A (voir `EQUIPE.md`).

Ce dossier contiendra l'application de l'objectif S1 du cadre : **la pièce vide aux cotes de
`docs/PIECE.md`, la tête et les deux yeux dans le simulateur NKXR, et la mesure du temps d'image**.

## Ce qui est exigé

- La scène reproduit les cotes à 2 cm près ; un mètre virtuel posé dans la scène le montre.
- Tête et deux yeux : écart interpupillaire réglable (`NK_XR_SIM_IPD` côté simulateur, réglage dans
  l'application), projection propre à chaque œil.
- Temps d'image mesuré, par chaque membre sur sa machine ; prédiction de pose active puis inactive,
  comparées. Les chiffres vont dans `MESURES.md`.

## État

**Rien n'est livré ici au jalon S1.** Les cotes de la pièce ne sont pas encore dans
`docs/PIECE.md`, et l'application n'est pas écrite : aucune dimension n'est fixée dans le code
tant que la mesure au mètre ruban n'est pas faite. Le programme lira les cotes dans un fichier de
données, pas dans des constantes.

## Construire

Le kit du moteur n'est pas dans le dépôt (voir `README.md`). Les instructions de construction de
l'application seront ajoutées dans ce fichier avec le premier programme.
