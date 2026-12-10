# Protocole de l'étude

**Écrit le 10 décembre 2026, avant toute passation.**

## 1. Question de recherche

Cette étude vise à déterminer si le déplacement par geste appris permet d'accomplir une tâche aussi rapidement et avec aussi peu d'erreurs que le déplacement continu réalisé à l'aide des touches du clavier.

Elle cherche également à vérifier si le réseau neuronal est capable de reconnaître correctement les gestes d'une personne qui n'a jamais participé à son entraînement.

## 2. Participants

L'étude portera sur six adultes volontaires qui ne font pas partie de l'équipe de développement.

Le choix de six participants permettra d'équilibrer l'ordre de passage des deux modes de déplacement.

Aucun participant ne devra avoir fourni de gestes utilisés pour entraîner le réseau neuronal. Avant l'expérience, nous noterons leur niveau d'expérience avec la réalité virtuelle.

Chaque participant sera identifié par un pseudonyme (P01, P02, P03, etc.) afin de préserver son identité. Une fiche de consentement sera signée conformément au document `docs/consentement.md`.

## 3. Matériel et environnement

L'expérience sera réalisée à l'aide du simulateur développé dans le cadre du projet, sans utilisation de casque de réalité virtuelle.

Une seule machine sera utilisée pendant toute l'étude afin de conserver des conditions techniques identiques. La machine retenue sera identifiée avant la première passation.

Les participants utiliseront une souris et un clavier. L'expérience se déroulera dans la salle du club, dont les dimensions seront relevées avant les tests.

Quatre repères seront installés dans la salle pour servir de points de passage.

## 4. Tâche expérimentale

Chaque participant devra toucher quatre repères dans l'ordre indiqué à l'écran.

Les positions des quatre repères seront définies et enregistrées avant la première passation afin de garantir les mêmes conditions pour tous.

Deux ordres de passage différents seront utilisés : un pour le mode G et un pour le mode C. Cette organisation permettra de limiter l'effet d'apprentissage du parcours.

## 5. Modes de déplacement et ordre de passage

Deux modes seront comparés :

- **Mode G :** déplacement par geste appris.
- **Mode C :** déplacement continu à l'aide des touches du clavier, conformément à la décision D2.

Pour équilibrer l'ordre de passage, les participants seront répartis comme suit :

| Participant | Premier mode | Deuxième mode |
|---|---|---|
| P01 | G | C |
| P02 | C | G |
| P03 | G | C |
| P04 | C | G |
| P05 | G | C |
| P06 | C | G |

Cette répartition permettra de limiter l'influence de la fatigue et de l'apprentissage sur les résultats.

## 6. Déroulement de l'expérience

La durée prévue est d'environ 20 minutes par participant.

L'expérience se déroulera selon les étapes suivantes :

1. Accueil du participant et présentation de l'étude.
2. Lecture et signature de la fiche de consentement.
3. Présentation des consignes de l'expérience.
4. Réalisation des deux modes de déplacement.

La consigne sera lue mot pour mot :

« Vous devez atteindre les quatre repères affichés à l'écran dans l'ordre indiqué. Réalisez le parcours en utilisant le mode de déplacement qui vous sera présenté. Essayez d'effectuer la tâche correctement et le plus naturellement possible. Vous pouvez signaler toute difficulté rencontrée pendant l'expérience. »

Pour chaque mode, le participant disposera de deux minutes de familiarisation libre, suivies d'un essai d'entraînement non comptabilisé et de trois essais mesurés.

Après chaque mode, le participant indiquera son niveau de gêne sur une échelle de 1 à 5.

À la fin de l'expérience, il indiquera son mode de déplacement préféré et pourra formuler des remarques.

## 7. Données collectées

Les données seront enregistrées automatiquement par le programme et non relevées manuellement.

Les indicateurs étudiés seront :

- **Le temps d'exécution :** durée comprise entre l'affichage du premier repère et le toucher du quatrième repère.
- **Les erreurs d'ordre :** nombre de repères touchés sans respecter l'ordre demandé.
- **Les gestes rejetés :** nombre de gestes que le système refuse de prendre en compte.
- **Les erreurs de reconnaissance :** nombre de gestes reconnus mais provoquant un déplacement dans une direction incorrecte.

Les données de chaque participant seront enregistrées dans un fichier CSV individuel suivant cette organisation :

`donnees/etude/Pxx.csv`

Les données originales ne seront pas modifiées après leur enregistrement.

## 8. Règles de traitement des résultats

Aucune passation ne sera supprimée après la collecte des données.

En cas de panne du programme, l'essai concerné sera recommencé et la panne sera signalée dans les observations.

Tout abandon sera enregistré avec sa raison, dans la mesure où le participant accepte de la communiquer.

Les résultats seront présentés sous forme de médianes pour chaque mode de déplacement, accompagnées du nombre de participants concernés.

Si une modification du protocole devient nécessaire après la première passation, une nouvelle version datée sera créée et le changement sera clairement signalé.