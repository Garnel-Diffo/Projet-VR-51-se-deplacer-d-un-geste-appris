"""Évaluation de la reconnaissance de gestes par validation en laissant une personne de côté.

Utilise la bibliothèque standard uniquement et s'appuie sur le prétraitement de
``ml/pretraitement.py``. Le modèle de référence est le plus proche voisin (1-NN)
sur les 96 composantes du vecteur prétraité.

Lancement depuis la racine du dépôt :
    python -m ml.evaluation donnees/brutes
"""

import argparse
import math
import os
import random
import sys
from dataclasses import dataclass

from ml.constantes import GESTES
from ml.pretraitement import STATUT_OK, lire_trace_csv, pretraiter

COLONNE_REJET = len(GESTES)
NB_GESTES = len(GESTES)
NB_COLONNES_MATRICE = NB_GESTES + 1
TEXTE_PANNEAU_VIDE = "RECONNAISSANCE||PAS ENCORE MESURÉE|AUCUNE DONNÉE RÉELLE"


@dataclass(frozen=True)
class Essai:
    """Un essai prétraité associé à une personne et un geste voulu."""

    personne: str
    geste_index: int
    valide: bool
    vecteur: tuple


@dataclass(frozen=True)
class ResultatPersonne:
    """Résultats de l'évaluation pour une personne laissée de côté."""

    personne: str
    nb_essais: int
    taux_reussite: float
    taux_faux_deplacement: float
    taux_rejet: float
    matrice: list


def charger_donnees(dossier_racine):
    """Parcourt ``<dossier_racine>/<personne>/<geste>/essai_*.csv`` et prétraite chaque trace."""
    essais = []
    if not os.path.isdir(dossier_racine):
        return essais

    personnes = sorted(
        nom for nom in os.listdir(dossier_racine)
        if os.path.isdir(os.path.join(dossier_racine, nom))
    )
    for personne in personnes:
        dossier_personne = os.path.join(dossier_racine, personne)
        for geste_idx, geste in enumerate(GESTES):
            dossier_geste = os.path.join(dossier_personne, geste)
            if not os.path.isdir(dossier_geste):
                continue
            fichiers = sorted(
                f for f in os.listdir(dossier_geste)
                if f.startswith("essai_") and f.endswith(".csv")
                and os.path.isfile(os.path.join(dossier_geste, f))
            )
            for fichier in fichiers:
                chemin = os.path.join(dossier_geste, fichier)
                trace = lire_trace_csv(chemin)
                res = pretraiter(trace)
                essais.append(
                    Essai(
                        personne=personne,
                        geste_index=geste_idx,
                        valide=(res.statut == STATUT_OK),
                        vecteur=res.vecteur,
                    )
                )
    return essais


def distance_carree(v1, v2):
    """Distance euclidienne au carré entre deux vecteurs de même dimension."""
    total = 0.0
    for a, b in zip(v1, v2):
        d = a - b
        total += d * d
    return total


def predire_plus_proche_voisin(vecteur, apprentissage):
    """Retourne l'indice du geste du plus proche voisin, ou None si apprentissage vide."""
    meilleur_geste = None
    meilleure_dist = math.inf
    for essai in apprentissage:
        total = 0.0
        for a, b in zip(vecteur, essai.vecteur):
            d = a - b
            total += d * d
            if total >= meilleure_dist:
                break
        else:
            meilleure_dist = total
            meilleur_geste = essai.geste_index
    return meilleur_geste


def matrice_vide():
    """Crée une matrice de confusion 5 x 6 initialisée à zéro."""
    return [[0] * NB_COLONNES_MATRICE for _ in range(NB_GESTES)]


def evaluer_lot(essais_test, apprentissage_valide):
    """Évalue ``essais_test`` avec ``apprentissage_valide`` et renvoie (taux, matrice)."""
    matrice = matrice_vide()
    reussites = 0
    faux_deplacements = 0
    rejets = 0

    for essai in essais_test:
        if not essai.valide:
            prediction = COLONNE_REJET
        else:
            pred = predire_plus_proche_voisin(essai.vecteur, apprentissage_valide)
            prediction = COLONNE_REJET if pred is None else pred

        matrice[essai.geste_index][prediction] += 1
        if prediction == COLONNE_REJET:
            rejets += 1
        elif prediction == essai.geste_index:
            reussites += 1
        else:
            faux_deplacements += 1

    total = len(essais_test)
    if total == 0:
        return 0.0, 0.0, 0.0, matrice
    return (
        100.0 * reussites / total,
        100.0 * faux_deplacements / total,
        100.0 * rejets / total,
        matrice,
    )


def moyenne_et_ecart_type(valeurs):
    """Calcule la moyenne et l'écart-type (population) d'une liste non vide."""
    n = len(valeurs)
    if n == 0:
        return 0.0, 0.0
    moy = sum(valeurs) / n
    var = sum((x - moy) ** 2 for x in valeurs) / n
    return moy, math.sqrt(var)


def evaluer_lopo(essais):
    """Validation en laissant une personne de côté (leave-one-person-out)."""
    personnes = sorted({e.personne for e in essais})
    if len(personnes) < 2 or not essais:
        return [], None

    resultats = []
    matrice_totale = matrice_vide()

    for personne in personnes:
        test_p = [e for e in essais if e.personne == personne]
        train_p = [e for e in essais if e.personne != personne and e.valide]
        t_reussite, t_faux, t_rejet, mat = evaluer_lot(test_p, train_p)
        resultats.append(
            ResultatPersonne(
                personne=personne,
                nb_essais=len(test_p),
                taux_reussite=t_reussite,
                taux_faux_deplacement=t_faux,
                taux_rejet=t_rejet,
                matrice=mat,
            )
        )
        for i in range(NB_GESTES):
            for j in range(NB_COLONNES_MATRICE):
                matrice_totale[i][j] += mat[i][j]

    return resultats, matrice_totale


def evaluer_tirage_hasard(essais, nb_plis=5, graine=42):
    """Validation croisée par tirage au hasard (essais mélangés sans séparer les personnes)."""
    if len(essais) < nb_plis:
        return None
    indices = list(range(len(essais)))
    rng = random.Random(graine)
    rng.shuffle(indices)

    taux_reussites = []
    taux_faux = []
    taux_rejets = []
    taille_pli = len(indices) // nb_plis

    for k in range(nb_plis):
        debut = k * taille_pli
        fin = len(indices) if k == nb_plis - 1 else (k + 1) * taille_pli
        test_idx = set(indices[debut:fin])
        test_lot = [essais[i] for i in range(len(essais)) if i in test_idx]
        train_lot = [essais[i] for i in range(len(essais)) if i not in test_idx and essais[i].valide]
        r, f, rj, _ = evaluer_lot(test_lot, train_lot)
        taux_reussites.append(r)
        taux_faux.append(f)
        taux_rejets.append(rj)

    return (
        moyenne_et_ecart_type(taux_reussites),
        moyenne_et_ecart_type(taux_faux),
        moyenne_et_ecart_type(taux_rejets),
    )


def formater_matrice(matrice):
    """Formate la matrice de confusion 5 x 6 en texte lisible."""
    entetes = list(GESTES) + ["rejete"]
    largeur_label = max(len(g) for g in GESTES) + 2
    largeur_col = max(max(len(h) for h in entetes), 6) + 2

    lignes = []
    ligne_entete = " " * largeur_label + "".join(h.rjust(largeur_col) for h in entetes)
    lignes.append(ligne_entete)
    for i, geste in enumerate(GESTES):
        valeurs = "".join(str(matrice[i][j]).rjust(largeur_col) for j in range(NB_COLONNES_MATRICE))
        lignes.append(geste.ljust(largeur_label) + valeurs)
    return "\n".join(lignes)


def formater_rapport(essais, resultats, matrice_totale, tirage_hasard=None):
    """Produit le rapport texte complet."""
    nb_personnes = len(resultats)
    nb_essais = len(essais)
    lignes = [
        f"Évaluation 1-NN (plus proche voisin) — {nb_personnes} personnes, {nb_essais} essais",
        "",
        "Par personne (validation en laissant une personne de côté) :",
    ]
    for r in resultats:
        lignes.append(
            f"  - {r.personne} ({r.nb_essais} essais) : "
            f"réussite {r.taux_reussite:.1f} %, "
            f"faux déplacements {r.taux_faux_deplacement:.1f} %, "
            f"rejets {r.taux_rejet:.1f} %"
        )

    moy_r, std_r = moyenne_et_ecart_type([r.taux_reussite for r in resultats])
    moy_f, std_f = moyenne_et_ecart_type([r.taux_faux_deplacement for r in resultats])
    moy_rj, std_rj = moyenne_et_ecart_type([r.taux_rejet for r in resultats])

    lignes.extend([
        "",
        f"Ensemble ({nb_personnes} personnes, {nb_essais} essais) :",
        f"  - Réussite          : {moy_r:.1f} % (écart-type {std_r:.1f} %)",
        f"  - Faux déplacements : {moy_f:.1f} % (écart-type {std_f:.1f} %)",
        f"  - Rejets            : {moy_rj:.1f} % (écart-type {std_rj:.1f} %)",
        "",
        f"Matrice de confusion totale ({nb_personnes} personnes, {nb_essais} essais) :",
        formater_matrice(matrice_totale),
    ])

    if tirage_hasard is not None:
        (hr, hrs), (hf, hfs), (hrj, hrjs) = tirage_hasard
        lignes.extend([
            "",
            f"Comparaison tirage au hasard (5 plis, {nb_personnes} personnes, {nb_essais} essais) :",
            f"  - Réussite          : {hr:.1f} % (écart-type {hrs:.1f} %)",
            f"  - Faux déplacements : {hf:.1f} % (écart-type {hfs:.1f} %)",
            f"  - Rejets            : {hrj:.1f} % (écart-type {hrjs:.1f} %)",
        ])

    return "\n".join(lignes)


def formater_texte_panneau(nb_personnes, nb_essais, resultats=None):
    """Formate le texte du panneau ``reconnaissance`` (<= 20 car./ligne, <= 7 lignes)."""
    if nb_personnes < 2 or nb_essais <= 0 or not resultats:
        return TEXTE_PANNEAU_VIDE

    moy_r, _ = moyenne_et_ecart_type([r.taux_reussite for r in resultats])
    moy_f, _ = moyenne_et_ecart_type([r.taux_faux_deplacement for r in resultats])
    moy_rj, _ = moyenne_et_ecart_type([r.taux_rejet for r in resultats])

    return "|".join([
        "RECONNAISSANCE",
        "",
        f"RÉUSSITE : {round(moy_r)} %",
        f"FAUX DÉPLAC. : {round(moy_f)} %",
        f"REJETS : {round(moy_rj)} %",
        f"{nb_personnes} PERS., {nb_essais} ESSAIS",
    ])


def mettre_a_jour_panneau(chemin_csv, texte):
    """Réécrit la seule ligne ``reconnaissance`` d'un fichier panneaux.csv."""
    with open(chemin_csv, "r", encoding="utf-8", newline="") as f:
        contenu = f.read()

    lignes = contenu.splitlines(keepends=True)
    trouve = False
    nouvelles_lignes = []
    for ligne in lignes:
        if ligne.startswith("reconnaissance,"):
            fin = "\r\n" if ligne.endswith("\r\n") else ("\n" if ligne.endswith("\n") else "")
            corps = ligne[:-len(fin)] if fin else ligne
            parties = corps.split(",", 10)
            if len(parties) < 11:
                raise ValueError(f"{chemin_csv} : ligne 'reconnaissance' mal formée")
            parties[10] = texte
            nouvelles_lignes.append(",".join(parties) + fin)
            trouve = True
        else:
            nouvelles_lignes.append(ligne)

    if not trouve:
        raise ValueError(f"{chemin_csv} : aucune ligne 'reconnaissance' trouvée")

    with open(chemin_csv, "w", encoding="utf-8", newline="") as f:
        f.write("".join(nouvelles_lignes))


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Évalue la reconnaissance de gestes par plus proche voisin (LOPO)."
    )
    parser.add_argument("dossier", help="Dossier racine des données (ex. donnees/brutes)")
    parser.add_argument(
        "--panneau",
        metavar="FICHIER",
        help="Met à jour la ligne 'reconnaissance' dans ce fichier panneaux.csv",
    )
    args = parser.parse_args(argv)

    essais = charger_donnees(args.dossier)
    personnes = sorted({e.personne for e in essais})
    if not essais or len(personnes) < 2:
        print(
            f"Évaluation impossible sur '{args.dossier}' : "
            f"{len(personnes)} personne(s) et {len(essais)} essai(s) trouvés "
            f"(il faut au moins 2 personnes et des essais)."
        )
        if args.panneau:
            try:
                mettre_a_jour_panneau(args.panneau, TEXTE_PANNEAU_VIDE)
            except ValueError as err:
                print(str(err), file=sys.stderr)
                return 1
        return 0

    resultats, matrice_totale = evaluer_lopo(essais)
    hasard = evaluer_tirage_hasard(essais)
    print(formater_rapport(essais, resultats, matrice_totale, hasard))
    if args.panneau:
        texte = formater_texte_panneau(len(personnes), len(essais), resultats)
        try:
            mettre_a_jour_panneau(args.panneau, texte)
        except ValueError as err:
            print(str(err), file=sys.stderr)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
