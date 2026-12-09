"""Valide le dossier donnees/ : disposition des fichiers, format des essais, table des personnes.

Usage, depuis la racine du dépôt :
    python outils/valider_donnees.py [--donnees DOSSIER] [--complet]

Contrôles (voir docs/format-donnees.md) :
  - donnees/personnes.csv : en-tête exact, une ligne par personne, valeurs permises, pas de doublon ;
  - donnees/brutes/<personne>/<geste>/essai_<NN>.csv : personne connue (P01, ...), geste connu,
    numéro d'essai de 01 à 50, fichier lisible au bon format, et prétraitable (ni trop court, ni
    trop peu fourni, temps croissant) ;
  - avec --complet : chaque personne de personnes.csv a ses 5 gestes × 50 essais, numérotés de 01 à 50.

Ce que le validateur ne fait pas : juger si un geste « ressemble » à son nom. On ne trie pas les
essais après coup (voir donnees/README.md).

Code de retour : 0 si aucune erreur, 1 s'il y a des erreurs, 2 si le dossier n'existe pas.
"""

import argparse
import csv
import datetime
import os
import re
import sys

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if RACINE not in sys.path:
    sys.path.insert(0, RACINE)

from ml.constantes import ENTETE_PERSONNES, ESSAIS_PAR_GESTE, GESTES  # noqa: E402
from ml.pretraitement import lire_trace_csv, pretraiter  # noqa: E402

PERSONNE = re.compile(r"^P\d{2}$")
ESSAI = re.compile(r"^essai_(\d{2})\.csv$")
MAINS = ("droite", "gauche")
EXPERIENCES = ("aucune", "occasionnelle", "reguliere")
DISPOSITIFS = ("souris", "pave_tactile")


def lire_personnes(chemin, erreurs):
    """Rend {personne: ligne}. Les problèmes sont ajoutés à la liste erreurs."""
    personnes = {}
    if not os.path.isfile(chemin):
        erreurs.append(f"{chemin} : fichier absent")
        return personnes
    with open(chemin, "r", encoding="ascii", newline="") as f:
        contenu = f.read()
    lignes = contenu.split("\n")
    if lignes and lignes[-1] == "":
        lignes.pop()
    if not lignes or lignes[0].rstrip("\r") != ENTETE_PERSONNES:
        erreurs.append(f"{chemin} ligne 1 : en-tête attendu : {ENTETE_PERSONNES}")
        return personnes
    for numero, ligne in enumerate(lignes[1:], start=2):
        champs = next(csv.reader([ligne.rstrip("\r")]))
        if len(champs) != 6:
            erreurs.append(f"{chemin} ligne {numero} : 6 colonnes attendues, {len(champs)} trouvées")
            continue
        personne, main, experience, dispositif, date, consentement = champs
        if not PERSONNE.match(personne):
            erreurs.append(f"{chemin} ligne {numero} : identifiant {personne!r} (attendu P01, P02...)")
        if personne in personnes:
            erreurs.append(f"{chemin} ligne {numero} : {personne} apparaît deux fois")
        if main not in MAINS:
            erreurs.append(f"{chemin} ligne {numero} : main_dominante {main!r} (permis : {MAINS})")
        if experience not in EXPERIENCES:
            erreurs.append(f"{chemin} ligne {numero} : experience_vr {experience!r} "
                           f"(permis : {EXPERIENCES})")
        if dispositif not in DISPOSITIFS:
            erreurs.append(f"{chemin} ligne {numero} : dispositif {dispositif!r} "
                           f"(permis : {DISPOSITIFS})")
        try:
            datetime.date.fromisoformat(date)
        except ValueError:
            erreurs.append(f"{chemin} ligne {numero} : date {date!r} (attendu AAAA-MM-JJ)")
        if consentement != "oui":
            erreurs.append(f"{chemin} ligne {numero} : consentement doit valoir 'oui' "
                           f"(trouvé {consentement!r})")
        personnes[personne] = ligne
    return personnes


def sous_dossiers(chemin):
    return sorted(n for n in os.listdir(chemin)
                  if os.path.isdir(os.path.join(chemin, n)) and not n.startswith("."))


def valider(donnees, complet=False):
    """Rend (erreurs, comptes) ; comptes[personne][geste] = ensemble des numéros d'essai valides."""
    erreurs = []
    personnes = lire_personnes(os.path.join(donnees, "personnes.csv"), erreurs)
    comptes = {}
    brutes = os.path.join(donnees, "brutes")
    if not os.path.isdir(brutes):
        erreurs.append(f"{brutes} : dossier absent")
        return erreurs, comptes

    for personne in sous_dossiers(brutes):
        dossier_personne = os.path.join(brutes, personne)
        if not PERSONNE.match(personne):
            erreurs.append(f"{dossier_personne} : nom de dossier inattendu (attendu P01, P02...)")
            continue
        if personne not in personnes:
            erreurs.append(f"{dossier_personne} : {personne} n'est pas dans personnes.csv")
        comptes[personne] = {g: set() for g in GESTES}
        for geste in sous_dossiers(dossier_personne):
            dossier_geste = os.path.join(dossier_personne, geste)
            if geste not in GESTES:
                erreurs.append(f"{dossier_geste} : geste inconnu (permis : {', '.join(GESTES)})")
                continue
            for nom in sorted(os.listdir(dossier_geste)):
                fichier = os.path.join(dossier_geste, nom)
                if nom.startswith(".") or os.path.isdir(fichier):
                    continue
                m = ESSAI.match(nom)
                if not m:
                    erreurs.append(f"{fichier} : nom attendu essai_NN.csv (NN sur deux chiffres)")
                    continue
                numero = int(m.group(1))
                if not 1 <= numero <= ESSAIS_PAR_GESTE:
                    erreurs.append(f"{fichier} : numéro d'essai hors de 01 à {ESSAIS_PAR_GESTE}")
                    continue
                try:
                    r = pretraiter(lire_trace_csv(fichier))
                except (ValueError, UnicodeDecodeError, OSError) as e:
                    erreurs.append(f"{fichier} : {e}")
                    continue
                if r.statut != "ok":
                    erreurs.append(f"{fichier} : trace inutilisable ({r.statut})")
                    continue
                comptes[personne][geste].add(numero)

    if complet:
        for personne in sorted(personnes):
            for geste in GESTES:
                presents = comptes.get(personne, {}).get(geste, set())
                manquants = [n for n in range(1, ESSAIS_PAR_GESTE + 1) if n not in presents]
                if manquants:
                    erreurs.append(f"{personne}/{geste} : {len(manquants)} essai(s) manquant(s) ou "
                                   f"invalide(s), à partir de essai_{manquants[0]:02d}")
    return erreurs, comptes


def afficher_bilan(comptes):
    print("Essais valides par personne et par geste (objectif : "
          f"{ESSAIS_PAR_GESTE} chacun)")
    entete = f"{'personne':<10}" + "".join(f"{g:>16}" for g in GESTES)
    print(entete)
    complets = 0
    for personne in sorted(comptes):
        nombres = [len(comptes[personne][g]) for g in GESTES]
        print(f"{personne:<10}" + "".join(f"{n:>16}" for n in nombres))
        if all(n == ESSAIS_PAR_GESTE for n in nombres):
            complets += 1
    print(f"Personnes complètes : {complets} sur {len(comptes)}")


def main(argv=None):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    analyse = argparse.ArgumentParser(description="Valide le dossier donnees/.")
    analyse.add_argument("--donnees", default=os.path.join(RACINE, "donnees"),
                         help="dossier des données (défaut : donnees/ du dépôt)")
    analyse.add_argument("--complet", action="store_true",
                         help="exige 5 gestes x 50 essais pour chaque personne de personnes.csv")
    options = analyse.parse_args(argv)
    if not os.path.isdir(options.donnees):
        print(f"{options.donnees} : dossier introuvable")
        return 2
    erreurs, comptes = valider(options.donnees, options.complet)
    for e in erreurs:
        print("ERREUR :", e)
    afficher_bilan(comptes)
    print(f"{len(erreurs)} erreur(s)")
    return 1 if erreurs else 0


if __name__ == "__main__":
    sys.exit(main())
