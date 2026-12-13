# Étude : geste appris contre déplacement continu

Étude propre à ANI-IA-5089 : deux modes de déplacement comparés sur une même tâche chronométrée,
avec **au moins cinq personnes** testées. L'analyse finale fait **4 pages**.

**État au jalon S2 : le protocole est écrit**, dans [`protocole-etude.md`](protocole-etude.md)
(10 décembre 2026, commit `a47fa03`), **avant toute passation** : l'historique du dépôt montre sa date
avant celle des premières données. Aucune passation n'a eu lieu, aucun résultat n'existe, aucun
chiffre n'est annoncé ici.

## Plan de ce document

1. **Question.** Un réseau entraîné sur des gestes connus reconnaît-il ceux d'une personne qu'il n'a
   jamais vue, et ce mode de déplacement est-il plus rapide ou plus sûr que le déplacement continu
   aux touches sur la même tâche ? (décision D2 de `DECISIONS.md`)
2. **Protocole** (S2) : tâche (toucher quatre repères posés dans la pièce, dans l'ordre affiché),
   ordre des conditions contrebalancé entre les personnes, consigne, durée, ce qu'on chronomètre
   (temps de la tâche, nombre d'erreurs, gestes rejetés), critères de non-prise en compte fixés à
   l'avance, ce qu'on note si une personne se sent mal. Le plan d'évaluation de la reconnaissance
   est dans `docs/plan-evaluation.md`.
3. **Résultats bruts** (S5) : un fichier par passation, dans `donnees/etude/`, tels qu'enregistrés par
   le programme, sans retouche.
4. **Analyse** (S6, 4 pages) : taille de l'échantillon dite en face de chaque chiffre, médianes
   plutôt que moyennes si les données sont peu nombreuses, les limites (peu de personnes, pas de
   casque, un seul lieu) écrites avant les conclusions.

## Règles que l'équipe se fixe

- Aucune passation n'est écartée après coup parce qu'elle « gêne » : les critères d'exclusion sont dans
  le protocole, avant la première passation.
- Chaque chiffre de l'analyse est recalculable depuis `donnees/etude/` par un script du dépôt.
- Les personnes testées sont pseudonymisées et ont donné leur accord écrit.
