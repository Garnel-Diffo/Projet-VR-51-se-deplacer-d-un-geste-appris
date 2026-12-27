"""Tests unitaires pour ml/evaluation.py (sur données synthétiques uniquement)."""

import math
import os
import tempfile
import unittest

from ml.constantes import ENTETE_CSV, GESTES
from ml.evaluation import (
    COLONNE_REJET,
    NB_COLONNES_MATRICE,
    NB_GESTES,
    TEXTE_PANNEAU_VIDE,
    charger_donnees,
    distance_carree,
    evaluer_lopo,
    formater_texte_panneau,
    main,
    mettre_a_jour_panneau,
    moyenne_et_ecart_type,
    predire_plus_proche_voisin,
)


def _ecrire_csv(chemin, points):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, "w", encoding="ascii", newline="\n") as f:
        f.write(ENTETE_CSV + "\n")
        for t, x, y, z in points:
            f.write(f"{t},{x},{y},{z}\n")


def _trace_geste(geste, decalage=0.0):
    """Génère une trace synthétique très distincte selon le geste."""
    directions = {
        "avancer": (0.0, 0.0, -0.1),
        "reculer": (0.0, 0.0, 0.1),
        "tourner_gauche": (-0.1, 0.0, 0.0),
        "tourner_droite": (0.1, 0.0, 0.0),
        "demi_tour": (0.0, 0.1, 0.0),
    }
    dx, dy, dz = directions[geste]
    return [
        (i * 20.0, i * dx + decalage, i * dy, i * dz)
        for i in range(8)
    ]


class TestEvaluation(unittest.TestCase):
    def test_moyenne_et_ecart_type_a_la_main(self):
        # Exemple : [10, 20, 30] -> moyenne = 20.0, variance = (100+0+100)/3 = 200/3
        moy, std = moyenne_et_ecart_type([10.0, 20.0, 30.0])
        self.assertAlmostEqual(moy, 20.0, places=9)
        self.assertAlmostEqual(std, math.sqrt(200.0 / 3.0), places=9)

    def test_lopo_taux_matrice_et_rejet_trace_courte(self):
        with tempfile.TemporaryDirectory() as tmp:
            personnes = ["P1", "P2", "P3"]
            for p in personnes:
                for g in GESTES:
                    for k in range(1, 3):
                        chemin = os.path.join(tmp, p, g, f"essai_{k:02d}.csv")
                        if p == "P1" and g == "avancer" and k == 1:
                            # Essai trop court (2 points < ECHANTILLONS_MIN) -> doit être rejeté
                            _ecrire_csv(chemin, [(0.0, 0.0, 0.0, 0.0), (10.0, 0.01, 0.0, 0.0)])
                        else:
                            _ecrire_csv(chemin, _trace_geste(g))

            essais = charger_donnees(tmp)
            self.assertEqual(len(essais), 3 * len(GESTES) * 2)

            resultats, matrice_totale = evaluer_lopo(essais)
            self.assertEqual(len(resultats), 3)

            # Vérifier que les taux somment à 100 % pour chaque personne
            for r in resultats:
                somme = r.taux_reussite + r.taux_faux_deplacement + r.taux_rejet
                self.assertAlmostEqual(somme, 100.0, places=9)

            # P1 a 10 essais dont 1 rejeté (trop court) et 9 réussis
            res_p1 = [r for r in resultats if r.personne == "P1"][0]
            self.assertAlmostEqual(res_p1.taux_rejet, 10.0, places=9)
            self.assertAlmostEqual(res_p1.taux_reussite, 90.0, places=9)
            self.assertAlmostEqual(res_p1.taux_faux_deplacement, 0.0, places=9)

            # Vérifier dimensions de la matrice 5 x 6 et somme par ligne
            self.assertEqual(len(matrice_totale), NB_GESTES)
            for i, ligne in enumerate(matrice_totale):
                self.assertEqual(len(ligne), NB_COLONNES_MATRICE)
                self.assertEqual(sum(ligne), 3 * 2)
            # La ligne "avancer" (indice 0) doit avoir 1 rejet
            self.assertEqual(matrice_totale[0][COLONNE_REJET], 1)

    def test_personne_testee_absente_de_apprentissage(self):
        # P1 a des gestes inversés par rapport à P2 et P3 : si P1 était dans son propre
        # apprentissage, son essai serait reconnu ; sans P1 dans l'apprentissage, il est confondu.
        with tempfile.TemporaryDirectory() as tmp:
            for g in GESTES:
                _ecrire_csv(os.path.join(tmp, "P2", g, "essai_01.csv"), _trace_geste(g))
                _ecrire_csv(os.path.join(tmp, "P3", g, "essai_01.csv"), _trace_geste(g))
            # Pour P1, on met un geste "avancer" qui a en fait la trace de "reculer"
            _ecrire_csv(os.path.join(tmp, "P1", "avancer", "essai_01.csv"), _trace_geste("reculer"))

            essais = charger_donnees(tmp)
            resultats, _ = evaluer_lopo(essais)
            res_p1 = [r for r in resultats if r.personne == "P1"][0]
            self.assertEqual(res_p1.taux_reussite, 0.0)
            self.assertEqual(res_p1.taux_faux_deplacement, 100.0)

    def test_donnees_vides_refus_propre(self):
        with tempfile.TemporaryDirectory() as tmp:
            code = main([tmp])
            self.assertEqual(code, 0)

    def test_texte_panneau_sans_donnees(self):
        self.assertEqual(formater_texte_panneau(0, 0), TEXTE_PANNEAU_VIDE)
        self.assertEqual(formater_texte_panneau(1, 5), TEXTE_PANNEAU_VIDE)

    def test_texte_panneau_avec_donnees_et_contraintes(self):
        with tempfile.TemporaryDirectory() as tmp:
            for p in ["P1", "P2", "P3"]:
                for g in GESTES:
                    _ecrire_csv(os.path.join(tmp, p, g, "essai_01.csv"), _trace_geste(g))
            essais = charger_donnees(tmp)
            resultats, _ = evaluer_lopo(essais)
            texte = formater_texte_panneau(3, len(essais), resultats)
            lignes = texte.split("|")
            self.assertLessEqual(len(lignes), 7)
            for ligne in lignes:
                self.assertLessEqual(len(ligne), 20)
                for c in ligne:
                    self.assertTrue(
                        c.isalpha() or c.isdigit() or c in " .,;:!?'\"-+= /()<>_°%",
                        f"Caractère interdit : {c!r}",
                    )
            self.assertIn("RÉUSSITE : 100 %", lignes)
            self.assertIn("3 PERS., 15 ESSAIS", lignes)

    def test_mise_a_jour_panneau_copie_temporaire(self):
        contenu_initial = (
            "nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,encre,texte\n"
            "# commentaire\n"
            "etat,3.00,1.70,-5.95,0,2.4,0.18,centre,#10151c,#fafafa,MAQUETTE\n"
            "reconnaissance,5.92,1.90,-4.80,-90,1.7,0.09,gauche,#10151c,#fafafa,"
            + TEXTE_PANNEAU_VIDE
            + "\n"
        )
        with tempfile.TemporaryDirectory() as tmp:
            copie = os.path.join(tmp, "panneaux.csv")
            with open(copie, "w", encoding="utf-8", newline="") as f:
                f.write(contenu_initial)
            nouveau_texte = "RECONNAISSANCE||RÉUSSITE : 84 %|FAUX DÉPLAC. : 6 %|REJETS : 10 %|6 PERS., 150 ESSAIS"
            mettre_a_jour_panneau(copie, nouveau_texte)
            with open(copie, "r", encoding="utf-8", newline="") as f:
                apres = f.read()
            self.assertEqual(
                apres,
                contenu_initial.replace(TEXTE_PANNEAU_VIDE, nouveau_texte),
            )

            sans_reco = os.path.join(tmp, "sans_reco.csv")
            with open(sans_reco, "w", encoding="utf-8", newline="") as f:
                f.write("nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,encre,texte\n")
            with self.assertRaises(ValueError):
                mettre_a_jour_panneau(sans_reco, nouveau_texte)

    def test_plus_proche_voisin_identique_a_distance_carree(self):
        import random
        from ml.constantes import DIMENSION_VECTEUR
        from ml.evaluation import Essai

        rng = random.Random(7)
        apprentissage = [
            Essai(
                f"P{i // 5}",
                i % len(GESTES),
                True,
                tuple(rng.uniform(-1.0, 1.0) for _ in range(DIMENSION_VECTEUR)),
            )
            for i in range(40)
        ]
        for _ in range(20):
            v = tuple(rng.uniform(-1.0, 1.0) for _ in range(DIMENSION_VECTEUR))
            attendu = min(apprentissage, key=lambda e: distance_carree(v, e.vecteur)).geste_index
            self.assertEqual(predire_plus_proche_voisin(v, apprentissage), attendu)


if __name__ == "__main__":
    unittest.main()
