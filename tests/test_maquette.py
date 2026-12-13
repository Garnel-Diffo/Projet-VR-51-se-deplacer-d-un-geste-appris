"""Tests de donnees/maquette : la salle aux valeurs estimées, qui sert en attendant les mesures.

La disposition (rien ne se traverse, rien n'est en l'air) est vérifiée en C++ par
tests/cpp/test_objets.cpp, avec les mêmes règles que le programme. Ici : la maquette se dit
estimation dans chaque fichier, ses modèles sont à jour, et elle ne se mélange pas avec la pièce
mesurée.
"""

import contextlib
import io
import os
import sys
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RACINE, "outils"))

import modeler_objets as mo  # noqa: E402

MAQUETTE = os.path.join(RACINE, "donnees", "maquette")
CATALOGUE = os.path.join(MAQUETTE, "objets.csv")


def texte(nom):
    with open(os.path.join(MAQUETTE, nom), encoding="utf-8") as f:
        return f.read()


class TestMaquette(unittest.TestCase):
    def test_chaque_fichier_dit_qu_il_n_est_pas_une_mesure(self):
        for nom in ("cotes.csv", "murs.csv", "objets.csv", "arrangement.csv"):
            with self.subTest(fichier=nom):
                commentaires = [x for x in texte(nom).splitlines() if x.startswith("#")]
                self.assertTrue(any(x.startswith("# MAQUETTE") for x in commentaires), nom)

    def test_au_moins_cinq_objets_et_des_modeles_a_jour(self):
        fiches = mo.lire_catalogue(texte("objets.csv"))
        self.assertGreaterEqual(len(fiches), 5)
        for fiche in fiches:
            self.assertTrue(fiche["modele"].startswith("donnees/maquette/modeles/"), fiche["nom"])
        # Une sortie qui accepte reconfigure(), comme celle du terminal : l'outil l'appelle.
        with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO(), encoding="utf-8")):
            code = mo.main(["--catalogue", CATALOGUE, "--racine", RACINE, "--verifier"])
        self.assertEqual(code, 0, "relancer outils/modeler_objets.py sur le catalogue de la maquette")

    def test_la_piece_mesuree_ne_reprend_pas_la_maquette(self):
        # Ce dossier-ci ne doit jamais citer la maquette : ses valeurs viennent du mètre ruban.
        piece = os.path.join(RACINE, "donnees", "piece")
        for nom in os.listdir(piece):
            if nom.endswith(".csv"):
                with open(os.path.join(piece, nom), encoding="utf-8") as f:
                    self.assertNotIn("maquette", f.read().lower(), nom)


if __name__ == "__main__":
    unittest.main()
