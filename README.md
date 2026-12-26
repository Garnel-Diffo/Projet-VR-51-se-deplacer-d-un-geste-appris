# VR-51 : se déplacer d'un geste appris

Projet de réalité virtuelle en binôme (ANI-IA-5089, ENSPY) : la **salle du club d'informatique**,
rebâtie à l'échelle 1 d'après nos mesures, dans le **simulateur NKXR sans casque**.
On n'y avance plus avec des boutons : on **trace un geste avec la manette** (un trait pour avancer,
un arc pour tourner), reconnu par un réseau **entraîné en Python** dont le **passage avant est en C++**.
Pour la personne qui anime le club et veut faire essayer la réalité virtuelle à des débutants ; la
question mesurée : un réseau reconnaît-il les gestes d'une personne qu'il n'a jamais vue ?

Un geste mal reconnu **ne déplace rien**, plutôt qu'un déplacement faux.

## Où en est le projet (jalon 4 sur 6)

| Jalon | Objectif du cadre | Notre part du sujet | État |
|-------|-------------------|---------------------|------|
| S1 (30 nov. - 6 déc.) | `docs/PIECE.md` ; pièce vide aux cotes ; tête et deux yeux ; temps d'image par membre | prétraitement des traces Python et C++ identique et testé, protocole | prétraitement fait et testé ; pièce, deux yeux et temps d'image livrés en retard, avec S2 (le temps d'image de B reste à mesurer) |
| S2 (7 - 13 déc.) | cinq objets chargés, saisis, posés ; déplacement ; protocole de l'étude | déplacement classique, manette virtuelle vérifiée | programme `salle` (objets, saisie, pose, déplacement) sur la maquette et sur la salle estimée d'après photos, protocole (`docs/protocole-etude.md`), vérification de la souris brute (D1) ; mesures de la salle au ruban à faire |
| S3 (14 - 20 déc.) | panneau lisible, son placé | enregistreur de gestes, essai à blanc | panneaux de texte et son placé faits et mesurés sur la maquette et la salle estimée (positions estimées, `src/interface/`, D10 et D11) ; enregistreur de gestes et essai à blanc : pas encore |
| S4 (21 - 27 déc.) | coût de la stéréo, une optimisation mesurée | collecte, entraînement, passage avant C++ | coût de la stéréo mesuré (deux yeux = 2,00 fois un œil, `salle cout`, D12) ; salle fixe fusionnée : CPU de l'image divisé par 2, GPU inchangé, 39 ms contre 13,9 ms voulus (D13, D14) ; filtre de tête essayé : défaut du moteur trouvé et contourné (D15) ; panneau « reconnaissance » prêt à recevoir l'évaluation de B ; la mesure sur la machine de B, la collecte, l'entraînement et le passage avant C++ : pas encore |
| S5 (28 déc. - 3 janv.) | la pièce se garde et se recharge ; passation de l'étude | rejet, délai mesuré, passation | à faire |
| S6 (4 - 10 janv.) | paquet, essai de la personne servie, vidéo, rapport, `v1.0` | étude finale | à faire |

**La salle n'est pas encore mesurée au mètre ruban.** En attendant, le programme se montre sur la
**salle estimée d'après des photos** ([`donnees/releve_photos/`](donnees/releve_photos/README.md),
décision D9), qui reproduit sa disposition : deux rangées de huit places face à face et les postes le
long des murs. La maquette d'essai ([`donnees/maquette/`](donnees/maquette/README.md), D8) reste là
pour les essais. Aucune des deux ne compte comme des cotes : les mesures iront dans `donnees/piece/`
et `docs/PIECE.md`.

![La salle estimée, vue depuis la porte (œil gauche et œil droit)](docs/images/releve_vue_depuis_la_porte.png)

**Aucune donnée de personne n'a encore été enregistrée** et aucun chiffre de reconnaissance n'est
annoncé. Les seuls chiffres du dépôt sont dans [`MESURES.md`](MESURES.md), avec leur machine, leur
méthode et leur date.

## Construire et lancer

### Les tests (sans le kit du moteur)

Python 3 (testé avec 3.12, bibliothèque standard seulement pour l'instant). Pour le test C++ : un
compilateur C++17 (`clang++`, `g++`) ou `python -m pip install ziglang`.

```
python outils/lancer_les_tests.py --exiger-cpp
```

Le script lance les tests Python, puis compile et lance les tests C++ : le prétraitement (le même
vecteur que Python, à `1e-9` près, voir `docs/architecture.md`), les cotes, le déplacement, les
objets (saisie, pose, supports), les panneaux de texte (police, mise en page, lisibilité), le modèle
du son placé (et le repère de la tête) et les boîtes de la salle fusionnées (rien de perdu, même aire,
bon sens des triangles). Aucun de ces tests n'a besoin du kit du moteur.
Sans `--exiger-cpp`, l'absence de compilateur est signalée « NON TESTÉ » (ni succès, ni échec).

### L'application dans le simulateur

Le programme `salle` (Windows, DirectX 11, simulateur NKXR sans casque) se construit contre le kit
par `outils/construire.sh` (Git Bash) :

```
KIT=<dossier du kit R3D> NKXR=<Kernel/Runtime/NKXR/src du moteur> EXT=<en-têtes openxr/ et vulkan/> \
SORTIE=<dossier hors du dépôt>/salle.exe bash outils/construire.sh
```

Puis, depuis le dossier qui contient `Resources/` (les nuanceurs du kit) :

```
salle jouer --depot <racine du dépôt> --piece donnees/releve_photos --depuis 3.65,-0.35,0
```

`--piece donnees/releve_photos` : la salle estimée d'après photos (`donnees/maquette` : la petite
maquette d'essai). Sans `--piece`, le programme lit la pièce
mesurée (`donnees/piece/`) et refuse de démarrer tant qu'une cote manque.

Souris : regarder. Flèches : avancer, reculer, tourner de 30 degrés. Clic droit tenu : saisir l'objet
visé, le déplacer ; J et L : le faire pivoter ; relâcher : le poser. Échap : quitter.
Le panneau des commandes est sur le mur de droite (tourner de 3 pas vers la droite pour le lire), celui
du fond sur le tableau ; la balise sonore pulse à côté du tableau. `--sans-panneaux` et `--sans-son` les
retirent.
Les autres modes (capture, relevé du temps d'image, **coût de la stéréo** `salle cout`, scénario du
jalon, vérification de la souris brute, mesure du son placé, avec ou sans filtre de tête) et les
vérifications faites sont dans [`src/piece/README.md`](src/piece/README.md).

### Le kit du moteur (version)

- Kit R3D du cours **daté du 22 octobre 2026** (NKRHI, NKRenderer, fenêtre, événements, mathématiques).
- Module **NKXR** (simulateur) : sources du dépôt public Rihen-Universe/Nkentseu, branche `main`,
  consultées le **2 décembre 2026**.
- Construit par l'outil de construction du moteur. **Le kit n'est pas dans ce dépôt** (il n'est pas
  redistribuable) : chaque membre l'installe depuis la page « Nkentseu Kits » du site du cours.

## Vidéo et release

Vidéo de 3 à 5 minutes et release `v1.0` : à venir au jalon S6 (lien ajouté ici). Les photos de la
pièce et la vidéo sont dans la release, pas dans l'historique.

## Plan du dépôt

```
README.md        ce fichier
EQUIPE.md        les modules et leur responsable
DECISIONS.md     une décision par semaine au moins : problème, deux options, choix, raison
MESURES.md       chaque chiffre avec sa machine, sa méthode, sa date
CREDITS.md       ce qui ne vient pas de l'équipe
docs/            PIECE.md (plan coté), ESSAI.md, ETUDE.md, architecture, gestes, format, jalons, règles
src/piece/       le programme salle : la pièce, la tête et les deux yeux, les modes (S1, S2)
src/interaction/ déplacement, objets saisis et posés (S2) ; plus tard la sauvegarde (S5)
src/interface/   panneau de texte et son placés (S3) ; mesurés par outils/mesurer_panneau.py et `salle son`
src/geste/       prétraitement C++ des traces (et, plus tard, le réseau)
ml/              Python : constantes, prétraitement, (plus tard) entraînement et évaluation
tests/           tests Python et C++, fichiers de test synthétiques (étiquetés comme tels)
outils/          lanceur de tests, construction de salle, modèles des objets, mesure du relief et des panneaux
donnees/piece/   la pièce mesurée : cotes, catalogue des objets, disposition, modèles .obj
donnees/maquette/  la même chose aux valeurs estimées, en attendant les mesures
donnees/releve_photos/  la salle estimée d'après photos, avec l'incertitude de chaque valeur
donnees/         (plus tard) enregistrements réels de gestes, pseudonymisés
journal/         un journal de bord par membre, une entrée par semaine
```

Le rapport (`RAPPORT.md`, 6 pages) sera écrit au jalon S6.

Documents : [`docs/jalons.md`](docs/jalons.md) (plan et risques),
[`docs/PIECE.md`](docs/PIECE.md) (la pièce, à mesurer), [`docs/architecture.md`](docs/architecture.md)
(conception et constat sur le simulateur), [`docs/gestes.md`](docs/gestes.md) (les cinq gestes),
[`docs/format-donnees.md`](docs/format-donnees.md) (fichiers de données),
[`docs/regles-equipe.md`](docs/regles-equipe.md) (commits, journal, dates).

## Licence

À décider par l'équipe (aucun fichier de licence pour l'instant : tous droits réservés par défaut).
