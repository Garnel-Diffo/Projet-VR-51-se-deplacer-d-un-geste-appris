# Décisions

Au moins une décision par semaine. Pour chacune : le problème, deux options, le choix, la raison.
Les décisions « proposées » ne sont pas encore validées par les deux membres : leur état est écrit.

## S1 (30 novembre - 6 décembre 2026)

### D1. D'où vient la trajectoire du geste ? (prise le 6 décembre, A)

**Problème.** Le geste se trace « avec la manette ». Le simulateur du module NKXR doit donc fournir
la trajectoire de la main.

**Options.**
- **A. Lire les poses de main du simulateur** (actions de pose visée et de poignée d'OpenXR).
- **B. Une manette virtuelle de l'application**, pilotée par les déplacements bruts de la souris,
  derrière une interface `Manette` qu'un vrai contrôleur pourra remplacer plus tard.

**Choix : B.**

**Raison.** Dans `NkXrSimulatorBackend.cpp`, la pose de chaque main est la pose de la **tête
composée avec un décalage fixe** (visée : 18 cm sur le côté, 25 cm plus bas, 40 cm devant). Elle n'a
donc pas de trajectoire propre : tracer un trait avec la main reviendrait à tourner la tête, et le
trait ne serait pas celui qu'on a voulu. Avec B, la trajectoire est celle qu'on trace, la tête reste
figée pendant le geste, et l'application tourne sans casque comme le cadre l'exige.
**Limite connue.** B n'a pas été essayé avec le simulateur ouvert en même temps : il faut vérifier au
jalon S2 que l'application peut lire les déplacements bruts de la souris pendant que NKXR les lit
aussi. Si ce n'est pas possible, on revient à une variante de A ou à une lecture des flèches. Rien
dans les données ne dépend de ce choix : une trace est un tableau de positions horodatées.
**Vérifié le 11 décembre (A), le choix B tient.** Le mode `salle souris` s'abonne aux déplacements
bruts de la souris (`NkMouseRawEvent`) comme le fera la manette virtuelle, s'envoie 40 déplacements
connus et compare : l'application reçoit exactement ce qui est envoyé, et la tête du simulateur
tourne exactement de ce que prévoit sa sensibilité (chiffres dans `MESURES.md`). Le système
d'événements du moteur garde une liste de lecteurs par type d'événement : les deux lecteurs
reçoivent chaque déplacement. **Ce que l'essai a montré en plus** : la tête tourne aussi pendant le
tracé, et le simulateur n'offre aucun réglage pour l'arrêter en cours de session (`poseFixed` ne se
choisit qu'à la création). « La tête reste figée pendant le geste » n'est donc pas acquis. Comme
l'application reçoit les mêmes déplacements que le simulateur, elle peut annuler cette rotation
pendant le tracé (pour le lacet, en faisant tourner le corps en sens inverse autour de la tête) ;
la façon de le faire, tangage compris, sera décidée en S3 avec l'enregistreur de gestes.

### D2. Quel déplacement de référence pour l'étude ? (proposée le 6 décembre par A, validée par B le 10 décembre)

**Problème.** L'étude compare deux modes de déplacement sur une tâche chronométrée (aller toucher
quatre repères). Le mode appris est celui du sujet ; il faut choisir l'autre, et dire pourquoi.
Le confort compte autant que la vitesse.

**Options.**
- **A. Déplacement continu aux touches** (l'action de déplacement du simulateur).
- **B. Téléportation** vers un point visé.

**Choix proposé : A.**

**Raison.** C'est le déplacement que le simulateur fournit déjà (flèches), donc la référence ne coûte
aucune ligne de code qui pourrait la rendre meilleure ou pire que prévu. La téléportation demande de
viser un point avec la manette virtuelle, c'est-à-dire du code qui n'est pas dans le sujet.
**Ce qu'on ne peut pas dire.** Le cadre demande d'argumenter le confort. Sans casque, nous ne
mesurons pas l'inconfort en réalité virtuelle (le mouvement continu en est une cause connue). Nous
mesurons le temps et les erreurs, et nous le disons dans l'étude : le confort en casque n'est pas
testé. Si une personne ressent une gêne devant l'écran, elle est notée dans le protocole.

### D3. Un seul prétraitement, écrit deux fois, comparé par un test (prise le 6 décembre, A)

**Problème.** Le réseau est entraîné en Python et son passage avant est en C++ : si les deux
prétraitent la trace différemment, le réseau reçoit en jeu des entrées qu'il n'a jamais vues.

**Options.**
- **A. Un prétraitement par langage**, écrits pareil, avec un test qui compare les sorties.
- **B. Prétraiter seulement en C++** et faire lire à Python les vecteurs déjà calculés.

**Choix : A.**

**Raison.** B oblige à compiler du C++ pour entraîner ou changer un paramètre, ce qui ralentit le
binôme qui travaille en Python. Avec A, la parité est une propriété testée (tolérance 1e-9, voir
`MESURES.md` pour l'écart mesuré), et un écart la ferait échouer.
**Ce qui reste à faire.** Le cadre demande de ne pas utiliser la bibliothèque standard là où le
moteur a l'équivalent. Le prétraitement C++ actuel est volontairement autonome (testable sans le
kit) et utilise la bibliothèque standard. Avant son intégration dans l'application (S4), il est à
reprendre avec les types du moteur pour les tableaux et les mathématiques, le test de parité restant
le garde-fou. Le test, lui, peut rester en bibliothèque standard.

### D4. Format des données : un fichier texte par essai (prise le 6 décembre, A)

**Problème.** Les enregistrements bruts doivent être dans le dépôt, lisibles par les deux outils
(Python et C++) et relus à la main.

**Options.**
- **A. Un CSV par essai** (`t_ms,x_m,y_m,z_m`), un tableau `personnes.csv` pour les métadonnées.
- **B. Un seul gros fichier binaire** (tableau NumPy).

**Choix : A.**

**Raison.** Un essai fait quelques centaines d'octets : 5 gestes x 10 personnes x 50 essais = 2500
fichiers, qui restent petits et se comparent dans un `diff`. Le texte permet au validateur de dire
« ligne 12 : temps non croissant » et à n'importe quel membre d'ouvrir une trace. Le dépôt n'a pas de
fichier lourd (les photos et la vidéo vont dans la release).

## S2 (7 - 13 décembre 2026)

### D5. Tourner aux flèches : en continu, ou par pas de 30 degrés ? (prise le 11 décembre, A)

**Problème.** Le déplacement aux touches (mode C de l'étude, D2) doit aussi faire tourner, pour aller
d'un repère à l'autre. Le cadre demande d'argumenter le confort autant que la vitesse.

**Options.**
- **A. Rotation continue** tant que la flèche gauche ou droite est tenue, à vitesse constante.
- **B. Rotation par pas** : un appui fait tourner d'un coup de 30 degrés, autour de la tête.

**Choix : B.**

**Raison.** Le cours le dit : la gêne vient d'un mouvement que les yeux voient et que l'oreille
interne ne sent pas. Une rotation continue de toute la vue en est le cas le plus fort ; un pas
instantané ne montre aucun mouvement. Le pas fait le même angle que les gestes `tourner_gauche` et
`tourner_droite` (`docs/gestes.md`) : l'étude compare la façon de commander (une touche ou un geste),
pas deux angles différents. Le pas tourne autour de la tête : la tête reste au même point de la
pièce, seule la vue tourne (sinon un pas de 30 degrés ferait aussi glisser la personne de côté).
L'avance reste continue, comme D2 l'a choisi, à 1,4 m/s, la marche courante d'un adulte. Les touches
ZQSD du simulateur, qui imitent la marche réelle dans la zone de jeu, sont coupées dans le programme
(`moveSpeed = 0`) : le seul déplacement est celui qu'on étudie, et il ne fait jamais sortir de la
pièce (la tête s'arrête à 20 cm des murs).
**Limite.** Sans casque, on ne mesure pas l'inconfort en réalité virtuelle (voir D2) : ce choix suit
le principe du cours, pas une mesure de l'équipe. La vitesse et le pas sont des valeurs de départ,
réglées à l'essai comme celles des gestes.

### D6. Où se pose un objet relâché ? (prise le 11 décembre, A)

**Problème.** Le cadre demande des objets qu'on saisit, pose et déplace pour réaménager la pièce.
Sans règle, un objet relâché reste en l'air, entre dans un mur ou dans un autre meuble.

**Options.**
- **A. Une simulation physique** : l'objet tombe, bute contre les autres, glisse.
- **B. Des règles simples, testées** : l'objet se pose sur le sol, ou sur le dessus d'un objet si son
  empreinte y tient entièrement ; deux objets ne se traversent jamais ; relâché à une place
  interdite, il revient à la dernière place permise qu'il a traversée ; ce qui est posé sur un objet
  le suit quand on le déplace.

**Choix : B.**

**Raison.** Le kit du moteur n'a pas de module de physique, et en écrire un pour cinq meubles serait
du code hors du sujet. Les règles B donnent toujours une pièce possible (le programme vérifie la
disposition au chargement), se testent sans le kit (`tests/cpp/test_objets.cpp`) et se disent en
une phrase à la personne servie. Pendant qu'on le tient, l'objet devient rouge là où il ne peut pas
être posé : on le voit avant de lâcher.
**Précision du 13 décembre.** Seuls les tables, les armoires et les boîtes ont un dessus où poser. Le
scénario sur la maquette posait une unité centrale « sur » une chaise, c'est-à-dire en l'air à la
hauteur du haut du dossier : le haut de la boîte d'une chaise ou d'un écran n'est pas un dessus.

**Limite.** Une chaise ne se glisse pas sous une table (leurs boîtes se traverseraient), et un objet
posé à cheval sur deux autres n'est porté par aucun. Si l'essai de la personne servie montre que ça
gêne, on comparera les formes des modèles au lieu de leurs boîtes.

### D7. Les modèles des objets : téléchargés, ou fabriqués d'après nos mesures ? (prise le 11 décembre, A)

**Problème.** Le cadre exige des objets chargés depuis des fichiers, dans une scène juste à 2 cm près.

**Options.**
- **A. Des modèles 3D téléchargés**, remis à l'échelle de nos meubles.
- **B. Des modèles `.obj` fabriqués par un outil de l'équipe** (`outils/modeler_objets.py`) à partir
  des dimensions hors tout mesurées : plateau et pieds, assise et dossier, dalle et pied d'écran.

**Choix : B.**

**Raison.** Un modèle téléchargé n'a pas les proportions de nos meubles : il faudrait le déformer pour
qu'il tienne dans nos cotes, et sa licence serait à vérifier et à citer. Avec B, chaque modèle tient
exactement dans sa boîte mesurée (test Python), le programme le vérifie encore au chargement (au-delà
de 2 cm d'écart, il refuse de démarrer), et une nouvelle mesure se reporte en relançant l'outil. Le
fichier passe par le chargeur OBJ du moteur (`LoadOBJ`), comme le ferait un modèle téléchargé.
**Limite.** Les modèles sont faits de pavés : la pièce est juste en dimensions, pas en détails. Les
proportions internes (épaisseur d'un plateau, hauteur d'une assise) sont des choix écrits dans
l'outil, pas des mesures.

### D8. Que montrer tant que la salle n'est pas mesurée ? (prise le 13 décembre, A)

**Problème.** À la fin du jalon S2, la salle n'est pas relevée au mètre ruban. Le programme refuse de
démarrer sans hauteur sous plafond ni objets : les cinq objets saisis et posés et le déplacement ne
peuvent pas être montrés.

**Options.**
- **A. Écrire des valeurs estimées dans `donnees/piece/`**, avec un commentaire qui le dit.
- **B. Un dossier à part, `donnees/maquette/`**, choisi par `salle --piece donnees/maquette`.

**Choix : B.**

**Raison.** `donnees/piece/` et `docs/PIECE.md` sont la référence de la pièce réelle : y mettre des
valeurs estimées, même commentées, finirait par les faire prendre pour des mesures, et l'écart à
2 cm près du cadre serait calculé contre elles. Avec B, le programme et les tests tournent sur une
salle vraisemblable, qui se dit maquette dans chaque fichier et à l'écran (le nom du dossier est dans
le titre de la fenêtre), et la pièce mesurée la remplacera sans toucher au code.
**Limite.** La maquette ne remplit pas l'exigence du cadre : une pièce réelle mesurée par l'équipe,
et une scène fidèle à 2 cm près. Les mesures restent à faire.

### D9. En attendant le ruban, une salle inventée ou une estimation d'après photos ? (prise le 13 décembre, A)

**Problème.** La maquette (D8) ne ressemble pas à la salle : 14 objets à des places quelconques,
alors que la salle a deux rangées de huit places, face à face, et des postes le long des murs. Elle
n'est pas relevée au ruban, mais nous en avons des photos.

**Options.**
- **A. Garder la seule maquette** jusqu'au relevé.
- **B. Ajouter une salle estimée d'après les photos**, dans un troisième dossier
  (`donnees/releve_photos/`), avec l'incertitude de chaque valeur.

**Choix : B.**

**Raison.** La disposition réelle commande la suite : la place pour se déplacer entre les rangées, la
position du panneau (S3), les repères de l'étude. Le carrelage, visible sur les photos, donne une
échelle. Le dossier est à part, et `donnees/piece/` reste réservé aux mesures au ruban. Pour que la
scène ressemble à la salle, trois formes s'ajoutent à l'outil de modèles (D7) : `bureau`,
`ordinateur` et `fauteuil` ; des objets identiques partagent un même fichier de modèle.

**Limite.** Ce n'est pas un relevé : les incertitudes vont de 3 cm (hauteur des bureaux) à 1,5 m
(longueur de la pièce). L'exigence du cadre, à 2 cm près, n'est pas remplie par ce dossier. La scène
pleine coûte aussi plus cher à dessiner (`MESURES.md`).

## S3 (14 - 20 décembre 2026)

### D10. Le texte du panneau : le texte du moteur, ou notre police dessinée en carrés ? (prise le 18 décembre, A)

**Problème.** Le cadre demande un panneau **lisible dans l'espace**. « Lisible » doit se vérifier : à
quelle distance, avec quelle taille de lettre, et sur quelle image.

**Options.**
- **A. Le texte du moteur** (`NKFont`), qui dessine des lettres rasterisées dans une texture.
- **B. Notre propre police de 5 x 7 cellules**, dont chaque cellule allumée est un carré de la scène,
  à une taille en mètres (`src/interface/police.cpp`, `panneau.cpp`).

**Choix : B.**

**Raison.** Avec B, la hauteur d'une lettre est une donnée du fichier (`panneaux.csv`, en mètres) et
le nombre de pixels qu'elle occupe se calcule : (taille / profondeur) x focale. On peut alors **prédire**
où chaque cellule tombe dans l'image, **le mesurer** sur une capture (`outils/mesurer_panneau.py`) et
donner une portée. Avec A, le flou et le filtrage de la texture ne sont pas à nous, et nous n'avons pas
mesuré ce qu'ils donnent à 1 pixel par cellule. Le panneau reste un objet de la pièce à l'échelle 1,
orienté et posé comme un autre.

**Critère de lisibilité : au moins 1,5 pixel par cellule** (capitale de 10,5 pixels dans l'image d'un
œil de 640 pixels). Mesuré le 18 décembre sur cinq tailles de lettre et trois distances : le centre de
chaque cellule est relu à 100 % dès 1,0 pixel par cellule, 97 % à 0,9, 86 % à 0,74 (`MESURES.md`). Le
critère laisse donc 50 % de marge sur ce que lit un programme ; il ne dit rien de la lecture d'une
personne, à vérifier dans l'étude.

**Ce que la mesure a corrigé.** (1) Notre premier panneau de commandes flottait dans l'allée : sur la
capture il cachait le tableau et se traversait en marchant ; il est maintenant sur le mur de droite.
(2) Le panneau posé à 5 cm du tableau de la salle estimée était à moitié caché : le tableau sort du mur
de 5,5 cm (2 cm plus 0,5 mm par rang dans `murs.csv`, pour qu'un élément écrit après un autre passe
devant). Le programme refuse maintenant un panneau qui traverse un élément mural.

**Limite.** Capitales seulement, 5 x 7 cellules, un alphabet fini (le programme refuse un caractère
qu'il ne sait pas dessiner). Un texte long coûte des rectangles : 454 pour le panneau de commandes.

### D11. Le son placé : le moteur audio du kit, ou notre propre mélange ? (prise le 18 décembre, A)

**Problème.** Le cadre demande un son placé dans la pièce. Sans casque ni personne à l'écoute, comment
savoir qu'il est « placé » ?

**Options.**
- **A. Calculer nous-mêmes** les niveaux gauche et droite et écrire les échantillons.
- **B. Une source 3D du moteur audio du kit** (`AudioEngine`), avec la position de l'auditeur mise à
  jour à chaque image depuis la tête du simulateur.

**Choix : B**, avec un modèle écrit à part (`src/interface/son.cpp`) pour savoir ce qu'on doit entendre.

**Raison.** Le cadre demande les outils du moteur là où il a l'équivalent (voir D3). Pour ne pas
le croire sur parole, le moteur sait rendre son mélange dans un tampon sans sortie sonore (pilote
`Null`) : `salle son` y place l'auditeur à 24 endroits autour de la source et **compare ce que le
moteur produit au modèle**. Résultats dans `MESURES.md` : le côté est juste, le niveau décroît avec la
distance, le silence tombe à la distance maximale ; mais le niveau s'écarte du modèle jusqu'à 8 %.

**Limite.** Le moteur ne distingue pas devant et derrière (une source derrière sonne à 90 degrés de
côté), et personne n'a écouté la sortie réelle : la mesure porte sur le rendu en tampon du même moteur.
Le filtre de tête (HRTF) n'avait pas été essayé : voir D15 (S4).

## S4 (21 - 27 décembre 2026)

### D12. Comment mesurer le coût de la stéréo ? (prise le 26 décembre, A)

**Problème.** Le cadre demande « le coût de la stéréo mesuré » : combien coûtent deux yeux de plus qu'un.
Les mesures de S2 et S3 (`salle releve`, 4 images par seconde imposées) donnaient jusqu'à 1,7 fois
d'écart d'un passage à l'autre pour la **même** scène : comparer deux passages, l'un en stéréo et l'autre
avec un seul œil, aurait mesuré l'état de la carte graphique, pas la stéréo.

**Options.**
- **A. Deux programmes ou deux passages** : un en stéréo, un en mono, comparés.
- **B. Plusieurs conditions dans le même processus**, en alternance par petits blocs de trames, l'ordre
  des conditions inversé un tour sur deux (`salle cout`) : deux yeux contre un œil, scène entière contre
  image vide, salle boîte par boîte contre fusionnée (D13).

**Choix : B.**

**Raison.** Dans un même processus, les deux conditions voient la même carte dans le même état ; en
alternant par blocs de 12 trames, une dérive lente (échauffement) touche les deux de la même façon, et
l'ordre inversé un tour sur deux annule ce qui reste. On sépare aussi le coût fixe d'une image vide du
dessin de la scène. Les images s'enchaînent sans cadence imposée (`--cadence 0`) : à 4 images par seconde
la carte se repose entre deux images, ce qui donnait 78,5 ms de GPU là où elle donne 39 ms occupée
en permanence, plus proche de ce que demande un casque.

**Résultat** (`MESURES.md`) : deux yeux coûtent **2,00 fois** un œil (1,97 à 2,05 selon le tour ; 1,98 et
2,04 sur deux autres passages ; 2,00 sur la maquette), soit environ +20 ms de GPU sur 39 ; le dessin de la
scène est 94 % du temps.

**Limite.** Une seule machine (A) ; le **temps absolu** d'un processus à l'autre varie encore (39,3 puis 45,4
puis 40,7 ms pour la même salle), seul le rapport entre conditions est protégé ; la mesure est celle du GPU
(requêtes de minutage DirectX 11), pas le délai de bout en bout.

### D13. Quelle optimisation ? Fusionner la salle fixe (prise le 26 décembre, A)

**Problème.** La salle fixe est dessinée par **212 boîtes** (murs, joints du carrelage, éléments muraux,
mètre virtuel), chacune soumise séparément pour chaque œil : 424 appels de dessin par image avant même
les objets. Le programme enregistrait 4,9 ms de graphe de dessin sur 9,7 ms de CPU.

**Options.**
- **A. Dessin instancié** (`SubmitInstanced` du moteur, 128 instances au plus par appel) : un appel par
  groupe, mais une teinte par instance et une limite de 128 à gérer.
- **B. Fusionner au chargement** les boîtes de même teinte en un seul maillage (`src/piece/salle_fixe.hpp`,
  `boites.hpp`, sans le moteur donc testables) : **31 maillages** au lieu de 212 boîtes, les mêmes 2 544
  triangles.
- **C. Ne rien changer** : le moteur élimine déjà ce qui est hors du champ de vue (`aabb` de chaque appel).

**Choix : B.** Raison : la salle ne bouge pas, la teinte est un réglage de l'appel de dessin (une teinte
par maillage suffit), et le gain ne dépend d'aucune limite d'instances. Les objets (140), qui peuvent
être saisis et déplacés, restent dessinés un par un.

**Vérifié, pas seulement supposé.** (1) `tests/cpp/test_boites.cpp` (48 contrôles) : rien de perdu, même
aire, chaque boîte à sa place. (2) Comparaison d'image : 7 pixels sur 921 600 diffèrent de plus de 16
niveaux. (3) Elle a trouvé un vrai défaut de ma première version : les triangles étaient dans le sens
inverse de celui du moteur (la face avant est celle vue **dans le sens des aiguilles d'une montre**,
constaté par un plafond blanc et un sol sombre), corrigé et testé.

**Résultat** (`MESURES.md`) : le CPU de l'image stéréo passe de **9,7 à 5,8 ms, de 19,6 à 10,1 et de 17,4
à 9,0** (de -39 % à -49 %), l'enregistrement du graphe de dessin est divisé par 2 environ ; **le GPU ne
bouge pas** (39,3 contre 39,2 ms).

**Limite, dite sans détour.** Cette optimisation n'avance pas vers les 13,9 ms de GPU qu'il faudrait pour 72
images par seconde : elle libère du CPU. Le GPU est le goulot (voir D14).

### D14. Que faire du temps GPU ? (prise le 26 décembre, A)

**Problème.** Après D13, il reste 39 ms de GPU pour 13,9 ms de budget. Qu'est-ce qui le fait baisser ?

**Options essayées** (`MESURES.md`, un processus chacune, `salle cout`) : les ombres, les particules et
l'animation, l'éclairage direct simple, deux préréglages de qualité, l'éclairage ambiant, l'image
intermédiaire en 8 bits, la réception des ombres par les surfaces : **aucun ne change le GPU** (38,6 à
39,7 ms) ; un préréglage est même plus lent (44,3 ms). Retirer les 140 objets fait gagner 30 %.
Dessiner une image plus petite est la seule action qui compte : -33 % à 70 % de la taille, -67 % à 50 %.

**Choix : ne rien changer au réglage par défaut** (la taille d'image recommandée par le système, 100 %),
et garder `--echelle` comme outil de mesure.

**Raison.** À 70 %, le texte du panneau `etat` vu depuis l'entrée tombe à 1,19 pixel par cellule : encore
lu à 100 % par le programme, mais sous les 1,5 pixel que D10 s'est donnés ; à 50 % il se défait (0,85 pixel,
95 % lu). Gagner du GPU en perdant la lisibilité que nous avons mesurée en S3 serait défaire D10. Une vraie
réponse demande de grossir le texte des panneaux en même temps que de réduire l'image (une lettre de 20 cm
à 28 cm pour garder 1,7 pixel à 70 %), donc de refaire la mise en page de `etat` ; c'est à décider avec
l'étude (S5), où on saura si un casque réel change ce critère.

**Limite.** Les tailles n'ont été mesurées qu'une fois proprement : les répétitions suivantes sont tombées
dans un état de la carte instable (52 à 121 ms pour la même taille de 100 %) et sont écartées
(`docs/releves/s4/perturbes/`). Les valeurs de -33 % et -67 % sont donc des ordres de grandeur.

### D15. Le filtre de tête (HRTF) : essayé et comparé (prise le 26 décembre, A)

**Problème.** L'encadrant a demandé d'essayer le filtre de tête et de comparer : S3 ne l'avait pas fait.

**Options.**
- **A. Niveaux gauche et droite seulement** (S3, D11) : le moteur règle le niveau de chaque oreille.
- **B. Le filtre synthétique du moteur tel quel** (`--hrtf`) : retard et ombre de la tête sphérique.
- **C. Le même, avec la tête prise en compte de notre côté** (`--hrtf-tete`).

**Ce que la mesure a trouvé** (`MESURES.md`, mêmes 24 positions que D11, plus le retard entre oreilles).
1. **B est faux pour un casque** : le moteur calcule l'azimut du filtre dans le repère du **monde** et ignore
   l'orientation de l'auditeur (source publique `NkAudioEngineCore.cpp`, `atan2(dx, -dz)`). Quand on
   tourne la tête sur place, les deux oreilles reçoivent la même chose : le côté est juste dans 6
   positions sur 14, contre 14 sur 14 sans filtre. Le même défaut sur les deux salles.
2. **C le corrige** : l'auditeur du moteur reste à l'origine, tourné vers -z, et chaque source est placée
   dans le repère de la tête (`DansLeRepereDeLaTete`, testé). Côté juste : 14 sur 14.
3. **Ce que le filtre ajoute** : un retard entre les oreilles (39 à 40 échantillons, 0,83 ms, à 90
   degrés) et une oreille opposée qui n'est pas muette (7 dB plus bas environ).

**Choix : A reste le réglage par défaut de `salle jouer` ; C est disponible** (`--hrtf-tete`) et à
essayer par des personnes à l'écoute en S5.

**Raison.** A est vérifié dans tous ses chiffres (14 sur 14, 8 % d'écart de niveau) et ne dépend d'aucun
défaut connu. C est mesuré correct sur ce qu'un programme peut mesurer, mais **personne n'a écouté** : on ne
sait pas s'il est mieux perçu, et son retard dépasse de 27 % celui d'une tête de 8,75 cm (cause non
vérifiée). Ne pas le mettre par défaut sur la foi d'une mesure que l'oreille n'a pas confirmée.

**Limite.** Seul le jeu synthétique du moteur (tête sphérique, sans pavillon) a été essayé, pas un jeu mesuré
(`.nkhrtf`) : il ne donne pas de repère devant/derrière, comme attendu. Le retard est mesuré sur un ton
pur, donc à une période près. Le défaut B est à signaler au moteur : il se corrige là-bas en faisant
tourner `dx` et `dz` par l'orientation de l'auditeur avant `atan2`.

### D16. Optimiser `evaluer_lopo` sans changer le résultat (prise le 27 décembre, B)

**Problème.** Sur 15 personnes synthétiques (5 gestes, 10 essais par geste, soit 750 essais), `evaluer_lopo` prenait **15 307,09 ms** (médiane de 5 passages). Le profilage (`cProfile`) montre que **525 000 appels** à `distance_carree` représentent **36,397 s sur 37,325 s** (97,5 % du temps total).

**Options.**
- **A. Introduire `numpy` ou un cache de distances** : ajouterait une dépendance externe ou compliquerait la gestion mémoire.
- **B. Calcul en ligne avec arrêt anticipé (*branch-and-bound*)** : intégrer la boucle de distance dans `predire_plus_proche_voisin` et interrompre l'accumulation dès que `total >= meilleure_dist`.

**Choix : B.**

**Raison.** Chaque terme `(a - b) * (a - b)` étant positif ou nul, la somme partielle est monotone croissante : s'arrêter dès qu'elle atteint `meilleure_dist` donne exactement le même plus proche voisin (vérifié par un test unitaire dédié), tout en supprimant 525 000 appels de fonction et en divisant le temps médian par **1,81** (**8 466,81 ms** après contre **15 307,09 ms** avant).

**Limite.** L'optimisation reste en Python pur ; avec un jeu de données beaucoup plus grand (plusieurs milliers d'essais), il faudra envisager une matrice de distances précalculée ou un passage en C++.
