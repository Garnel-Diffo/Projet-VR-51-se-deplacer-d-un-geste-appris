"""Relance l'édition de liens de zig avec /FORCE:MULTIPLE.

Les bibliothèques du kit et la libc++ de zig définissent toutes deux std::bad_function_call : l'édition
de liens normale s'arrête sur ce doublon. On reprend la ligne « lld-link » que zig écrit dans son
journal (ZIG_VERBOSE_LINK=1) et on la relance en acceptant les doublons.

Usage (appelé par outils/construire.sh) :  python relink.py <journal de zig> [interpréteur python]
"""

import re
import subprocess
import sys


def main():
    journal = sys.argv[1]
    python = sys.argv[2] if len(sys.argv) > 2 else sys.executable
    with open(journal, encoding="utf-8", errors="replace") as f:
        texte = f.read()
    ligne = next((l for l in texte.splitlines() if l.startswith("lld-link ")), None)
    if not ligne:
        print("ligne lld-link introuvable dans", journal)
        return 2
    # Les arguments sont séparés par des espaces, mais certains chemins en contiennent : on ne coupe
    # que devant une option (-...) ou un chemin absolu (X:\ ou X:/).
    jetons = re.split(r"\s(?=-|[A-Za-z]:[\\/])", ligne.strip())
    r = subprocess.run([python, "-m", "ziglang", "lld-link"] + jetons[1:] + ["-FORCE:MULTIPLE"],
                       capture_output=True, text=True)
    sortie = (r.stdout + r.stderr).strip()
    print(sortie[-1500:] if sortie else "(sans message)")
    print("relink : code", r.returncode)
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
