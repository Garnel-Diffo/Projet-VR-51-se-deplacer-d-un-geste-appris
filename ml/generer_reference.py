"""Fabrique la trace SYNTHETIQUE de test et le vecteur de reference du prétraitement.

Usage, depuis la racine du dépôt :  python -m ml.generer_reference

Écrit dans tests/fixtures/ :
  - synthetique_arc_gauche.csv       un quart de cercle vers la gauche, tracé par une formule
  - reference_pretraitement.txt      ce que ml.pretraitement en tire (statut, durée, longueur, 96 valeurs)

Ce n'est PAS un enregistrement de personne : c'est une courbe calculée, qui sert seulement à vérifier
que le code Python et le code C++ font exactement le même calcul. Les vraies données sont dans
donnees/brutes/.

La trace commence par quatre échantillons immobiles (segments de longueur nulle), pour exercer ce
cas limite des deux côtés, et ses temps sont irréguliers (comme ceux d'un vrai rendu).
"""

import math
import os

from ml.constantes import ENTETE_CSV, POINTS_PAR_GESTE
from ml.pretraitement import lire_trace_csv, pretraiter

DOSSIER = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                       "tests", "fixtures")
CSV = os.path.join(DOSSIER, "synthetique_arc_gauche.csv")
REFERENCE = os.path.join(DOSSIER, "reference_pretraitement.txt")


def fabriquer_lignes():
    rayon = 0.2           # mètres
    hauteur = 1.05        # mètres
    immobiles = 4
    pas_arc = 52          # l'arc compte pas_arc + 1 échantillons
    lignes = [ENTETE_CSV]
    total = immobiles + pas_arc + 1
    for k in range(total):
        t = 16.667 * k + 2.0 * math.sin(k)
        if k < immobiles:
            x, y, z = 0.0, hauteur, 0.0
        else:
            theta = (math.pi / 2.0) * (k - immobiles) / pas_arc
            x = -rayon * (1.0 - math.cos(theta))
            y = hauteur + 0.004 * math.sin(5.0 * theta)
            z = -rayon * math.sin(theta)
        lignes.append(f"{t:.3f},{x:.6f},{y:.6f},{z:.6f}")
    return lignes


def main():
    os.makedirs(DOSSIER, exist_ok=True)
    with open(CSV, "w", encoding="ascii", newline="") as f:
        f.write("\n".join(fabriquer_lignes()) + "\n")
    r = pretraiter(lire_trace_csv(CSV))
    assert r.statut == "ok", r.statut
    sortie = [
        "# Reference du pretraitement, fabriquee par ml/generer_reference.py.",
        "# Source : synthetique_arc_gauche.csv (trace SYNTHETIQUE, pas un enregistrement).",
        f"points {POINTS_PAR_GESTE}",
        f"statut {r.statut}",
        f"duree_ms {r.duree_ms!r}",
        f"longueur_m {r.longueur_m!r}",
    ]
    sortie += [f"v {v!r}" for v in r.vecteur]
    with open(REFERENCE, "w", encoding="ascii", newline="") as f:
        f.write("\n".join(sortie) + "\n")
    print(f"écrit {CSV}")
    print(f"écrit {REFERENCE} ({len(r.vecteur)} valeurs)")


if __name__ == "__main__":
    main()
