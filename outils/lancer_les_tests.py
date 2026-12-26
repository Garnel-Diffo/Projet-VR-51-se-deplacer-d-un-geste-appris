"""Lance tous les tests du dépôt : Python (unittest) puis C++ (compilé à la volée).

Usage, depuis n'importe où :  python outils/lancer_les_tests.py [--exiger-cpp]

Le test C++ a besoin d'un compilateur C++17 : clang++, g++, c++ (variable CXX prioritaire) ou le
module Python « ziglang » (python -m pip install ziglang). Sans compilateur, le test C++ est
signalé « NON TESTÉ » ; avec --exiger-cpp, c'est alors un échec.

Code de retour : 0 si tout ce qui a été lancé passe, 1 sinon.
"""

import os
import shutil
import subprocess
import sys
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(RACINE, "build", "test_cpp" + (".exe" if os.name == "nt" else ""))


def tests_python():
    print("== Tests Python ==")
    sys.path.insert(0, RACINE)
    suite = unittest.defaultTestLoader.discover(os.path.join(RACINE, "tests"))
    resultat = unittest.TextTestRunner(verbosity=1).run(suite)
    return resultat.wasSuccessful()


def trouver_compilateur():
    """Rend la commande de base d'un compilateur C++ (liste), ou None."""
    cxx = os.environ.get("CXX")
    if cxx and shutil.which(cxx):
        return [cxx]
    for nom in ("clang++", "g++", "c++"):
        if shutil.which(nom):
            return [nom]
    sonde = subprocess.run([sys.executable, "-m", "ziglang", "version"],
                           capture_output=True, text=True)
    if sonde.returncode == 0:
        return [sys.executable, "-m", "ziglang", "c++"]
    return None


def tests_cpp(exiger):
    print("== Tests C++ (parité avec Python, cotes, déplacement, objets, panneau, son, boîtes fusionnées) ==")
    compilateur = trouver_compilateur()
    if compilateur is None:
        print("NON TESTÉ : aucun compilateur C++ trouvé (clang++, g++, c++, ou pip install ziglang).")
        return False if exiger else None
    os.makedirs(os.path.dirname(EXE), exist_ok=True)
    print("compilation avec :", "zig c++" if len(compilateur) > 1 else compilateur[0])
    # Chaque test C++ : son fichier et les sources qu'il exerce.
    tests = [
        ("test_pretraitement.cpp", [os.path.join("src", "geste", "pretraitement.cpp")]),
        ("test_cotes.cpp", [os.path.join("src", "piece", "cotes.cpp")]),
        ("test_deplacement.cpp", [os.path.join("src", "interaction", "deplacement", "deplacement.cpp")]),
        ("test_objets.cpp", [os.path.join("src", "interaction", "objets", "objets.cpp"),
                             os.path.join("src", "piece", "cotes.cpp")]),
        ("test_panneau.cpp", [os.path.join("src", "interface", "panneau.cpp"),
                              os.path.join("src", "interface", "police.cpp"),
                              os.path.join("src", "interaction", "objets", "objets.cpp"),
                              os.path.join("src", "piece", "cotes.cpp")]),
        ("test_son.cpp", [os.path.join("src", "interface", "son.cpp"),
                          os.path.join("src", "piece", "cotes.cpp")]),
        ("test_boites.cpp", [os.path.join("src", "interaction", "objets", "objets.cpp"),
                             os.path.join("src", "piece", "cotes.cpp")]),
    ]
    tout_ok = True
    for nom, sources in tests:
        print("--", nom)
        commande = compilateur + [
            "-std=c++17", "-Wall", "-Wextra", "-pedantic", "-I", os.path.join(RACINE, "src"),
            os.path.join(RACINE, "tests", "cpp", nom),
        ] + [os.path.join(RACINE, s) for s in sources] + ["-o", EXE]
        compilation = subprocess.run(commande, cwd=RACINE, capture_output=True, text=True)
        sys.stdout.write(compilation.stdout + compilation.stderr)
        if compilation.returncode != 0:
            print("ÉCHEC de la compilation de", nom)
            tout_ok = False
            continue
        execution = subprocess.run([EXE], cwd=RACINE)
        tout_ok = tout_ok and execution.returncode == 0
    return tout_ok


def main():
    # Même affichage sur tous les terminaux (accents) et sorties dans l'ordre où elles sont écrites.
    sys.stdout.reconfigure(encoding="utf-8", line_buffering=True)
    sys.stderr.reconfigure(encoding="utf-8", line_buffering=True)
    exiger = "--exiger-cpp" in sys.argv[1:]
    python_ok = tests_python()
    cpp_ok = tests_cpp(exiger)
    print("== Bilan ==")
    print("Python :", "ok" if python_ok else "ÉCHEC")
    # None veut dire « non testé » : ce n'est pas un échec, mais ce n'est pas non plus un succès.
    print("C++    :", "NON TESTÉ" if cpp_ok is None else ("ok" if cpp_ok else "ÉCHEC"))
    return 0 if (python_ok and cpp_ok is not False) else 1


if __name__ == "__main__":
    sys.exit(main())
