"""Tests de outils/modeler_objets.py : chaque modèle tient exactement dans ses dimensions mesurées.

Les dimensions ci-dessous sont des NOMBRES DE TEST, pas des objets de la pièce (ceux-là sont dans
donnees/piece/objets.csv, et le dernier test vérifie que leurs modèles du dépôt sont à jour).
"""

import os
import sys
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RACINE, "outils"))

import modeler_objets as mo  # noqa: E402

ENTETE = "nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele\n"


def fiche(forme, L=1.2, l=0.6, h=0.75):
    return {"nom": f"essai_{forme}", "forme": forme, "longueur_m": L, "largeur_m": l, "hauteur_m": h,
            "couleur": "#808080", "modele": f"essai_{forme}.obj"}


class TestModeles(unittest.TestCase):
    def test_chaque_forme_tient_exactement_dans_ses_dimensions(self):
        for forme in mo.FORMES:
            for L, l, h in ((1.2, 0.6, 0.75), (0.45, 0.47, 0.88), (0.5, 0.2, 0.4), (2.0, 0.5, 1.9)):
                with self.subTest(forme=forme, dims=(L, l, h)):
                    xa, xb, ya, yb, za, zb = mo.bornes_obj(mo.texte_obj(fiche(forme, L, l, h)))
                    self.assertAlmostEqual(xb - xa, L, places=6)
                    self.assertAlmostEqual(yb - ya, h, places=6)
                    self.assertAlmostEqual(zb - za, l, places=6)
                    self.assertAlmostEqual(ya, 0.0, places=9)          # posé sur sa base
                    self.assertAlmostEqual(xa + xb, 0.0, places=6)     # centré en x
                    self.assertAlmostEqual(za + zb, 0.0, places=6)     # centré en z

    def test_les_faces_designent_des_sommets_et_des_normales_qui_existent(self):
        for forme in mo.FORMES:
            texte = mo.texte_obj(fiche(forme))
            sommets = sum(1 for x in texte.splitlines() if x.startswith("v "))
            normales = sum(1 for x in texte.splitlines() if x.startswith("vn "))
            faces = [x for x in texte.splitlines() if x.startswith("f ")]
            self.assertEqual(normales, 6)
            # Chaque face d'un pavé a ses quatre sommets (pour une normale nette) et deux triangles.
            self.assertEqual(len(faces) * 2, sommets)
            for face in faces:
                self.assertEqual(len(face.split()), 4, face)   # « f » et trois coins : un triangle
                for coin in face.split()[1:]:
                    v, n = coin.split("//")
                    self.assertTrue(1 <= int(v) <= sommets and 1 <= int(n) <= normales, face)

    def test_les_faces_regardent_vers_l_exterieur(self):
        # Pour chaque triangle, le produit vectoriel de deux côtés va dans le sens de sa normale.
        texte = mo.texte_obj(fiche("table"))
        v = [tuple(map(float, x.split()[1:])) for x in texte.splitlines() if x.startswith("v ")]
        vn = [tuple(map(float, x.split()[1:])) for x in texte.splitlines() if x.startswith("vn ")]
        for face in (x for x in texte.splitlines() if x.startswith("f ")):
            idx = [int(c.split("//")[0]) - 1 for c in face.split()[1:]]
            n = vn[int(face.split()[1].split("//")[1]) - 1]
            a, b, c = (v[i] for i in idx)
            u = [b[k] - a[k] for k in range(3)]
            w = [c[k] - a[k] for k in range(3)]
            croix = (u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0])
            self.assertGreater(sum(croix[k] * n[k] for k in range(3)), 0.0, face)

    def test_le_texte_est_stable(self):
        # Deux fabrications donnent le même octet pour octet : --verifier peut comparer.
        self.assertEqual(mo.texte_obj(fiche("chaise")), mo.texte_obj(fiche("chaise")))

    def test_le_catalogue_refuse_ce_qui_n_est_pas_mesure(self):
        bon = ENTETE + "table_1,table,1.2,0.6,0.75,#8b5a2b,donnees/piece/modeles/table_1.obj\n"
        self.assertEqual(len(mo.lire_catalogue(bon)), 1)
        for mauvais, fragment in (
            ("table_1,table,1.2,0.6,,#8b5a2b,a.obj", "dimension"),
            ("table_1,table,1.2,0,0.75,#8b5a2b,a.obj", "strictement positive"),
            ("table_1,canape,1.2,0.6,0.75,#8b5a2b,a.obj", "forme"),
            ("table_1,table,1.2,0.6,0.75,#8b5a2b,a.gltf", ".obj"),
            ("table_1,table,1.2,0.6,0.75,#8b5a2b", "attendu"),
        ):
            with self.subTest(ligne=mauvais):
                with self.assertRaises(mo.ErreurCatalogue) as e:
                    mo.lire_catalogue(ENTETE + mauvais + "\n")
                self.assertIn(fragment, str(e.exception))

    @unittest.skipUnless(os.path.exists(mo.CATALOGUE), "pas encore de catalogue mesuré dans le dépôt")
    def test_les_modeles_du_depot_sont_a_jour(self):
        self.assertEqual(mo.main(["--verifier"]), 0)


if __name__ == "__main__":
    unittest.main()
