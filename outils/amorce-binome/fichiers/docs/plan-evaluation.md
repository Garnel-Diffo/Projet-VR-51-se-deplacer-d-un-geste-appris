# Plan d'évaluation de la reconnaissance

Ce plan est écrit **avant** d'avoir des données, pour que les choix de mesure ne dépendent pas des
résultats. Il fixe ce que l'on mesure, comment, et ce que l'on s'interdit. Chaque chiffre du rapport
final devra venir d'un script du dépôt (dans `ml/`) qu'on peut relancer.

## Ce que le sujet demande de mesurer

1. le **taux de réussite** de la reconnaissance ;
2. les **confusions entre gestes** ;
3. le **délai** entre la fin du geste et le déplacement ;
4. la **reconnaissance de gestes de personnes jamais vues** (le point difficile).

Plus la comparaison de l'étude : **geste appris contre déplacement classique** sur la tâche chronométrée.

## Définitions

- **Essai** : un fichier `essai_NN.csv`. Son **geste voulu** est celui de son dossier.
- **Décision du système** pour un essai : *rejet* (rien ne bouge) ou un des cinq gestes.
  Le rejet vient du prétraitement (trace trop courte...) ou d'une confiance du réseau sous un seuil
  `s` (jalon 5).
- **Réussite** : décision = geste voulu. Un rejet n'est pas une réussite.
- **Faux déplacement** : décision = un geste, différent du geste voulu. C'est le pire cas : le joueur
  bouge là où il n'a pas voulu.
- **Rejet** : décision = rien. Le joueur doit recommencer, ce qui est gênant mais sans danger.

Chiffres rendus pour un ensemble d'essais : taux de réussite, taux de faux déplacements, taux de
rejets. Les trois somment à 100 %. Le sujet demande de préférer le rejet au faux déplacement : on
**choisit le seuil `s` pour un taux de faux déplacements fixé à l'avance** (par exemple 2 %), et on
regarde combien de rejets cela coûte.

## Confusions

Une **matrice de confusion 5 × 5 plus une colonne « rejeté »** : ligne = geste voulu, colonne =
décision. On la lit pour savoir quels gestes se prennent l'un pour l'autre (on s'attend à
`tourner_gauche` / `tourner_droite`, et à `avancer` / `demi_tour`), et on la rapporte telle quelle, sans
retoucher le vocabulaire des gestes pour faire monter le score.

## Personnes jamais vues : validation en laissant une personne de côté

Le piège : si l'on mélange les essais de toutes les personnes puis qu'on tire un jeu de test au
hasard, le réseau est testé sur des gestes de personnes qu'il a **déjà vues** (leurs autres essais
sont dans l'entraînement). Le chiffre obtenu est trop beau et ne dit rien de la personne nouvelle.

Méthode :

1. **Laisser une personne de côté** : pour chaque personne `P`, entraîner sur toutes les autres, tester
   sur `P`. Autant d'entraînements que de personnes.
2. Rapporter le taux de réussite **par personne** puis sa **moyenne et son écart-type** sur les
   personnes. Le chiffre qui compte est la moyenne sur personnes jamais vues.
3. Rapporter à côté, pour montrer l'écart, le chiffre du **tirage au hasard** (mêmes données, mélange
   des essais). La différence entre les deux est la mesure de l'optimisme qu'il fallait éviter.
4. Regarder, **sans conclure trop vite** avec dix ou douze personnes, si la main dominante,
   l'expérience ou le dispositif expliquent les personnes les plus mal reconnues.

Le seuil de rejet `s` est choisi **sur les personnes d'entraînement** (jamais sur la personne testée),
sinon on triche : on règle le seuil sur ce qu'on teste.

## Comparaison de référence

Avant le réseau, un modèle simple sert de **référence** : le plus proche voisin sur les 96 nombres du
prétraitement. Si le réseau ne fait pas mieux que ce modèle, on le dit. Le réseau reste justifié par le
sujet (passage avant écrit en C++), pas par une victoire supposée.

## Délai

**Définition** : temps entre le **relâchement de la gâchette** et l'**instant où le déplacement
commence** à l'écran. Mesuré **dans l'application** (jalon 5), avec l'horloge du programme, en
décomposant : prétraitement, passage avant, décision. Sur au moins 200 essais réels, on rapporte la
**médiane** et le **95e centile**. On garde le tout dans un fichier produit par l'application, pas
recopié à la main.

## Tâche chronométrée : geste appris contre déplacement classique

- **Tâche** : toucher quatre repères posés dans la pièce, dans l'ordre affiché. Le chronomètre démarre
  au premier déplacement possible et s'arrête au quatrième repère touché.
- **Deux conditions** : déplacement par le geste appris, déplacement classique (clavier).
- **Ordre contrebalancé** : la moitié des personnes commence par le geste, l'autre moitié par le
  classique, pour que l'apprentissage de la salle ne favorise pas toujours la même condition.
- **Mêmes repères, même ordre** pour les deux conditions d'une personne (ordres fixés par une graine
  notée dans le rapport), et une **répétition d'essai non chronométrée** avant chaque condition.
- On rapporte, par personne et par condition : le temps, le nombre de gestes rejetés, le nombre de
  faux déplacements. Avec dix ou douze personnes, on donne des **médianes, des étendues et les
  différences par personne** : on décrit, on ne prétend pas démontrer plus que l'échantillon ne permet.

## Ce que l'on s'interdit

- Trier ou retirer des essais après avoir vu les résultats.
- Régler les paramètres (seuil, taille du réseau) en regardant la personne testée.
- Annoncer un chiffre qui n'est pas produit par un script du dépôt.
- Publier un taux sans dire sur combien de personnes et d'essais il a été mesuré.

## Limites à écrire dans le rapport

- Une douzaine de personnes : les moyennes ont une grande incertitude ; on la montre (écart-type,
  étendue).
- Les gestes sont tracés à la **souris**, pas avec une vraie manette : les résultats ne se transportent
  pas tels quels à un casque, que nous n'avons pas pu tester.
- Le public est celui qu'on a pu recruter, pas un échantillon représentatif.
