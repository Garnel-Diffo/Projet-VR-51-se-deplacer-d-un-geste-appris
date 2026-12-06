"""Prétraitement d'une trace de geste : la version Python, la référence.

Une trace brute est une suite de (t_ms, x, y, z). Le résultat est un vecteur de
POINTS_PAR_GESTE * 3 nombres, plus la durée et la longueur du tracé.

Le même algorithme est écrit en C++ dans src/geste/pretraitement.cpp. Les deux doivent donner le
même résultat à 1e-9 près (test de parité). Pour que ce soit vrai, les opérations sont faites
dans le même ordre ici et là-bas, en doubles, sans bibliothèque numérique.

Étapes : contrôles, translation (le premier point devient l'origine), rééchantillonnage par
abscisse curviligne, mise à l'échelle par le plus grand côté de la boîte englobante.
"""

import math
from dataclasses import dataclass

from ml.constantes import (
    DIMENSION_VECTEUR,
    ECHANTILLONS_MIN,
    ENTETE_CSV,
    LONGUEUR_MIN_M,
    POINTS_PAR_GESTE,
)

STATUT_OK = "ok"
STATUT_TROP_PEU_DE_POINTS = "trop_peu_de_points"
STATUT_VALEUR_NON_FINIE = "valeur_non_finie"
STATUT_TEMPS_NON_CROISSANT = "temps_non_croissant"
STATUT_TROP_COURT = "trop_court"


@dataclass(frozen=True)
class Pretraitement:
    statut: str
    vecteur: tuple          # DIMENSION_VECTEUR nombres, des zéros si le statut n'est pas "ok"
    duree_ms: float         # 0.0 sauf pour les statuts "ok" et "trop_court"
    longueur_m: float       # idem


def _echec(statut, duree_ms=0.0, longueur_m=0.0):
    return Pretraitement(statut, (0.0,) * DIMENSION_VECTEUR, duree_ms, longueur_m)


def lire_trace_csv(chemin):
    """Lit un essai au format de docs/format-donnees.md. Lève ValueError s'il est mal formé."""
    trace = []
    with open(chemin, "r", encoding="ascii", newline="") as f:
        lignes = f.read().split("\n")
    if lignes and lignes[-1] == "":
        lignes.pop()
    if not lignes or lignes[0].rstrip("\r") != ENTETE_CSV:
        raise ValueError(f"{chemin} : première ligne attendue : {ENTETE_CSV}")
    for numero, ligne in enumerate(lignes[1:], start=2):
        champs = ligne.rstrip("\r").split(",")
        if len(champs) != 4:
            raise ValueError(f"{chemin} ligne {numero} : 4 colonnes attendues, {len(champs)} trouvées")
        try:
            trace.append(tuple(float(c) for c in champs))
        except ValueError:
            raise ValueError(f"{chemin} ligne {numero} : nombre illisible : {ligne!r}") from None
    return trace


def pretraiter(trace):
    """trace : liste de (t_ms, x, y, z). Rend un Pretraitement."""
    n = len(trace)
    if n < ECHANTILLONS_MIN:
        return _echec(STATUT_TROP_PEU_DE_POINTS)
    for e in trace:
        if not (math.isfinite(e[0]) and math.isfinite(e[1]) and math.isfinite(e[2])
                and math.isfinite(e[3])):
            return _echec(STATUT_VALEUR_NON_FINIE)
    for i in range(1, n):
        if not trace[i][0] > trace[i - 1][0]:
            return _echec(STATUT_TEMPS_NON_CROISSANT)

    # Translation : le premier point devient l'origine.
    x0, y0, z0 = trace[0][1], trace[0][2], trace[0][3]
    pts = [(e[1] - x0, e[2] - y0, e[3] - z0) for e in trace]

    # Abscisse curviligne cumulée.
    cumul = [0.0]
    for i in range(1, n):
        dx = pts[i][0] - pts[i - 1][0]
        dy = pts[i][1] - pts[i - 1][1]
        dz = pts[i][2] - pts[i - 1][2]
        cumul.append(cumul[-1] + math.sqrt(dx * dx + dy * dy + dz * dz))
    longueur = cumul[-1]
    duree = trace[-1][0] - trace[0][0]
    if longueur < LONGUEUR_MIN_M:
        return _echec(STATUT_TROP_COURT, duree, longueur)

    # Rééchantillonnage : POINTS_PAR_GESTE points régulièrement espacés le long du tracé.
    pas = longueur / (POINTS_PAR_GESTE - 1)
    sortie = []
    j = 0
    for k in range(POINTS_PAR_GESTE):
        if k == POINTS_PAR_GESTE - 1:
            sortie.append(pts[-1])      # le dernier point est exactement le dernier échantillon
            break
        s = k * pas
        while j < n - 2 and cumul[j + 1] < s:
            j += 1
        segment = cumul[j + 1] - cumul[j]
        t = 0.0 if segment <= 0.0 else (s - cumul[j]) / segment
        a = pts[j]
        b = pts[j + 1]
        sortie.append((a[0] + t * (b[0] - a[0]),
                       a[1] + t * (b[1] - a[1]),
                       a[2] + t * (b[2] - a[2])))

    # Mise à l'échelle : plus grand côté de la boîte englobante.
    cote = 0.0
    for d in range(3):
        cote = max(cote, max(p[d] for p in sortie) - min(p[d] for p in sortie))
    if not cote > 0.0:
        return _echec(STATUT_TROP_COURT, duree, longueur)
    vecteur = tuple(v / cote for p in sortie for v in p)
    return Pretraitement(STATUT_OK, vecteur, duree, longueur)
