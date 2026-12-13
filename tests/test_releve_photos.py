"""Tests de donnees/releve_photos : la salle estimée d'après des photos, en attendant le mètre ruban.

La disposition (rien ne se traverse, rien n'est en l'air) est vérifiée en C++ par
tests/cpp/test_objets.cpp. Ici : chaque fichier se dit estimation, les modèles sont à jour, les
deux rangées ont leurs quatre places de chaque côté, et rien de tout cela ne passe pour une mesure.
"""

import contextlib
import io
import os
import sys
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RACINE, "outils"))

import modeler_objets as mo  # noqa: E402

RELEVE = os.path.join(RACINE, "donnees", "releve_photos")
CATALOGUE = os.path.join(RELEVE, "objets.csv")


def texte(nom):
    with open(os.path.join(RELEVE, nom), encoding="utf-8") as f:
        return f.read()


class TestRelevePhotos(unittest.TestCase):
    def test_chaque_fichier_dit_qu_il_est_une_estimation(self):
        for nom in ("cotes.csv", "murs.csv", "objets.csv", "arrangement.csv"):
            with self.subTest(fichier=nom):
                commentaires = [x for x in texte(nom).splitlines() if x.startswith("#")]
                self.assertTrue(any(x.startswith("# ESTIMATION") for x in commentaires), nom)

    def test_les_modeles_sont_a_jour(self):
        fiches = mo.lire_catalogue(texte("objets.csv"))
        for fiche in fiches:
            self.assertTrue(fiche["modele"].startswith("donnees/releve_photos/modeles/"), fiche["nom"])
        with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO(), encoding="utf-8")):
            code = mo.main(["--catalogue", CATALOGUE, "--racine", RACINE, "--verifier"])
        self.assertEqual(code, 0, "relancer outils/modeler_objets.py sur ce catalogue")

    def test_deux_rangees_de_quatre_places_face_a_face(self):
        noms = {fiche["nom"] for fiche in mo.lire_catalogue(texte("objets.csv"))}
        for rangee in ("r1", "r2"):
            for cote in ("porte", "fond"):
                for place in range(1, 5):
                    for sorte in ("bureau", "ordi", "chaise"):
                        self.assertIn(f"{sorte}_{rangee}_{cote}_{place}", noms)

    def test_la_piece_mesuree_ne_reprend_pas_l_estimation(self):
        piece = os.path.join(RACINE, "donnees", "piece")
        for nom in os.listdir(piece):
            if nom.endswith(".csv"):
                with open(os.path.join(piece, nom), encoding="utf-8") as f:
                    contenu = f.read().lower()
                self.assertNotIn("releve_photos", contenu, nom)
                self.assertNotIn("estimation", contenu, nom)


if __name__ == "__main__":
    unittest.main()
