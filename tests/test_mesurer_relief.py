"""Tests de outils/mesurer_relief.py : la projection, la lecture PNG et la recherche du repère.

Les caméras, points et images ci-dessous sont des valeurs de test, fabriquées ici.
"""

import os
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RACINE, "outils"))

import mesurer_relief as mr  # noqa: E402

# Une caméra à l'origine, qui regarde vers -z, 45 degrés de chaque côté.
CAMERA = {"position": (0.0, 0.0, 0.0), "avant": (0.0, 0.0, -1.0), "haut": (0.0, 1.0, 0.0),
          "champ": (-45.0, 45.0, 45.0, -45.0)}


def _predicteur(filtre, a, b, c):
    if filtre == 0:
        return 0
    if filtre == 1:
        return a
    if filtre == 2:
        return b
    if filtre == 3:
        return (a + b) // 2
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else (b if pb <= pc else c)


def ecrire_png(chemin, largeur, hauteur, pixels, filtres):
    """PNG RVBA 8 bits ; `filtres` donne le filtre de chaque rangée (0 à 4, norme PNG section 9)."""
    brut = bytearray()
    precedente = bytearray(4 * largeur)
    for y in range(hauteur):
        ligne = bytearray()
        for x in range(largeur):
            ligne += bytes(pixels[y][x])
        codee = bytearray(len(ligne))
        for i in range(len(ligne)):
            a = ligne[i - 4] if i >= 4 else 0
            c = precedente[i - 4] if i >= 4 else 0
            codee[i] = (ligne[i] - _predicteur(filtres[y], a, precedente[i], c)) & 0xFF
        brut += bytes([filtres[y]]) + codee
        precedente = ligne

    def bloc(nom, corps):
        return struct.pack(">I", len(corps)) + nom + corps + struct.pack(">I", zlib.crc32(nom + corps))

    entete = struct.pack(">IIBBBBB", largeur, hauteur, 8, 6, 0, 0, 0)
    Path(chemin).write_bytes(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", entete) + bloc(b"IDAT", zlib.compress(bytes(brut)))
                             + bloc(b"IEND", b""))


class TestProjection(unittest.TestCase):
    def test_le_point_droit_devant_tombe_au_centre(self):
        x, y = mr.projeter(CAMERA, (0.0, 0.0, -2.0), 100, 80)
        self.assertAlmostEqual(x, 50.0)
        self.assertAlmostEqual(y, 40.0)

    def test_a_45_degres_le_point_tombe_au_bord(self):
        x, _ = mr.projeter(CAMERA, (1.0, 0.0, -1.0), 100, 80)
        self.assertAlmostEqual(x, 100.0)
        _, y = mr.projeter(CAMERA, (0.0, 1.0, -1.0), 100, 80)
        self.assertAlmostEqual(y, 0.0)   # en haut de l'image

    def test_deux_yeux_ecartes_donnent_la_disparite_attendue(self):
        # Écart de 0,064 m, point à 2 m : tan = 0,032 de chaque côté, soit 0,032 / 1 * 50 px.
        gauche = dict(CAMERA, position=(-0.032, 0.0, 0.0))
        droite = dict(CAMERA, position=(0.032, 0.0, 0.0))
        xg, _ = mr.projeter(gauche, (0.0, 0.0, -2.0), 100, 80)
        xd, _ = mr.projeter(droite, (0.0, 0.0, -2.0), 100, 80)
        self.assertAlmostEqual(xg - xd, 2 * 0.016 * 50)

    def test_un_point_derriere_la_camera_est_refuse(self):
        with self.assertRaises(ValueError):
            mr.projeter(CAMERA, (0.0, 0.0, 1.0), 100, 80)


class TestImage(unittest.TestCase):
    def test_lecture_png_les_cinq_filtres_et_centre_du_rouge(self):
        largeur, hauteur = 8, 6
        rouge = (230, 30, 30, 255)
        # Un fond qui varie d'un pixel à l'autre, pour que chaque filtre ait quelque chose à prédire.
        pixels = [[((37 * x + 11 * y) % 256, (90 + 13 * x * y) % 256, (200 - 7 * y) % 256, 255)
                   for x in range(largeur)] for y in range(hauteur)]
        for y, x in ((2, 5), (2, 6), (3, 5), (3, 6)):   # un carré rouge de 2 x 2 dans l'œil droit
            pixels[y][x] = rouge
        for y in range(hauteur):                         # et aucun autre rouge
            for x in range(largeur):
                if pixels[y][x] != rouge and mr.est_rouge(*pixels[y][x][:3]):
                    pixels[y][x] = (128, 128, 128, 255)
        with tempfile.TemporaryDirectory() as dossier:
            chemin = Path(dossier) / "essai.png"
            ecrire_png(chemin, largeur, hauteur, pixels, [0, 1, 2, 3, 4, 4])
            self.assertEqual(mr.taille_png(chemin), (largeur, hauteur))
            l, h, rangees, octets = mr.lire_png(chemin)
            _, _, debut, _ = mr.lire_png(chemin, rangees_max=3)
        self.assertEqual((l, h, octets), (largeur, hauteur, 4))
        for y in range(hauteur):
            for x in range(largeur):
                self.assertEqual(tuple(rangees[y][4 * x:4 * x + 4]), pixels[y][x])
        self.assertEqual(debut, rangees[:3])
        # L'œil droit commence à x = 4 : le carré y occupe x = 1 et 2, y = 2 et 3.
        cx, cy, n = mr.centre_rouge(rangees, octets, 4, 4, hauteur, (2.0, 3.0), 3)
        self.assertEqual(n, 4)
        self.assertAlmostEqual(cx, 2.0)
        self.assertAlmostEqual(cy, 3.0)
        _, _, n = mr.centre_rouge(rangees, octets, 0, 4, hauteur, (2.0, 3.0), 3)
        self.assertEqual(n, 0)   # rien de rouge dans l'œil gauche

    def test_lecture_des_cameras_du_journal(self):
        texte = ("[Salle] camera gauche : position 1 2 3 ; avant 0 0 -1 ; haut 0 1 0 ; champ -40 40 35 -35\n"
                 "[Salle] camera droite : position 1.1 2 3 ; avant 0 0 -1 ; haut 0 1 0 ; champ -40 40 35 -35\n")
        with tempfile.TemporaryDirectory() as dossier:
            chemin = Path(dossier) / "journal.txt"
            chemin.write_text(texte, encoding="utf-8")
            cameras = mr.lire_cameras(chemin)
            self.assertEqual(cameras["droite"]["position"], (1.1, 2.0, 3.0))
            self.assertEqual(cameras["gauche"]["champ"], (-40.0, 40.0, 35.0, -35.0))
            chemin.write_text(texte.splitlines()[0], encoding="utf-8")
            with self.assertRaises(ValueError):
                mr.lire_cameras(chemin)


if __name__ == "__main__":
    unittest.main()
