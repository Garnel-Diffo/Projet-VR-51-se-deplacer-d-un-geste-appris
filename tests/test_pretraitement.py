"""Tests du prétraitement Python (ml/pretraitement.py).

Lancer depuis la racine du dépôt :  python -m unittest discover -s tests -v
"""

import math
import os
import sys
import tempfile
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if RACINE not in sys.path:
    sys.path.insert(0, RACINE)

from ml.constantes import DIMENSION_VECTEUR, ENTETE_CSV, GESTES, POINTS_PAR_GESTE  # noqa: E402
from ml.pretraitement import lire_trace_csv, pretraiter  # noqa: E402

FIXTURES = os.path.join(RACINE, "tests", "fixtures")
TOLERANCE = 1e-9


def trait_droit(longueur=0.3, n=20, direction=(0.0, 0.0, -1.0), cadence_ms=16.667):
    """Un trait droit, calculé : n échantillons régulièrement espacés dans le temps."""
    trace = []
    for i in range(n):
        s = longueur * i / (n - 1)
        trace.append((cadence_ms * i, 1.05 + s * direction[0], 1.05 + s * direction[1],
                      s * direction[2]))
    return trace


def lire_reference():
    """Relit tests/fixtures/reference_pretraitement.txt."""
    reference = {"v": []}
    with open(os.path.join(FIXTURES, "reference_pretraitement.txt"), encoding="ascii") as f:
        for ligne in f:
            if ligne.startswith("#") or not ligne.strip():
                continue
            cle, valeur = ligne.split()
            if cle == "v":
                reference["v"].append(float(valeur))
            else:
                reference[cle] = valeur
    return reference


class TestReference(unittest.TestCase):
    def test_la_trace_synthetique_donne_le_vecteur_de_reference(self):
        r = pretraiter(lire_trace_csv(os.path.join(FIXTURES, "synthetique_arc_gauche.csv")))
        ref = lire_reference()
        self.assertEqual(r.statut, ref["statut"])
        self.assertEqual(int(ref["points"]), POINTS_PAR_GESTE)
        self.assertEqual(len(ref["v"]), DIMENSION_VECTEUR)
        self.assertAlmostEqual(r.duree_ms, float(ref["duree_ms"]), delta=TOLERANCE)
        self.assertAlmostEqual(r.longueur_m, float(ref["longueur_m"]), delta=TOLERANCE)
        for i, (a, b) in enumerate(zip(r.vecteur, ref["v"])):
            self.assertAlmostEqual(a, b, delta=TOLERANCE, msg=f"valeur {i}")


class TestProprietes(unittest.TestCase):
    def test_taille_du_vecteur_et_premier_point_a_l_origine(self):
        r = pretraiter(trait_droit())
        self.assertEqual(r.statut, "ok")
        self.assertEqual(len(r.vecteur), DIMENSION_VECTEUR)
        self.assertEqual(r.vecteur[:3], (0.0, 0.0, 0.0))

    def test_le_plus_grand_cote_vaut_un(self):
        r = pretraiter(lire_trace_csv(os.path.join(FIXTURES, "synthetique_arc_gauche.csv")))
        cotes = [max(r.vecteur[d::3]) - min(r.vecteur[d::3]) for d in range(3)]
        self.assertAlmostEqual(max(cotes), 1.0, delta=TOLERANCE)

    def test_invariance_par_translation(self):
        base = pretraiter(trait_droit())
        decalee = pretraiter([(t, x + 5.0, y - 2.0, z + 0.7) for t, x, y, z in trait_droit()])
        for a, b in zip(base.vecteur, decalee.vecteur):
            self.assertAlmostEqual(a, b, delta=TOLERANCE)

    def test_invariance_par_echelle_et_la_longueur_suit(self):
        petit = pretraiter(trait_droit(longueur=0.1))
        grand = pretraiter(trait_droit(longueur=0.4))
        for a, b in zip(petit.vecteur, grand.vecteur):
            self.assertAlmostEqual(a, b, delta=TOLERANCE)
        self.assertAlmostEqual(grand.longueur_m, 4.0 * petit.longueur_m, delta=TOLERANCE)

    def test_invariance_par_vitesse_et_la_duree_suit(self):
        lent = pretraiter(trait_droit(cadence_ms=40.0))
        vite = pretraiter(trait_droit(cadence_ms=10.0))
        for a, b in zip(lent.vecteur, vite.vecteur):
            self.assertAlmostEqual(a, b, delta=TOLERANCE)
        self.assertAlmostEqual(lent.duree_ms, 4.0 * vite.duree_ms, delta=TOLERANCE)

    def test_un_trait_est_reechantillonne_regulierement(self):
        r = pretraiter(trait_droit(n=7))
        z = r.vecteur[2::3]
        pas = [z[k + 1] - z[k] for k in range(POINTS_PAR_GESTE - 1)]
        for p in pas:
            self.assertAlmostEqual(p, pas[0], delta=1e-12)

    def test_le_sens_compte(self):
        avant = pretraiter(trait_droit(direction=(0.0, 0.0, -1.0)))
        arriere = pretraiter(trait_droit(direction=(0.0, 0.0, 1.0)))
        self.assertAlmostEqual(avant.vecteur[-1], -1.0, delta=TOLERANCE)
        self.assertAlmostEqual(arriere.vecteur[-1], 1.0, delta=TOLERANCE)
        gauche = pretraiter(trait_droit(direction=(-1.0, 0.0, 0.0)))
        droite = pretraiter(trait_droit(direction=(1.0, 0.0, 0.0)))
        self.assertLess(gauche.vecteur[-3], 0.0)
        self.assertGreater(droite.vecteur[-3], 0.0)

    def test_des_segments_de_longueur_nulle_ne_posent_pas_de_probleme(self):
        trace = [(float(i), 0.0, 0.0, 0.0) for i in range(5)] + [
            (5.0 + i, 0.0, 0.0, -0.1 * (i + 1)) for i in range(6)]
        r = pretraiter(trace)
        self.assertEqual(r.statut, "ok")


class TestRejets(unittest.TestCase):
    def test_trop_peu_de_points(self):
        r = pretraiter(trait_droit(n=4))
        self.assertEqual(r.statut, "trop_peu_de_points")
        self.assertEqual(r.vecteur, (0.0,) * DIMENSION_VECTEUR)

    def test_valeur_non_finie(self):
        trace = trait_droit()
        trace[7] = (trace[7][0], float("nan"), trace[7][2], trace[7][3])
        self.assertEqual(pretraiter(trace).statut, "valeur_non_finie")
        trace[7] = (trace[7][0], math.inf, trace[7][2], trace[7][3])
        self.assertEqual(pretraiter(trace).statut, "valeur_non_finie")

    def test_temps_non_croissant(self):
        trace = trait_droit()
        trace[5] = (trace[4][0], *trace[5][1:])       # même temps que l'échantillon précédent
        self.assertEqual(pretraiter(trace).statut, "temps_non_croissant")
        trace = trait_droit()
        trace[5] = (trace[4][0] - 1.0, *trace[5][1:])  # temps qui recule
        self.assertEqual(pretraiter(trace).statut, "temps_non_croissant")

    def test_trop_court_rend_quand_meme_la_duree_et_la_longueur(self):
        r = pretraiter(trait_droit(longueur=0.04))
        self.assertEqual(r.statut, "trop_court")
        self.assertAlmostEqual(r.longueur_m, 0.04, delta=1e-12)
        self.assertGreater(r.duree_ms, 0.0)

    def test_juste_au_dessus_du_seuil_de_longueur_le_trace_est_accepte(self):
        self.assertEqual(pretraiter(trait_droit(longueur=0.0500001)).statut, "ok")


class TestLireTraceCsv(unittest.TestCase):
    def ecrire(self, contenu):
        dossier = tempfile.mkdtemp()
        chemin = os.path.join(dossier, "essai.csv")
        with open(chemin, "w", encoding="ascii", newline="") as f:
            f.write(contenu)
        return chemin

    def test_lit_un_fichier_valide_avec_fins_de_ligne_crlf(self):
        chemin = self.ecrire(ENTETE_CSV + "\r\n0.0,0.0,1.0,0.0\r\n16.7,0.1,1.0,-0.1\r\n")
        self.assertEqual(lire_trace_csv(chemin), [(0.0, 0.0, 1.0, 0.0), (16.7, 0.1, 1.0, -0.1)])

    def test_refuse_un_mauvais_en_tete(self):
        with self.assertRaises(ValueError):
            lire_trace_csv(self.ecrire("t,x,y,z\n0,0,0,0\n"))

    def test_refuse_un_nombre_de_colonnes_faux(self):
        with self.assertRaises(ValueError):
            lire_trace_csv(self.ecrire(ENTETE_CSV + "\n0.0,0.0,1.0\n"))

    def test_refuse_un_nombre_illisible(self):
        with self.assertRaises(ValueError):
            lire_trace_csv(self.ecrire(ENTETE_CSV + "\n0.0,abc,1.0,0.0\n"))


class TestConstantes(unittest.TestCase):
    def test_les_cinq_gestes(self):
        self.assertEqual(len(GESTES), 5)
        self.assertEqual(len(set(GESTES)), 5)

    def test_dimension(self):
        self.assertEqual(DIMENSION_VECTEUR, 3 * POINTS_PAR_GESTE)


if __name__ == "__main__":
    unittest.main()
