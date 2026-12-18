"""Relit le texte d'un panneau dans une capture de la salle, et dit à quelle distance on le lit.

La capture vient de `salle capturer <image.png> ... 2> journal.txt` : les deux yeux côte à côte, et dans le
journal, pour chaque panneau, sa position, ses axes, la taille de sa cellule et la grille des cellules
allumées (lignes « panneau ... » et « grille ... »), plus la caméra de chaque œil. Le script :

1. projette le centre de chaque cellule de la grille dans l'image, avec la caméra du journal (la même
   projection que outils/mesurer_relief.py) ;
2. lit le pixel qui s'y trouve et décide « allumée » s'il est plus clair que le seuil (128 sur 255 : l'encre
   est presque blanche, la planche presque noire) ;
3. compare à la grille : combien de cellules retrouvées, allumées et éteintes ;
4. compare le cadre du texte vu dans l'image (le plus petit rectangle qui contient les pixels clairs de la
   planche) à celui que prévoit la projection : si le texte était retourné, décalé ou à une autre échelle,
   l'écart serait de plusieurs pixels, pas d'un demi-pixel ;
5. donne la taille d'une cellule en pixels, à comparer au critère de panneau.hpp (1,5 pixel).

Ce que la mesure dit : le texte peut-il se **retrouver** dans l'image, cellule par cellule, quand on sait
où regarder. Ce n'est pas la lecture d'une personne, qui n'a pas la grille : la lecture à l'œil est un
autre constat, qui se fait sur le recadrage agrandi (--recadrage).

Usage :
    python outils/mesurer_panneau.py capture.png journal.txt [--panneau NOM] [--seuil 128]
                                    [--recadrage sortie.png --zoom 4 --oeil gauche]

Bibliothèque standard seulement (lecture et écriture PNG par zlib).
"""

from __future__ import annotations

import argparse
import math
import os
import re
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from mesurer_relief import lire_cameras, lire_png, projeter, taille_png  # noqa: E402

NOMBRE = r"(-?\d+(?:\.\d+)?(?:e[+-]?\d+)?)"
LIGNE_PANNEAU = re.compile(
    r"panneau (\w+) : centre " + " ".join([NOMBRE] * 3) + r" ; droite " + " ".join([NOMBRE] * 3) +
    r" ; haut " + " ".join([NOMBRE] * 3) + r" ; normale " + " ".join([NOMBRE] * 3) +
    r" ; cellule " + NOMBRE + r" ; origine " + " ".join([NOMBRE] * 2) + r" ; colonnes (\d+) ; rangees (\d+)"
    r" ; relief " + NOMBRE + r" ; fond " + " ".join([NOMBRE] * 3) + r" ; encre " + " ".join([NOMBRE] * 3))
LIGNE_GRILLE = re.compile(r"grille (\w+) (\d+) ([.#]+)\s*$")


class Panneau:
    def __init__(self, nom, centre, droite, haut, normale, cellule, origine, colonnes, rangees, relief):
        self.nom = nom
        self.centre = centre
        self.droite = droite
        self.haut = haut
        self.normale = normale
        self.cellule = cellule
        self.origine = origine          # le coin haut gauche de la grille, dans le repère du panneau
        self.colonnes = colonnes
        self.rangees = rangees
        self.relief = relief
        self.grille: list[str] = []

    def point(self, u: float, v: float, w: float = 0.0) -> tuple[float, float, float]:
        """Un point du panneau (u vers la droite, v vers le haut, w vers la personne) dans la pièce."""
        return tuple(self.centre[i] + self.droite[i] * u + self.haut[i] * v + self.normale[i] * w for i in range(3))

    def centre_de_cellule(self, rangee: int, colonne: int) -> tuple[float, float, float]:
        u = self.origine[0] + (colonne + 0.5) * self.cellule
        v = self.origine[1] - (rangee + 0.5) * self.cellule
        return self.point(u, v, self.relief)

    def coins_de_cellule(self, rangee: int, colonne: int):
        u0 = self.origine[0] + colonne * self.cellule
        v0 = self.origine[1] - rangee * self.cellule
        c = self.cellule
        return [self.point(u, v, self.relief) for u, v in ((u0, v0), (u0 + c, v0), (u0 + c, v0 - c), (u0, v0 - c))]


def lire_panneaux(journal: Path) -> dict[str, Panneau]:
    """Les panneaux décrits dans le journal, avec leur grille. Lève ValueError s'il n'y en a pas."""
    panneaux: dict[str, Panneau] = {}
    lignes_grille: dict[str, dict[int, str]] = {}
    for ligne in journal.read_text(encoding="utf-8", errors="replace").splitlines():
        m = LIGNE_PANNEAU.search(ligne)
        if m:
            v = [float(x) for x in m.groups()[1:]]
            nom = m.group(1)
            # centre 3, droite 3, haut 3, normale 3, cellule, origine 2, colonnes, rangees, relief
            panneaux[nom] = Panneau(nom, tuple(v[0:3]), tuple(v[3:6]), tuple(v[6:9]), tuple(v[9:12]), v[12],
                                    (v[13], v[14]), int(v[15]), int(v[16]), v[17])
            continue
        g = LIGNE_GRILLE.search(ligne)
        if g:
            lignes_grille.setdefault(g.group(1), {})[int(g.group(2))] = g.group(3)
    for nom, p in panneaux.items():
        rangs = lignes_grille.get(nom, {})
        if sorted(rangs) != list(range(p.rangees)) or any(len(rangs[r]) != p.colonnes for r in rangs):
            raise ValueError(f"{journal} : la grille du panneau {nom} est incomplète "
                             f"(attendu {p.rangees} rangées de {p.colonnes} cellules)")
        p.grille = [rangs[r] for r in range(p.rangees)]
    if not panneaux:
        raise ValueError(f"{journal} : aucune ligne « panneau ... » (lancer salle capturer avec 2> journal.txt, "
                         "dans une pièce qui a un panneaux.csv)")
    return panneaux


def luminance(rangees, octets: int, x: int, y: int) -> float:
    k = x * octets
    ligne = rangees[y]
    return 0.299 * ligne[k] + 0.587 * ligne[k + 1] + 0.114 * ligne[k + 2]


def mesurer(panneau: Panneau, camera: dict, rangees, octets: int, x0: int, largeur_oeil: int, hauteur: int,
            seuil: float) -> dict:
    """Retrouve la grille du panneau dans un œil. Rend les comptes et les mesures (dictionnaire)."""
    vrais_positifs = vrais_negatifs = faux_positifs = faux_negatifs = 0
    somme_claire = somme_sombre = 0.0
    nb_claires = nb_sombres = 0
    boite_prevue = [1e18, 1e18, -1e18, -1e18]   # x0, y0, x1, y1 des cellules allumées, d'après la projection
    for r in range(panneau.rangees):
        for c in range(panneau.colonnes):
            allumee = panneau.grille[r][c] == "#"
            try:
                px, py = projeter(camera, panneau.centre_de_cellule(r, c), largeur_oeil, hauteur)
                if allumee:
                    for coin in panneau.coins_de_cellule(r, c):
                        cx, cy = projeter(camera, coin, largeur_oeil, hauteur)
                        boite_prevue = [min(boite_prevue[0], cx), min(boite_prevue[1], cy),
                                        max(boite_prevue[2], cx), max(boite_prevue[3], cy)]
            except ValueError:
                continue   # derrière la caméra
            ix, iy = int(math.floor(px)), int(math.floor(py))
            if not (0 <= ix < largeur_oeil and 0 <= iy < hauteur):
                continue
            y = luminance(rangees, octets, x0 + ix, iy)
            vue = y > seuil
            if allumee:
                somme_claire += y
                nb_claires += 1
                vrais_positifs += vue
                faux_negatifs += not vue
            else:
                somme_sombre += y
                nb_sombres += 1
                faux_positifs += vue
                vrais_negatifs += not vue
    total = vrais_positifs + vrais_negatifs + faux_positifs + faux_negatifs
    res = {
        "cellules_vues": total,
        "cellules": panneau.rangees * panneau.colonnes,
        "allumees_vues": nb_claires,
        "justes": vrais_positifs + vrais_negatifs,
        "allumees_retrouvees": vrais_positifs,
        "eteintes_retrouvees": vrais_negatifs,
        "eteintes_vues": nb_sombres,
        "luminance_allumees": somme_claire / nb_claires if nb_claires else float("nan"),
        "luminance_eteintes": somme_sombre / nb_sombres if nb_sombres else float("nan"),
        "boite_prevue": tuple(boite_prevue) if nb_claires else None,
    }
    # La taille d'une cellule dans l'image : l'écart entre les centres de deux cellules voisines, au milieu.
    r0, c0 = panneau.rangees // 2, max(0, panneau.colonnes // 2 - 1)
    try:
        a = projeter(camera, panneau.centre_de_cellule(r0, c0), largeur_oeil, hauteur)
        b = projeter(camera, panneau.centre_de_cellule(r0, c0 + 1), largeur_oeil, hauteur)
        d = projeter(camera, panneau.centre_de_cellule(r0 + 1, c0), largeur_oeil, hauteur)
        res["cellule_px"] = (math.hypot(b[0] - a[0], b[1] - a[1]), math.hypot(d[0] - a[0], d[1] - a[1]))
    except ValueError:
        res["cellule_px"] = None
    # Le cadre du texte tel qu'on le voit : les pixels clairs dans la zone de la planche, un peu élargie.
    if res["boite_prevue"] is not None:
        bx0, by0, bx1, by1 = res["boite_prevue"]
        marge = 3
        xs0, xs1 = max(0, int(bx0) - marge), min(largeur_oeil - 1, int(bx1) + marge)
        ys0, ys1 = max(0, int(by0) - marge), min(hauteur - 1, int(by1) + marge)
        mx0 = my0 = 1e18
        mx1 = my1 = -1e18
        n = 0
        for y in range(ys0, ys1 + 1):
            for x in range(xs0, xs1 + 1):
                if luminance(rangees, octets, x0 + x, y) > seuil:
                    n += 1
                    mx0, mx1 = min(mx0, x), max(mx1, x + 1)
                    my0, my1 = min(my0, y), max(my1, y + 1)
        res["boite_mesuree"] = (mx0, my0, mx1, my1) if n else None
        res["pixels_clairs"] = n
    return res


# ------------------------------------------------------------------------------------------------
# Recadrage agrandi, pour lire à l'œil
# ------------------------------------------------------------------------------------------------

def ecrire_png_rvb(chemin: Path, largeur: int, hauteur: int, rangees: list[bytes]) -> None:
    brut = b"".join(b"\x00" + r for r in rangees)

    def bloc(nom: bytes, corps: bytes) -> bytes:
        return struct.pack(">I", len(corps)) + nom + corps + struct.pack(">I", zlib.crc32(nom + corps) & 0xFFFFFFFF)

    donnees = (b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", largeur, hauteur, 8, 2, 0, 0, 0)) +
               bloc(b"IDAT", zlib.compress(brut, 6)) + bloc(b"IEND", b""))
    chemin.write_bytes(donnees)


def recadrer(chemin_sortie: Path, rangees, octets: int, x0: int, largeur_oeil: int, hauteur: int,
             boite: tuple[float, float, float, float], zoom: int, marge: int = 6) -> tuple[int, int]:
    """Enregistre la zone `boite` (pixels de l'œil) agrandie `zoom` fois, au plus proche voisin."""
    bx0, by0 = max(0, int(boite[0]) - marge), max(0, int(boite[1]) - marge)
    bx1, by1 = min(largeur_oeil, int(boite[2]) + marge), min(hauteur, int(boite[3]) + marge)
    sortie = []
    for y in range(by0, by1):
        ligne = rangees[y]
        pixels = bytearray()
        for x in range(bx0, bx1):
            k = (x0 + x) * octets
            pixels += bytes(ligne[k:k + 3]) * zoom
        for _ in range(zoom):
            sortie.append(bytes(pixels))
    ecrire_png_rvb(chemin_sortie, (bx1 - bx0) * zoom, (by1 - by0) * zoom, sortie)
    return bx1 - bx0, by1 - by0


# ------------------------------------------------------------------------------------------------

def main(argv: list[str] | None = None) -> int:
    parseur = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parseur.add_argument("capture", type=Path)
    parseur.add_argument("journal", type=Path)
    parseur.add_argument("--panneau", help="le nom d'un panneau (tous par défaut)")
    parseur.add_argument("--seuil", type=float, default=128.0, help="luminance au-dessus de laquelle une cellule est allumée")
    parseur.add_argument("--oeil", choices=("gauche", "droite"), default="gauche", help="l'œil du recadrage")
    parseur.add_argument("--recadrage", type=Path, help="écrire le recadrage agrandi du panneau (un seul panneau)")
    parseur.add_argument("--zoom", type=int, default=4)
    args = parseur.parse_args(argv)

    panneaux = lire_panneaux(args.journal)
    if args.panneau:
        if args.panneau not in panneaux:
            print(f"ÉCHEC : le panneau « {args.panneau} » n'est pas dans le journal ({', '.join(panneaux)})")
            return 1
        panneaux = {args.panneau: panneaux[args.panneau]}
    cameras = lire_cameras(args.journal)
    largeur, hauteur = taille_png(args.capture)
    largeur_oeil = largeur // 2
    _, _, rangees, octets = lire_png(args.capture)
    print(f"capture {args.capture.name} : {largeur} x {hauteur}, {largeur_oeil} x {hauteur} par œil ; seuil {args.seuil:.0f}")
    code = 0
    for oeil, x0 in (("gauche", 0), ("droite", largeur_oeil)):
        for p in panneaux.values():
            m = mesurer(p, cameras[oeil], rangees, octets, x0, largeur_oeil, hauteur, args.seuil)
            nom_oeil = "droit" if oeil == "droite" else "gauche"
            cp = m["cellule_px"]
            if m["cellules_vues"] == 0:
                print(f"œil {nom_oeil:6s} {p.nom} : hors de l'image")
                continue
            cellule = f"{cp[0]:.2f} x {cp[1]:.2f} px" if cp else "?"
            juste = 100.0 * m["justes"] / m["cellules_vues"]
            rappel = 100.0 * m["allumees_retrouvees"] / m["allumees_vues"] if m["allumees_vues"] else float("nan")
            specif = 100.0 * m["eteintes_retrouvees"] / m["eteintes_vues"] if m["eteintes_vues"] else float("nan")
            print(f"œil {nom_oeil:6s} {p.nom} : cellule {cellule} ; {m['cellules_vues']}/{m['cellules']} cellules dans l'image ; "
                  f"retrouvées {juste:.1f} % (allumées {rappel:.1f} %, éteintes {specif:.1f} %) ; "
                  f"luminance allumées {m['luminance_allumees']:.0f}, éteintes {m['luminance_eteintes']:.0f}")
            if m.get("boite_mesuree") and m.get("boite_prevue"):
                bp, bm = m["boite_prevue"], m["boite_mesuree"]
                ecarts = [bm[0] - bp[0], bm[1] - bp[1], bm[2] - bp[2], bm[3] - bp[3]]
                print(f"           cadre du texte : prévu ({bp[0]:.1f}, {bp[1]:.1f}) - ({bp[2]:.1f}, {bp[3]:.1f}) ; "
                      f"mesuré ({bm[0]}, {bm[1]}) - ({bm[2]}, {bm[3]}) ; écarts gauche/haut/droite/bas "
                      f"{ecarts[0]:+.1f} {ecarts[1]:+.1f} {ecarts[2]:+.1f} {ecarts[3]:+.1f} px")
            if args.recadrage and oeil == args.oeil and m.get("boite_prevue"):
                if len(panneaux) != 1:
                    print("ÉCHEC : --recadrage demande --panneau (un seul panneau)")
                    return 1
                l, h = recadrer(args.recadrage, rangees, octets, x0, largeur_oeil, hauteur, m["boite_prevue"], args.zoom)
                print(f"           recadrage {args.recadrage} : {l} x {h} px agrandis {args.zoom} fois")
    return code


if __name__ == "__main__":
    sys.exit(main())
