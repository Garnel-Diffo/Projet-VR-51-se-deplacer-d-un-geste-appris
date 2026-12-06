# Règles de l'équipe

Ces règles servent à ce que le suivi de la plateforme (qui relève les commits chaque nuit) reconnaisse
le travail de chaque membre, et à garder un dépôt propre.

## Le suivi de chaque semaine

- **Chaque membre pousse au moins un commit utile par semaine**, avant le dimanche 23 h 59 (heure de
  Douala). « Utile » : au moins **dix lignes de code ou de document** qui font avancer le projet.
  Sans commit utile de sa part dans la semaine, un membre a zéro au jalon, même si l'autre a travaillé.
- **Chaque membre tient son journal de bord**, une entrée par semaine (voir `journal/README.md`).
- Ne pas viser dix lignes pile : un commit utile est un commit qui apporte quelque chose de vérifiable
  (une fonction et son test, un document de décision, une mesure). Pas de commit qui ne fait que
  déplacer des espaces ou reformater.

## L'adresse de commit

La plateforme reconnaît le travail de chacun par **l'adresse e-mail que Git inscrit dans chaque commit**,
pas par l'adresse de la page GitHub. Chaque membre :

1. règle son adresse dans le dépôt : `git config user.email "adresse@exemple.com"` (et `user.name`) ;
2. déclare **la même adresse** sur la page Projets de la plateforme (une par ligne, cinq au plus) ;
3. vérifie après un commit : `git log -1 --format="%an <%ae>"`.

Un commit fait depuis le site de GitHub utilise l'adresse e-mail du compte GitHub : à déclarer aussi
si on commite de cette façon.

## Façon de travailler dans le dépôt

- Une seule branche, `main`. On commite petit et souvent, un commit = une idée.
- Avant de pousser : `git pull --rebase`, puis `python outils/lancer_les_tests.py`, puis `git push`.
  Jamais de `git push --force` sur `main`.
- Messages de commit en français, à l'impératif, qui disent ce qui change : « Ajouter le validateur des
  données », « Corriger le sens de l'arc dans demi_tour ». Pas de « maj », « fix », « test ».
- Pas de fichier compilé ni de gros fichier dans le dépôt (`build/`, `.exe`, poids d'entraînement
  volumineux). Les données brutes sont de petits fichiers CSV (voir `docs/format-donnees.md`).
- Aucun nom, e-mail ou matricule de participant dans le dépôt, et aucune donnée sans consentement.
- Les chiffres du rapport viennent d'un script du dépôt qu'on peut relancer, jamais d'une valeur
  recopiée de mémoire.

## Les dates à retenir

| Jalon | Fermeture |
|-------|-----------|
| 1 | dimanche 6 décembre 2026, 23 h 59 |
| 2 | dimanche 13 décembre 2026, 23 h 59 |
| 3 | dimanche 20 décembre 2026, 23 h 59 |
| 4 | dimanche 27 décembre 2026, 23 h 59 |
| 5 | dimanche 3 janvier 2027, 23 h 59 |
| 6 | dimanche 10 janvier 2027, 23 h 59 (fermeture du projet) |

Pousser le **vendredi** plutôt que le dimanche soir : la plateforme relève les commits la nuit, et une
panne de réseau le dernier soir coûte un jalon entier.
