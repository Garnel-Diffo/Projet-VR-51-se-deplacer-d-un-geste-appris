# Protocole d'enregistrement des gestes

Version 0.1 (jalon 1). À ajuster après l'**essai à blanc dans l'équipe** (jalon 3), quand
l'enregistreur existera. Ce document dit **comment** on fait passer une personne ; le format des
fichiers est dans `docs/format-donnees.md` et les gestes dans `docs/gestes.md`.

## Ce que le sujet exige

Au moins **cinq gestes**, enregistrés par l'**équipe** et par **dix personnes**, **cinquante fois
chacun**, en données brutes dans le dépôt. Par personne : 5 gestes × 50 essais = **250 essais**.

## Avant la séance (l'expérimentateur)

- [ ] La personne a lu et **signé la fiche de consentement** (`docs/consentement.md`). Sans signature,
      on n'enregistre rien.
- [ ] Un **identifiant** lui est attribué : le prochain `Pxx` libre. Le lien entre l'identifiant et le
      nom reste **hors du dépôt** (papier ou fichier privé).
- [ ] L'ordinateur est branché, l'enregistreur lancé, la **même souris** pour tous si possible. Si la
      personne préfère son pavé tactile, on le note (`dispositif` dans `personnes.csv`).
- [ ] On a noté la **main dominante** et l'**expérience de la réalité virtuelle** (aucune,
      occasionnelle ou régulière) : ce sont les seules informations gardées sur la personne.
- [ ] Un endroit calme, une surface plane pour la souris, une chaise stable. Pas de casque nécessaire.

## Déroulement (environ 25 minutes)

1. **Explication (2 min).** On lit la même consigne à tout le monde : « Tu vas tracer cinq gestes avec
   la souris. Tu appuies sur le bouton gauche, tu traces d'un mouvement continu, tu relâches. L'ordre
   des gestes est mélangé et l'écran te dit lequel tracer. Trace naturellement, comme tu le ferais
   pour te déplacer : il n'y a pas de bonne vitesse, pas de bonne taille. »
2. **Démonstration (1 min).** L'expérimentateur trace chaque geste une fois, sur une zone d'essai.
3. **Entraînement (3 min), non enregistré.** La personne essaie chaque geste quelques fois, sur la
   zone d'essai, jusqu'à être à l'aise avec les cinq.
4. **Enregistrement (environ 16 min).** Une **série** = **10 blocs** de 5 gestes ; dans chaque bloc,
   les cinq gestes sont demandés une fois, **dans un ordre tiré au hasard** (ordre différent à chaque
   bloc), ce qui donne 10 essais par geste. On fait **5 séries** avec une pause d'une minute entre
   deux séries, soit **50 essais par geste** et 250 essais en tout.
5. **Fin (1 min).** On remercie, on rappelle que la personne peut demander le retrait de ses données
   avant la date indiquée sur la fiche.

Le tirage au hasard évite que cinquante gestes identiques de suite deviennent un geste mécanique, plus
régulier que celui qu'on fait pour se déplacer pour de vrai.

## Pendant la séance : ce que l'on fait et ce que l'on ne fait pas

- **On ne corrige pas** la façon de tracer : pas de « plus droit », pas de « plus grand ». Les gestes
  que l'on mesure sont ceux que les gens font, pas ceux que l'on aurait voulus.
- **Essai fait par erreur** (clic involontaire, geste interrompu par un bruit) : la personne le dit
  tout de suite et on le **jette à l'écran, avant l'enregistrement** ; l'enregistreur redemande le
  même geste. Une fois l'essai enregistré, **on ne le retire plus** : trier les essais « mal faits »
  après coup gonflerait artificiellement le taux de réussite.
- **Fatigue ou gêne** : on arrête à tout moment si la personne le demande. Les essais déjà faits sont
  gardés s'il y a consentement, la personne est notée incomplète (le validateur le montre).
- **Incident** (plantage, mauvaise souris...) : on le note dans le journal de séance ci-dessous, on
  reprend au bloc interrompu.

## Journal de séance (une ligne par personne, hors dépôt si elle contient autre chose que ci-dessous)

| Identifiant | Date | Dispositif | Séries faites | Incidents |
|-------------|------|------------|---------------|-----------|
| P01 | | | | |

## Après la séance

1. Vérifier que les fichiers sont dans `donnees/brutes/<Pxx>/<geste>/essai_NN.csv`.
2. Ajouter la ligne de la personne dans `donnees/personnes.csv`.
3. Lancer `python outils/valider_donnees.py` : zéro erreur exigée. Un fichier refusé (trace trop
   courte, par exemple) est un problème de l'enregistreur ou de la séance : on le corrige à la source,
   on ne le fabrique pas.
4. Commiter les données de la personne, **dans un commit à part** : « Ajouter les enregistrements de P05 ».

## Recrutement

- Viser **douze personnes au total** (les deux membres de l'équipe et dix autres) pour disposer d'une
  marge si une séance est incomplète.
- Varier si possible : main dominante gauche et droite, expérience de la réalité virtuelle différente,
  souris et pavé tactile. L'étude du jalon 4 regardera si ces différences changent la reconnaissance,
  mais on ne peut le dire que si elles existent dans les données.
- Ne pas recruter uniquement des camarades d'informatique : le public visé est celui d'un club,
  débutants compris.
