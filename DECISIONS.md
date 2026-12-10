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
