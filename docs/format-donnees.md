# Format des données

## Un essai = un fichier CSV

Un essai est un geste tracé, de l'appui au relâchement de la gâchette. Il tient dans un fichier :

```
donnees/brutes/<personne>/<geste>/essai_<NN>.csv
```

- `<personne>` : un pseudonyme `P01`, `P02`, ... (`P01` et `P02` sont les membres de l'équipe).
- `<geste>` : l'un des cinq noms de `docs/gestes.md` (`avancer`, `reculer`, `tourner_gauche`,
  `tourner_droite`, `demi_tour`).
- `<NN>` : numéro de l'essai sur deux chiffres, de `01` à `50`.

Contenu, **exactement** cette première ligne puis une ligne par échantillon :

```
t_ms,x_m,y_m,z_m
0.000,0.000000,1.050000,0.000000
16.667,0.001200,1.050000,-0.003100
...
```

| Colonne | Sens | Unité |
|---------|------|-------|
| `t_ms` | temps depuis l'appui sur la gâchette | millisecondes (nombre décimal) |
| `x_m` | position de la main vers la droite | mètres, repère de la scène |
| `y_m` | position de la main vers le haut | mètres |
| `z_m` | position de la main vers l'arrière (l'avant est négatif) | mètres |

Règles : séparateur `,`, point décimal `.`, fins de ligne LF, texte ASCII, `t_ms` **strictement
croissant**, au moins 5 échantillons. L'enregistreur écrit une ligne par image rendue (environ 60 à 72
par seconde), donc un geste d'une seconde fait 60 à 72 lignes, soit moins de 4 Ko.

## La table des personnes

`donnees/personnes.csv`, une ligne par personne, première ligne exacte :

```
personne,main_dominante,experience_vr,dispositif,date,consentement
```

| Colonne | Valeurs permises |
|---------|------------------|
| `personne` | `P01`, `P02`, ... (deux chiffres) |
| `main_dominante` | `droite`, `gauche` |
| `experience_vr` | `aucune`, `occasionnelle`, `reguliere` |
| `dispositif` | `souris`, `pave_tactile` |
| `date` | date de la séance, `AAAA-MM-JJ` |
| `consentement` | `oui` (pas de ligne sans consentement) |

On ne garde **rien d'autre** sur les personnes : ni nom, ni âge exact, ni e-mail. Ces quelques colonnes
servent à répondre à des questions de l'étude (le dispositif change-t-il le geste ? la main dominante
aussi ?) sans identifier personne.

## Volumes attendus

5 gestes × 50 essais = 250 fichiers par personne, soit moins d'un mégaoctet. Avec l'équipe (2 personnes)
et dix autres personnes : environ 3000 fichiers et une dizaine de mégaoctets dans le dépôt. Le disque
reste petit, ce qui permet de tout garder en données brutes, comme l'exige le sujet.

## Ce que le code garantit

- `ml/pretraitement.py` (`lire_trace_csv`) refuse un fichier dont l'en-tête, les nombres ou l'ordre
  du temps ne respectent pas ce format. Le validateur de données (`outils/valider_donnees.py`) fait
  de même pour tout le dossier `donnees/` et vérifie en plus la disposition des fichiers.
- Le prétraitement refuse en plus un tracé trop court ou trop peu fourni (voir `docs/gestes.md`).
