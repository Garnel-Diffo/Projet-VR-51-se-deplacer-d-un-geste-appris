"""Tests de outils/mesurer_panneau.py : lecture du journal, projection de la grille, comptage, cadre du texte.

Le journal, la caméra et les images ci-dessous sont des valeurs de test fabriquées ici (un panneau de test
dont le dessin est la lettre F, asymétrique pour qu'un texte retourné se voie) : aucune capture réelle.
"""

import math
import os
import sys
import tempfile
import unittest
from pathlib import Path

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RACINE, "outils"))

import mesurer_panneau as mp  # noqa: E402
import mesurer_relief as mr  # noqa: E402

LARGEUR_OEIL = 200
HAUTEUR = 200
# La lettre F : 5 colonnes, 7 rangées.
GRILLE_F = ["#####", "#....", "#....", "####.", "#....", "#....", "#...."]

CAMERA_TEXTE = ("[Salle] camera gauche : position 0 0 0 ; avant 0 0 -1 ; haut 0 1 0 ; champ -45 45 45 -45\n"
                "[Salle] camera droite : position 0 0 0 ; avant 0 0 -1 ; haut 0 1 0 ; champ -45 45 45 -45\n")


def journal(cellule=0.1, profondeur=4.0, grille=GRILLE_F, nom="essai"):
    """Un journal de test : un panneau de face à `profondeur` m, centré sur l'axe de la caméra."""
    colonnes, rangees = len(grille[0]), len(grille)
    origine_x = -colonnes * cellule / 2.0
    origine_y = rangees * cellule / 2.0
    texte = CAMERA_TEXTE
    texte += (f"[Salle] panneau {nom} : centre 0.000000 0.000000 {-profondeur:.6f} ; droite 1.000000 0.000000 0.000000 ; "
              f"haut 0 1 0 ; normale 0.000000 0.000000 1.000000 ; cellule {cellule:.6f} ; "
              f"origine {origine_x:.6f} {origine_y:.6f} ; colonnes {colonnes} ; rangees {rangees} ; relief 0.003000 ; "
              "fond 0.0627 0.0824 0.1098 ; encre 0.9804 0.9804 0.9804\n")
    for r, ligne in enumerate(grille):
        texte += f"[Salle] grille {nom} {r:03d} {ligne}\n"
    return texte


def ecrire_image(chemin, panneau, grille_dessinee, decalage_x=0):
    """Une capture de test : fond noir, chaque cellule allumée de `grille_dessinee` en blanc, dans les deux yeux."""
    camera = {"position": (0.0, 0.0, 0.0), "avant": (0.0, 0.0, -1.0), "haut": (0.0, 1.0, 0.0),
              "champ": (-45.0, 45.0, 45.0, -45.0)}
    largeur = 2 * LARGEUR_OEIL
    pixels = [bytearray(3 * largeur) for _ in range(HAUTEUR)]
    for r, ligne in enumerate(grille_dessinee):
        for c, car in enumerate(ligne):
            if car != "#":
                continue
            try:
                xs, ys = zip(*[mr.projeter(camera, coin, LARGEUR_OEIL, HAUTEUR) for coin in panneau.coins_de_cellule(r, c)])
            except ValueError:
                continue    # derrière la caméra : rien à dessiner
            for oeil in (0, 1):
                for y in range(int(round(min(ys))), int(round(max(ys)))):
                    for x in range(int(round(min(xs))), int(round(max(xs)))):
                        k = 3 * (oeil * LARGEUR_OEIL + x + decalage_x)
                        pixels[y][k:k + 3] = b"\xfa\xfa\xfa"
    mp.ecrire_png_rvb(chemin, largeur, HAUTEUR, [bytes(p) for p in pixels])


class TestJournal(unittest.TestCase):
    def ecrit(self, dossier, texte):
        chemin = Path(dossier) / "journal.txt"
        chemin.write_text(texte, encoding="utf-8")
        return chemin

    def test_lecture_du_panneau_et_de_sa_grille(self):
        with tempfile.TemporaryDirectory() as d:
            panneaux = mp.lire_panneaux(self.ecrit(d, journal()))
        p = panneaux["essai"]
        self.assertEqual((p.colonnes, p.rangees), (5, 7))
        self.assertEqual(p.grille, GRILLE_F)
        self.assertAlmostEqual(p.cellule, 0.1)
        self.assertEqual(p.centre, (0.0, 0.0, -4.0))

    def test_une_grille_incomplete_est_refusee(self):
        texte = journal().rsplit("\n", 2)[0] + "\n"    # la dernière rangée manque
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(ValueError) as e:
                mp.lire_panneaux(self.ecrit(d, texte))
        self.assertIn("incomplète", str(e.exception))

    def test_un_journal_sans_panneau_est_refuse(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(ValueError) as e:
                mp.lire_panneaux(self.ecrit(d, CAMERA_TEXTE))
        self.assertIn("aucune ligne", str(e.exception))

    def test_le_centre_d_une_cellule_est_dans_le_panneau(self):
        with tempfile.TemporaryDirectory() as d:
            p = mp.lire_panneaux(self.ecrit(d, journal()))["essai"]
        x, y, z = p.centre_de_cellule(0, 0)      # la cellule en haut à gauche
        self.assertAlmostEqual(x, -0.25 + 0.05)
        self.assertAlmostEqual(y, 0.35 - 0.05)
        self.assertAlmostEqual(z, -4.0 + 0.003)


class TestMesure(unittest.TestCase):
    def mesurer(self, dessinee, **kw):
        with tempfile.TemporaryDirectory() as d:
            chemin_j = Path(d) / "journal.txt"
            chemin_j.write_text(journal(**kw), encoding="utf-8")
            p = mp.lire_panneaux(chemin_j)["essai"]
            chemin_i = Path(d) / "capture.png"
            ecrire_image(chemin_i, p, dessinee)
            cameras = mr.lire_cameras(chemin_j)
            largeur, hauteur, rangees, octets = mr.lire_png(chemin_i)
            self.assertEqual((largeur, hauteur), (2 * LARGEUR_OEIL, HAUTEUR))
            return mp.mesurer(p, cameras["gauche"], rangees, octets, 0, LARGEUR_OEIL, HAUTEUR, 128.0), p

    def test_un_texte_bien_dessine_est_retrouve_en_entier(self):
        m, _ = self.mesurer(GRILLE_F)
        self.assertEqual(m["cellules_vues"], 35)
        self.assertEqual(m["justes"], 35)
        self.assertEqual(m["allumees_retrouvees"], m["allumees_vues"])

    def test_la_taille_de_la_cellule_est_celle_de_la_projection(self):
        m, _ = self.mesurer(GRILLE_F)
        # 0,1 m à 4 m avec 200 px pour tan(45) * 2 = 2 unités : 200 * 0.1 / (4 * 2) = 2,5 px ; le texte flotte
        # 3 mm devant la face, donc à 3,997 m : 200 * 0.1 / (3,997 * 2).
        attendu = 200.0 * 0.1 / (3.997 * 2.0)
        self.assertAlmostEqual(m["cellule_px"][0], attendu, places=6)
        self.assertAlmostEqual(m["cellule_px"][1], attendu, places=6)

    def test_le_cadre_du_texte_est_celui_prevu(self):
        m, _ = self.mesurer(GRILLE_F)
        for prevu, mesure in zip(m["boite_prevue"], m["boite_mesuree"]):
            self.assertLessEqual(abs(prevu - mesure), 1.0)

    def test_un_texte_retourne_est_vu_comme_faux(self):
        retournee = [ligne[::-1] for ligne in GRILLE_F]
        m, _ = self.mesurer(retournee)
        self.assertLess(m["justes"] / m["cellules_vues"], 0.85)

    def test_un_texte_tourne_de_cote_est_vu_comme_faux(self):
        renversee = GRILLE_F[::-1]
        m, _ = self.mesurer(renversee)
        self.assertLess(m["justes"] / m["cellules_vues"], 0.85)

    def test_un_panneau_hors_de_l_image_n_a_pas_de_cellule_vue(self):
        m, _ = self.mesurer(GRILLE_F, profondeur=-4.0)     # derrière la caméra
        self.assertEqual(m["cellules_vues"], 0)

    def test_le_recadrage_est_un_png_de_la_bonne_taille(self):
        with tempfile.TemporaryDirectory() as d:
            chemin_j = Path(d) / "journal.txt"
            chemin_j.write_text(journal(), encoding="utf-8")
            p = mp.lire_panneaux(chemin_j)["essai"]
            chemin_i = Path(d) / "capture.png"
            ecrire_image(chemin_i, p, GRILLE_F)
            cameras = mr.lire_cameras(chemin_j)
            _, _, rangees, octets = mr.lire_png(chemin_i)
            m = mp.mesurer(p, cameras["gauche"], rangees, octets, 0, LARGEUR_OEIL, HAUTEUR, 128.0)
            sortie = Path(d) / "recadrage.png"
            l, h = mp.recadrer(sortie, rangees, octets, 0, LARGEUR_OEIL, HAUTEUR, m["boite_prevue"], 3)
            self.assertEqual(mr.taille_png(sortie), (3 * l, 3 * h))

    def test_la_luminance_est_celle_de_la_norme(self):
        rangees = [bytearray(b"\xff\x00\x00\x00\xff\x00\x00\x00\xff")]
        self.assertAlmostEqual(mp.luminance(rangees, 3, 0, 0), 0.299 * 255)
        self.assertAlmostEqual(mp.luminance(rangees, 3, 1, 0), 0.587 * 255)
        self.assertAlmostEqual(mp.luminance(rangees, 3, 2, 0), 0.114 * 255)


if __name__ == "__main__":
    unittest.main()
