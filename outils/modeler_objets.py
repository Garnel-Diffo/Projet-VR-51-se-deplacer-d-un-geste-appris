"""Fabrique le modèle .obj de chaque objet du catalogue, à ses dimensions du catalogue.

Usage, depuis la racine du dépôt :
    python outils/modeler_objets.py                  écrit les modèles de donnees/piece/objets.csv
    python outils/modeler_objets.py --verifier       vérifie que les modèles du dépôt sont à jour
    python outils/modeler_objets.py --catalogue C --racine R
                                                     un autre catalogue ; les chemins des modèles
                                                     sont relatifs à R (par défaut, la racine du dépôt)

Le catalogue (une ligne par objet réel de la pièce) :
    nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele
Des objets de même forme et de mêmes dimensions peuvent désigner le même fichier de modèle.

Les DIMENSIONS HORS TOUT viennent du catalogue : mesurées au mètre ruban pour la pièce réelle
(donnees/piece, voir docs/PIECE.md), estimées pour la maquette (donnees/maquette). Les proportions
internes (épaisseur d'un plateau, section d'un pied, hauteur d'une assise) sont des choix de modèle,
écrits ci-dessous, et ne sont pas présentées comme des mesures. Le modèle tient exactement dans la
boîte hors tout : le programme de la salle le vérifie au chargement (à 2 cm près, la limite du cadre).

Le repère d'un modèle est celui de src/interaction/objets/objets.hpp : origine au centre de la base,
longueur selon x, hauteur selon y, largeur selon z ; l'avant de l'objet (le côté où l'on s'assoit,
l'écran qu'on regarde) est vers -z, comme l'avant de la scène.

Bibliothèque standard seulement.
"""

import argparse
import os
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CATALOGUE = os.path.join(RACINE, "donnees", "piece", "objets.csv")
FORMES = ("table", "chaise", "armoire", "ecran", "boite", "bureau", "ordinateur", "fauteuil")
COLONNES = ["nom", "forme", "longueur_m", "largeur_m", "hauteur_m", "couleur", "modele"]


class ErreurCatalogue(ValueError):
    pass


def lire_catalogue(texte):
    """Rend la liste des fiches (dictionnaires) ; mêmes règles que ParserCatalogue en C++."""
    fiches = []
    for numero, brute in enumerate(texte.splitlines(), start=1):
        ligne = brute.strip()
        if not ligne or ligne.startswith("#"):
            continue
        champs = [c.strip() for c in ligne.split(",")]
        if len(champs) != len(COLONNES):
            raise ErreurCatalogue(f"ligne {numero} : attendu « {','.join(COLONNES)} »")
        if champs[0] == "nom":
            continue
        fiche = dict(zip(COLONNES, champs))
        if fiche["forme"] not in FORMES:
            raise ErreurCatalogue(f"ligne {numero} : forme « {fiche['forme']} » inconnue")
        for cle in ("longueur_m", "largeur_m", "hauteur_m"):
            try:
                valeur = float(fiche[cle])
            except ValueError:
                raise ErreurCatalogue(f"ligne {numero} : « {fiche[cle]} » n'est pas une dimension en mètres")
            if not valeur > 0.0 or valeur != valeur or valeur == float("inf"):
                raise ErreurCatalogue(f"ligne {numero} : « {fiche[cle]} » doit être strictement positive")
            fiche[cle] = valeur
        if not fiche["modele"].endswith(".obj"):
            raise ErreurCatalogue(f"ligne {numero} : le modèle doit être un fichier .obj")
        if any(f["nom"] == fiche["nom"] for f in fiches):
            raise ErreurCatalogue(f"ligne {numero} : l'objet « {fiche['nom']} » est déjà dans le catalogue")
        fiches.append(fiche)
    if not fiches:
        raise ErreurCatalogue("le catalogue ne contient aucun objet")
    return fiches


# ---------------------------------------------------------------------------------------------
# Les pièces d'un modèle : des pavés, chacun donné par ses bornes (x0, x1, y0, y1, z0, z1).
# ---------------------------------------------------------------------------------------------

def pieces(forme, L, l, h):
    """Les pavés d'une forme aux dimensions hors tout L (x), l (z), h (y)."""
    x0, x1, z0, z1 = -L / 2, L / 2, -l / 2, l / 2
    if forme == "boite" or forme == "armoire":
        # Une armoire est un pavé plein : ses portes et poignées ne changent ni l'encombrement ni
        # la façon de la saisir.
        return [("corps", (x0, x1, 0.0, h, z0, z1))]
    if forme == "table":
        e = min(0.03, h / 10)                     # épaisseur du plateau (choix de modèle)
        p = min(0.05, L / 8, l / 8)               # section des pieds (choix de modèle)
        resultat = [("plateau", (x0, x1, h - e, h, z0, z1))]
        for nom, (a, b) in (("pied_avant_gauche", (x0, z0)), ("pied_avant_droit", (x1 - p, z0)),
                            ("pied_arriere_gauche", (x0, z1 - p)), ("pied_arriere_droit", (x1 - p, z1 - p))):
            resultat.append((nom, (a, a + p, 0.0, h - e, b, b + p)))
        return resultat
    if forme == "chaise":
        assise = 0.5 * h                          # dessus de l'assise à mi-hauteur (choix de modèle)
        e = min(0.03, h / 20)                     # épaisseur de l'assise et du dossier
        p = min(0.035, L / 8, l / 8)              # section des pieds
        resultat = [("assise", (x0, x1, assise - e, assise, z0, z1)),
                    ("dossier", (x0, x1, assise, h, z1 - e, z1))]   # le dossier est à l'arrière (+z)
        for nom, (a, b) in (("pied_avant_gauche", (x0, z0)), ("pied_avant_droit", (x1 - p, z0)),
                            ("pied_arriere_gauche", (x0, z1 - p)), ("pied_arriere_droit", (x1 - p, z1 - p))):
            resultat.append((nom, (a, a + p, 0.0, assise - e, b, b + p)))
        return resultat
    if forme == "ecran":
        socle = min(0.02, h / 10)                 # épaisseur du pied posé sur la table
        dalle = 0.7 * h                           # hauteur de la dalle (choix de modèle)
        epaisseur = min(0.05, l)                  # épaisseur de la dalle
        cou = min(0.04, L / 4, l)                 # section du support
        return [("socle", (-L / 5, L / 5, 0.0, socle, z0, z1)),
                ("support", (-cou / 2, cou / 2, socle, h - dalle, -cou / 2, cou / 2)),
                ("dalle", (x0, x1, h - dalle, h, -epaisseur / 2, epaisseur / 2))]
    if forme == "bureau":
        # Un bureau informatique : deux flancs ouverts, un plateau, une tablette basse et une
        # tablette à clavier tirée vers l'avant (-z). Proportions choisies pour le modèle.
        e = min(0.03, h / 25)                     # épaisseur des planches
        p = min(0.04, L / 12, l / 12)             # section des montants
        retrait = 0.2 * l                         # le plateau est en retrait de la tablette à clavier
        resultat = [("plateau", (x0, x1, h - e, h, z0 + retrait, z1)),
                    ("clavier", (x0 + p, x1 - p, 0.87 * h - e, 0.87 * h, z0, z0 + 0.5 * l)),
                    ("tablette", (x0 + p, x1 - p, 0.18 * h, 0.18 * h + e, z1 - 0.45 * l, z1 - p))]
        for cote, a in (("gauche", x0), ("droit", x1 - p)):
            resultat.append((f"patin_{cote}", (a, a + p, 0.0, p, z0 + retrait, z1)))
            resultat.append((f"montant_avant_{cote}", (a, a + p, p, h - e, z0 + retrait, z0 + retrait + p)))
            resultat.append((f"montant_arriere_{cote}", (a, a + p, p, h - e, z1 - p, z1)))
        return resultat
    if forme == "ordinateur":
        # Une unité centrale à plat et l'écran posé dessus, comme un seul objet à déplacer.
        unite = min(0.10, 0.22 * h)               # hauteur de l'unité centrale
        bas = 0.36 * h                            # bas de la dalle au-dessus de la table
        t = min(0.03, l / 4)                      # épaisseur de la dalle
        cou = min(0.03, L / 16)
        recul = 0.1 * l                           # la dalle est un peu en arrière du milieu
        return [("unite", (-0.35 * L, 0.35 * L, 0.0, unite, z0, z1)),
                ("pied", (-0.2 * L, 0.2 * L, unite, unite + 0.03 * h, -0.2 * l, 0.3 * l)),
                ("cou", (-cou, cou, unite + 0.03 * h, bas, recul, recul + t)),
                ("dalle", (x0, x1, bas, h, recul - t / 2, recul + t / 2))]
    if forme == "fauteuil":
        # Un fauteuil à roulettes : piètement en croix, vérin, assise, dossier à l'arrière (+z).
        c = min(0.05, L / 8, l / 8)               # côté d'une roulette
        d = min(0.025, L / 10, l / 10)            # demi-largeur d'une branche
        e = min(0.06, h / 15)                     # épaisseur de l'assise
        assise = 0.5 * h
        resultat = [("branche_x", (x0, x1, c, c + d, -d, d)),
                    ("branche_z", (-d, d, c, c + d, z0, z1)),
                    ("roulette_gauche", (x0, x0 + c, 0.0, c, -c / 2, c / 2)),
                    ("roulette_droite", (x1 - c, x1, 0.0, c, -c / 2, c / 2)),
                    ("roulette_avant", (-c / 2, c / 2, 0.0, c, z0, z0 + c)),
                    ("roulette_arriere", (-c / 2, c / 2, 0.0, c, z1 - c, z1)),
                    ("verin", (-d, d, c + d, assise - e, -d, d)),
                    ("assise", (0.84 * x0, 0.84 * x1, assise - e, assise, 0.84 * z0, 0.74 * z1)),
                    ("montant", (-d, d, assise, 0.6 * h, 0.66 * z1, 0.74 * z1)),
                    ("dossier", (0.76 * x0, 0.76 * x1, 0.6 * h, h, 0.64 * z1, 0.8 * z1))]
        for cote, a in (("gauche", 0.92 * x0), ("droit", 0.92 * x1 - d)):
            resultat.append((f"accoudoir_{cote}", (a, a + d, 0.68 * h, 0.71 * h, 0.4 * z0, 0.5 * z1)))
            resultat.append((f"support_{cote}", (a, a + d, assise - e, 0.68 * h, 0.1 * z1, 0.25 * z1)))
        return resultat
    raise ErreurCatalogue(f"forme inconnue : {forme}")


# Les six faces d'un pavé : la normale, puis les quatre coins dans l'ordre direct vu de dehors.
_FACES = [
    ((1, 0, 0), [(1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1)]),
    ((-1, 0, 0), [(0, 0, 0), (0, 0, 1), (0, 1, 1), (0, 1, 0)]),
    ((0, 1, 0), [(0, 1, 0), (0, 1, 1), (1, 1, 1), (1, 1, 0)]),
    ((0, -1, 0), [(0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)]),
    ((0, 0, 1), [(0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1)]),
    ((0, 0, -1), [(0, 0, 0), (0, 1, 0), (1, 1, 0), (1, 0, 0)]),
]


def texte_obj(fiche):
    """Le texte .obj (fins de ligne LF) du modèle d'une fiche."""
    L, l, h = fiche["longueur_m"], fiche["largeur_m"], fiche["hauteur_m"]
    modele = os.path.splitext(os.path.basename(fiche["modele"]))[0]
    lignes = [
        f"# {modele} : modèle fabriqué par outils/modeler_objets.py, ne pas modifier à la main.",
        f"# Forme « {fiche['forme']} », dimensions hors tout du catalogue : longueur {L:g} m (x), "
        f"largeur {l:g} m (z), hauteur {h:g} m (y).",
        "# Origine au centre de la base ; l'avant de l'objet est vers -z.",
    ]
    for normale, _ in _FACES:
        lignes.append("vn %d %d %d" % normale)
    sommets = 0
    for nom, (xa, xb, ya, yb, za, zb) in pieces(fiche["forme"], L, l, h):
        lignes.append(f"o {nom}")
        for index_normale, (_, coins) in enumerate(_FACES, start=1):
            premiers = sommets + 1
            for cx, cy, cz in coins:
                x = xb if cx else xa
                y = yb if cy else ya
                z = zb if cz else za
                lignes.append(f"v {x:.6f} {y:.6f} {z:.6f}")
                sommets += 1
            a, b, c, d = premiers, premiers + 1, premiers + 2, premiers + 3
            n = index_normale
            lignes.append(f"f {a}//{n} {b}//{n} {c}//{n}")
            lignes.append(f"f {a}//{n} {c}//{n} {d}//{n}")
    return "\n".join(lignes) + "\n"


def bornes_obj(texte):
    """Les bornes (xmin, xmax, ymin, ymax, zmin, zmax) des sommets d'un texte .obj."""
    xs, ys, zs = [], [], []
    for ligne in texte.splitlines():
        if ligne.startswith("v "):
            _, x, y, z = ligne.split()
            xs.append(float(x))
            ys.append(float(y))
            zs.append(float(z))
    return min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)


def main(arguments=None):
    sys.stdout.reconfigure(encoding="utf-8")
    parseur = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parseur.add_argument("--catalogue", default=CATALOGUE)
    parseur.add_argument("--racine", default=RACINE)
    parseur.add_argument("--verifier", action="store_true",
                         help="ne rien écrire ; échouer si un modèle manque ou n'est pas à jour")
    a = parseur.parse_args(arguments)
    try:
        with open(a.catalogue, encoding="utf-8") as f:
            fiches = lire_catalogue(f.read())
    except (OSError, ErreurCatalogue) as e:
        print(f"catalogue inutilisable : {e}")
        return 1
    en_retard = 0
    for fiche in fiches:
        chemin = os.path.join(a.racine, fiche["modele"])
        texte = texte_obj(fiche)
        if a.verifier:
            try:
                with open(chemin, encoding="utf-8", newline="") as f:
                    a_jour = f.read() == texte
            except OSError:
                a_jour = False
            print(f"{fiche['nom']} : {'à jour' if a_jour else 'ABSENT OU PAS À JOUR'} ({fiche['modele']})")
            en_retard += 0 if a_jour else 1
            continue
        os.makedirs(os.path.dirname(chemin), exist_ok=True)
        with open(chemin, "w", encoding="utf-8", newline="\n") as f:
            f.write(texte)
        xa, xb, ya, yb, za, zb = bornes_obj(texte)
        print(f"{fiche['nom']} : {fiche['modele']} écrit, boîte {xb - xa:.3f} x {yb - ya:.3f} x {zb - za:.3f} m "
              f"(x, y, z)")
    return 1 if en_retard else 0


if __name__ == "__main__":
    sys.exit(main())
