# Amorce des contributions du binôme

Ce dossier est **temporaire**. Il contient la première partie du travail du binôme (protocole
d'enregistrement, fiche de consentement, validateur de données avec ses tests, plan d'évaluation) et
un script qui l'enregistre dans le dépôt **avec l'identité git du binôme**, pour que la plateforme
lui attribue ses commits.

## Utilisation (à la racine du dépôt cloné)

1. Régler **son** identité, avec l'adresse déclarée sur la page Projets de la plateforme :

   ```
   git config user.name "son-compte-github"
   git config user.email "son.adresse@exemple.com"
   ```

2. Voir ce qui sera fait, sans rien changer : `python outils/amorce-binome/appliquer.py --a-blanc`
3. Le faire : `python outils/amorce-binome/appliquer.py`
4. Pousser : `git pull --rebase` puis `git push`

Le script refuse de tourner si l'adresse git est vide, si c'est celle du premier auteur du dépôt, si
l'arbre de travail a des modifications non commitées, ou si un fichier existe déjà avec un autre
contenu. Il lance les tests avant de retirer ce dossier, et ne pousse jamais rien.

## Avant de pousser : lire

Chaque membre doit pouvoir expliquer **toutes** les parties du projet à la soutenance : relire les
documents et le validateur avant de les pousser, et corriger ce qui ne convient pas (par un nouveau
commit). Ces documents sont une base de travail, pas un texte figé.
