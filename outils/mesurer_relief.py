"""Mesure le relief d'une capture de la salle : où un repère connu de la pièce tombe dans chaque œil.

La capture vient de `salle capturer <image.png> ... 2> journal.txt` : les deux yeux côte à côte dans
l'image, et dans le journal la caméra de chaque œil telle que le rendu l'a reçue (lignes
« camera gauche » et « camera droite »). Pour un repère rouge dont on connaît la position dans la
pièce (par défaut le haut du mètre debout contre le mur du fond), le script :

1. calcule où le repère doit apparaître dans chaque œil (projection en perspective, à partir de la
   caméra du journal) ;
2. mesure où il apparaît (centre des pixels rouges autour de la prévision) ;
3. compare les deux, et la disparité (l'écart horizontal entre les deux yeux, qui fait le relief).

Si chaque œil a bien sa propre caméra, la disparité mesurée suit la disparité calculée. Si les deux
yeux sont dessinés avec la même caméra, la disparité mesurée tombe à zéro (le défaut corrigé le
11 décembre 2026, voir MESURES.md).

Usage :
    python outils/mesurer_relief.py capture.png journal.txt --depot .
    python outils/mesurer_relief.py capture.png journal.txt --point 3.0,0.95,-5.98

Bibliothèque standard seulement (lecture PNG par zlib).
"""

from __future__ import annotations

import argparse
import math
import re
import struct
import sys
import zlib
from pathlib import Path


# ------------------------------------------------------------------------------------------------
# Lecture PNG (8 bits, RVB ou RVBA, sans entrelacement : ce qu'écrit NkImage::SavePNG)
# ------------------------------------------------------------------------------------------------

def taille_png(chemin: Path) -> tuple[int, int]:
    """(largeur, hauteur), lues dans l'en-tête IHDR sans décoder l'image."""
    with open(chemin, "rb") as f:
        debut = f.read(24)
    if debut[:8] != b"\x89PNG\r\n\x1a\n" or debut[12:16] != b"IHDR":
        raise ValueError(f"{chemin} n'est pas un PNG")
    return struct.unpack(">II", debut[16:24])


def lire_png(chemin: Path, rangees_max: int | None = None) -> tuple[int, int, list[bytearray], int]:
    """Rend (largeur, hauteur, rangées, octets par pixel).

    `rangees_max` arrête le décodage après ce nombre de rangées (chaque rangée dépend de la
    précédente, on ne peut pas sauter le haut de l'image, mais on peut s'arrêter avant le bas).
    """
    donnees = chemin.read_bytes()
    if donnees[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{chemin} n'est pas un PNG")
    pos = 8
    largeur = hauteur = 0
    type_couleur = profondeur = entrelace = -1
    idat = bytearray()
    while pos < len(donnees):
        (longueur,) = struct.unpack(">I", donnees[pos:pos + 4])
        nom = donnees[pos + 4:pos + 8]
        corps = donnees[pos + 8:pos + 8 + longueur]
        pos += 12 + longueur
        if nom == b"IHDR":
            largeur, hauteur, profondeur, type_couleur, _, _, entrelace = struct.unpack(">IIBBBBB", corps)
        elif nom == b"IDAT":
            idat += corps
        elif nom == b"IEND":
            break
    if profondeur != 8 or type_couleur not in (2, 6) or entrelace != 0:
        raise ValueError(f"{chemin} : PNG non pris en charge (profondeur {profondeur}, type {type_couleur})")
    octets = 3 if type_couleur == 2 else 4
    brut = zlib.decompress(bytes(idat))
    pas = largeur * octets
    rangees: list[bytearray] = []
    precedente = bytearray(pas)
    i = 0
    for _ in range(hauteur if rangees_max is None else min(hauteur, rangees_max)):
        filtre = brut[i]
        ligne = bytearray(brut[i + 1:i + 1 + pas])
        i += 1 + pas
        # Les filtres de la norme PNG (section 9), chacun dans sa boucle : un test par octet coûtait
        # plusieurs minutes sur la machine A.
        if filtre == 1:
            for x in range(octets, pas):
                ligne[x] = (ligne[x] + ligne[x - octets]) & 0xFF
        elif filtre == 2:
            ligne = bytearray((u + v) & 0xFF for u, v in zip(ligne, precedente))
        elif filtre == 3:
            for x in range(pas):
                a = ligne[x - octets] if x >= octets else 0
                ligne[x] = (ligne[x] + ((a + precedente[x]) >> 1)) & 0xFF
        elif filtre == 4:
            for x in range(pas):
                b = precedente[x]
                if x >= octets:
                    a = ligne[x - octets]
                    c = precedente[x - octets]
                else:
                    a = c = 0
                pa = abs(b - c)          # |p - a| avec p = a + b - c
                pb = abs(a - c)          # |p - b|
                pc = abs(a + b - 2 * c)  # |p - c|
                ligne[x] = (ligne[x] + (a if pa <= pb and pa <= pc else (b if pb <= pc else c))) & 0xFF
        elif filtre != 0:
            raise ValueError(f"filtre PNG inconnu : {filtre}")
        rangees.append(ligne)
        precedente = ligne
    return largeur, hauteur, rangees, octets


# ------------------------------------------------------------------------------------------------
# Caméras du journal et projection
# ------------------------------------------------------------------------------------------------

LIGNE_CAMERA = re.compile(
    r"camera (gauche|droite) : position (\S+) (\S+) (\S+) ; avant (\S+) (\S+) (\S+) ; "
    r"haut (\S+) (\S+) (\S+) ; champ (\S+) (\S+) (\S+) (\S+)"
)


def lire_cameras(journal: Path) -> dict[str, dict[str, tuple[float, ...]]]:
    cameras = {}
    for ligne in journal.read_text(encoding="utf-8", errors="replace").splitlines():
        m = LIGNE_CAMERA.search(ligne)
        if m:
            v = [float(x) for x in m.groups()[1:]]
            cameras[m.group(1)] = {"position": tuple(v[0:3]), "avant": tuple(v[3:6]), "haut": tuple(v[6:9]),
                                   "champ": tuple(v[9:13])}
    if set(cameras) != {"gauche", "droite"}:
        raise ValueError(f"{journal} : les lignes « camera gauche » et « camera droite » manquent "
                         "(lancer salle capturer avec 2> journal.txt)")
    return cameras


def _moins(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _scalaire(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _vectoriel(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _unitaire(a):
    n = math.sqrt(_scalaire(a, a))
    return (a[0] / n, a[1] / n, a[2] / n)


def projeter(camera: dict, point: tuple[float, float, float], largeur: int, hauteur: int) -> tuple[float, float]:
    """Le pixel (x vers la droite, y vers le bas, centres de pixels en k + 0,5) où tombe le point."""
    avant = _unitaire(camera["avant"])
    droite = _unitaire(_vectoriel(avant, camera["haut"]))
    haut = _vectoriel(droite, avant)
    d = _moins(point, camera["position"])
    profondeur = _scalaire(d, avant)
    if profondeur <= 0:
        raise ValueError("le repère est derrière la caméra")
    tx = _scalaire(d, droite) / profondeur
    ty = _scalaire(d, haut) / profondeur
    g, dr, h, b = (math.tan(math.radians(a)) for a in camera["champ"])
    return largeur * (tx - g) / (dr - g), hauteur * (h - ty) / (h - b)


# ------------------------------------------------------------------------------------------------
# Mesure dans l'image
# ------------------------------------------------------------------------------------------------

def est_rouge(r: int, v: int, b: int) -> bool:
    return r >= 140 and v <= 90 and b <= 90 and r - max(v, b) >= 80


def centre_rouge(rangees, octets, x0: int, largeur_oeil: int, hauteur: int, prevu: tuple[float, float],
                 rayon: int) -> tuple[float, float, int]:
    """Centre des pixels rouges dans un carré de côté 2 * rayon autour de la prévision, dans un œil."""
    cx, cy = prevu
    sx = sy = 0.0
    n = 0
    for y in range(max(0, int(cy) - rayon), min(hauteur, int(cy) + rayon + 1)):
        ligne = rangees[y]
        for x in range(max(0, int(cx) - rayon), min(largeur_oeil, int(cx) + rayon + 1)):
            k = (x0 + x) * octets
            if est_rouge(ligne[k], ligne[k + 1], ligne[k + 2]):
                sx += x + 0.5
                sy += y + 0.5
                n += 1
    if n == 0:
        return float("nan"), float("nan"), 0
    return sx / n, sy / n, n


def repere_par_defaut(depot: Path, piece: str = "donnees/piece") -> tuple[float, float, float]:
    """Le haut rouge du mètre debout de salle.cpp : x = largeur / 2, de 0,90 à 1,00 m, 2 cm du mur du fond."""
    cotes = {}
    for ligne in (depot / piece / "cotes.csv").read_text(encoding="utf-8").splitlines()[1:]:
        if ligne.strip() and not ligne.startswith("#"):
            nom, valeur = ligne.split(",")[:2]
            cotes[nom.strip()] = float(valeur)
    return cotes["largeur"] / 2.0, 0.95, -cotes["longueur"] + 0.02


def main(argv: list[str] | None = None) -> int:
    parseur = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parseur.add_argument("capture", type=Path)
    parseur.add_argument("journal", type=Path)
    parseur.add_argument("--point", help="le repère dans la pièce, x,y,z en mètres")
    parseur.add_argument("--depot", type=Path, default=Path("."), help="pour le repère par défaut (cotes.csv)")
    parseur.add_argument("--piece", default="donnees/piece", help="le dossier de la pièce dans le dépôt, comme salle")
    parseur.add_argument("--rayon", type=int, default=25, help="demi-côté de la fenêtre de recherche, en pixels")
    args = parseur.parse_args(argv)

    point = tuple(float(v) for v in args.point.split(",")) if args.point else repere_par_defaut(args.depot, args.piece)
    largeur, hauteur = taille_png(args.capture)
    largeur_oeil = largeur // 2
    cameras = lire_cameras(args.journal)
    prevus = {oeil: projeter(cameras[oeil], point, largeur_oeil, hauteur) for oeil in ("gauche", "droite")}
    bas = max(int(y) for _, y in prevus.values()) + args.rayon + 2
    _, _, rangees, octets = lire_png(args.capture, rangees_max=max(0, bas))

    print(f"repère : ({point[0]:.3f}, {point[1]:.3f}, {point[2]:.3f}) m ; image {largeur} x {hauteur}, "
          f"{largeur_oeil} x {hauteur} par œil")
    resultats = {}
    for i, oeil in enumerate(("gauche", "droite")):
        prevu = prevus[oeil]
        mx, my, n = centre_rouge(rangees, octets, i * largeur_oeil, largeur_oeil, len(rangees), prevu, args.rayon)
        resultats[oeil] = (prevu, (mx, my), n)
        print(f"œil {'droit' if oeil == 'droite' else oeil:6s} : prévu ({prevu[0]:8.2f}, {prevu[1]:8.2f}) px ; mesuré ({mx:8.2f}, {my:8.2f}) px "
              f"sur {n} pixels ; écart ({mx - prevu[0]:+.2f}, {my - prevu[1]:+.2f}) px")
    if any(n == 0 for _, _, n in resultats.values()):
        print("ÉCHEC : repère introuvable dans un œil (agrandir --rayon ou vérifier le point)")
        return 1
    disparite_prevue = resultats["gauche"][0][0] - resultats["droite"][0][0]
    disparite_mesuree = resultats["gauche"][1][0] - resultats["droite"][1][0]
    print(f"disparité (x gauche - x droite) : prévue {disparite_prevue:+.2f} px, mesurée {disparite_mesuree:+.2f} px, "
          f"écart {disparite_mesuree - disparite_prevue:+.2f} px")
    return 0


if __name__ == "__main__":
    sys.exit(main())
