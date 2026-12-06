"""Amorce des contributions du binôme : crée ses premiers commits, avec SON identité git.

Usage, à la racine du dépôt cloné :
    python outils/amorce-binome/appliquer.py --a-blanc     (montre ce qui sera fait, ne change rien)
    python outils/amorce-binome/appliquer.py               (le fait, après confirmation)
    python outils/amorce-binome/appliquer.py --oui         (le fait sans demander)

Ce que fait le script (voir LISEZMOI.md) :
  1. vérifie que ton identité git est réglée et que ce n'est pas celle du premier auteur du dépôt ;
  2. copie les documents et le code du dossier fichiers/ à leur place dans le dépôt ;
  3. fait un commit par ensemble (protocole, consentement, validateur, plan d'évaluation) ;
  4. lance les tests ;
  5. retire ce dossier d'amorce dans un dernier commit.

Le script ne pousse rien : le « git push » reste à toi.
"""

import argparse
import filecmp
import os
import shutil
import subprocess
import sys

AMORCE = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(os.path.dirname(AMORCE))
FICHIERS = os.path.join(AMORCE, "fichiers")

COMMITS = [
    ("Ajouter le protocole d'enregistrement des gestes",
     ["docs/protocole-enregistrement.md"]),
    ("Ajouter le modèle de fiche de consentement",
     ["docs/consentement.md"]),
    ("Ajouter le validateur des données brutes et ses tests",
     ["outils/valider_donnees.py", "tests/test_valider_donnees.py"]),
    ("Écrire le plan d'évaluation de la reconnaissance",
     ["docs/plan-evaluation.md"]),
]
MESSAGE_FINAL = "Retirer l'amorce des contributions du binôme, devenue inutile"
LIGNES_UTILES_MIN = 10


def git(*arguments, controle=True):
    r = subprocess.run(["git", "-C", RACINE, *arguments], capture_output=True, text=True,
                       encoding="utf-8")
    if controle and r.returncode != 0:
        raise SystemExit(f"ÉCHEC : git {' '.join(arguments)}\n{r.stdout}{r.stderr}")
    return r.stdout.strip()


def lignes_utiles_du_dernier_commit():
    """Lignes ajoutées non vides par le dernier commit."""
    diff = git("show", "--format=", "-U0", "HEAD")
    return sum(1 for ligne in diff.split("\n")
               if ligne.startswith("+") and not ligne.startswith("+++") and ligne[1:].strip())


def verifier_identite():
    nom = git("config", "user.name", controle=False)
    email = git("config", "user.email", controle=False)
    if not nom or not email:
        raise SystemExit(
            "Ton identité git n'est pas réglée. Fais d'abord (avec TON adresse, celle que tu "
            "déclares sur la plateforme) :\n"
            '  git config user.name "ton-compte-github"\n'
            '  git config user.email "ton.adresse@exemple.com"')
    premier = git("log", "--max-parents=0", "--format=%ae", controle=False).split("\n")[0]
    if premier and email.lower() == premier.lower():
        raise SystemExit(
            f"L'adresse {email} est celle du premier auteur du dépôt : les commits seraient "
            "attribués à l'autre membre de l'équipe. Règle TON adresse avec "
            '`git config user.email "ton.adresse@exemple.com"` puis relance.')
    return nom, email


def main():
    analyse = argparse.ArgumentParser(description="Amorce des contributions du binôme.")
    analyse.add_argument("--a-blanc", action="store_true", help="n'écrit rien, montre le plan")
    analyse.add_argument("--oui", action="store_true", help="ne demande pas confirmation")
    options = analyse.parse_args()
    for flux in (sys.stdout, sys.stderr):
        if hasattr(flux, "reconfigure"):
            flux.reconfigure(encoding="utf-8")

    if not os.path.isdir(os.path.join(RACINE, ".git")):
        raise SystemExit("Ce dossier n'est pas un dépôt git cloné (pas de .git à la racine).")
    if not os.path.isdir(FICHIERS):
        raise SystemExit("L'amorce est déjà appliquée (le dossier fichiers/ n'existe plus).")

    nom, email = verifier_identite()
    branche = git("rev-parse", "--abbrev-ref", "HEAD")
    print(f"Dépôt   : {RACINE}")
    print(f"Branche : {branche}")
    print(f"Auteur des commits : {nom} <{email}>")
    print("Commits prévus :")
    for message, chemins in COMMITS:
        print(f"  - {message}  ({', '.join(chemins)})")
    print(f"  - {MESSAGE_FINAL}")
    if options.a_blanc:
        print("À blanc : rien n'a été modifié.")
        return 0
    if git("status", "--porcelain"):
        raise SystemExit("Le dépôt a des modifications non commitées : commite-les ou annule-les "
                         "d'abord (git status).")
    if not options.oui:
        if input("Faire ces commits avec cette identité ? [o/N] ").strip().lower() not in ("o", "oui"):
            print("Annulé, rien n'a été modifié.")
            return 1

    for message, chemins in COMMITS:
        for relatif in chemins:
            source = os.path.join(FICHIERS, *relatif.split("/"))
            destination = os.path.join(RACINE, *relatif.split("/"))
            if os.path.exists(destination):
                if not filecmp.cmp(source, destination, shallow=False):
                    raise SystemExit(f"{relatif} existe déjà et diffère : je ne l'écrase pas.")
            else:
                os.makedirs(os.path.dirname(destination), exist_ok=True)
                shutil.copyfile(source, destination)
            git("add", relatif)
        if subprocess.run(["git", "-C", RACINE, "diff", "--cached", "--quiet"]).returncode == 0:
            print(f"déjà fait, ignoré : {message}")
            continue
        git("commit", "-q", "-m", message)
        utiles = lignes_utiles_du_dernier_commit()
        avertissement = "" if utiles >= LIGNES_UTILES_MIN else \
            f"  ATTENTION : moins de {LIGNES_UTILES_MIN} lignes utiles"
        print(f"commit : {message} ({utiles} lignes utiles){avertissement}")

    print("Lancement des tests...")
    tests = subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", "tests"],
                           cwd=RACINE)
    if tests.returncode != 0:
        print("ÉCHEC des tests : ne pousse pas. Regarde les messages ci-dessus et préviens le lead.")
        return 1

    git("rm", "-r", "-q", os.path.relpath(AMORCE, RACINE).replace(os.sep, "/"))
    git("commit", "-q", "-m", MESSAGE_FINAL)
    print(f"commit : {MESSAGE_FINAL}")
    print()
    print("Derniers commits (adresse de l'auteur) :")
    print(git("log", "-6", "--format=  %h  %ae  %s"))
    print()
    print("Suite : git pull --rebase   puis   git push")
    return 0


if __name__ == "__main__":
    sys.exit(main())
