# Données du projet

Ce dossier contient **uniquement des enregistrements réels** de personnes qui ont tracé les gestes
avec la manette virtuelle, selon le protocole de `docs/protocole-enregistrement.md`.

Règles, dans l'ordre d'importance :

1. **Aucune donnée inventée ni simulée ici.** Les courbes de test fabriquées par le code vivent
   dans `tests/fixtures/` et portent la mention « synthétique ». Elles ne servent qu'à vérifier le code.
2. **Pseudonymes seulement** : une personne = un identifiant `P01`, `P02`, ... Aucun nom, aucune
   adresse, aucune vidéo. La table identifiant / nom, s'il en faut une, reste hors du dépôt.
3. **Pas de tri après coup** : on ne retire pas un essai parce qu'il « ressemble mal » à son geste.
   Un essai fait par erreur (clic involontaire) est écarté tout de suite par la personne, à l'écran,
   avant l'enregistrement. Le tri a posteriori fausserait le taux de réussite mesuré.
4. **Pas de donnée sans consentement** : le modèle est dans `docs/consentement.md`.

Disposition (détaillée dans `docs/format-donnees.md`) :

```
donnees/
  personnes.csv                     une ligne par personne (pseudonyme et quelques réglages)
  brutes/
    P01/
      avancer/essai_01.csv ... essai_50.csv
      reculer/ ...
```

Contrôle : `python outils/valider_donnees.py` (une fois le validateur ajouté).
