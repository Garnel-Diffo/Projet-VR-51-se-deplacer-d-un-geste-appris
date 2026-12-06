"""Tests du validateur de données (outils/valider_donnees.py).

Les arbres de données de ces tests sont fabriqués dans un dossier temporaire à partir de petits
traits calculés : ce sont des fixtures de test, jamais des enregistrements de personnes.

Lancer depuis la racine du dépôt :  python -m unittest discover -s tests -v
"""

import contextlib
import io
import os
import shutil
import sys
import tempfile
import unittest

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
for chemin in (RACINE, os.path.join(RACINE, "outils")):
    if chemin not in sys.path:
        sys.path.insert(0, chemin)

import valider_donnees  # noqa: E402
from ml.constantes import ENTETE_CSV, ENTETE_PERSONNES, ESSAIS_PAR_GESTE, GESTES  # noqa: E402

LIGNE_PERSONNE = "P01,droite,aucune,souris,2026-12-14,oui"


def contenu_essai(longueur=0.3, n=8):
    """Un trait droit vers l'avant, calculé, au format de docs/format-donnees.md."""
    lignes = [ENTETE_CSV]
    for i in range(n):
        s = longueur * i / (n - 1)
        lignes.append(f"{16.667 * i:.3f},0.000000,1.050000,{-s:.6f}")
    return "\n".join(lignes) + "\n"


class AvecArbre(unittest.TestCase):
    """Chaque test travaille dans un dossier temporaire, supprimé à la fin."""

    def setUp(self):
        self.donnees = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.donnees, True)
        os.makedirs(os.path.join(self.donnees, "brutes"))

    def ecrire(self, relatif, contenu):
        chemin = os.path.join(self.donnees, *relatif.split("/"))
        os.makedirs(os.path.dirname(chemin), exist_ok=True)
        with open(chemin, "w", encoding="ascii", newline="") as f:
            f.write(contenu)
        return chemin

    def personnes(self, *lignes):
        self.ecrire("personnes.csv", "\n".join((ENTETE_PERSONNES,) + lignes) + "\n")

    def valider(self, complet=False):
        return valider_donnees.valider(self.donnees, complet)

    def lancer(self, *arguments):
        sortie = io.StringIO()
        with contextlib.redirect_stdout(sortie):
            code = valider_donnees.main(["--donnees", self.donnees, *arguments])
        return code, sortie.getvalue()


class TestArbreValide(AvecArbre):
    def test_un_essai_valide_ne_donne_aucune_erreur(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai())
        erreurs, comptes = self.valider()
        self.assertEqual(erreurs, [])
        self.assertEqual(comptes["P01"]["avancer"], {1})
        self.assertEqual(comptes["P01"]["reculer"], set())

    def test_le_code_de_retour_et_le_bilan(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai())
        code, texte = self.lancer()
        self.assertEqual(code, 0)
        self.assertIn("Personnes complètes : 0 sur 1", texte)
        self.assertIn("0 erreur(s)", texte)

    def test_complet_accepte_cinq_gestes_de_cinquante_essais(self):
        self.personnes(LIGNE_PERSONNE)
        for geste in GESTES:
            for n in range(1, ESSAIS_PAR_GESTE + 1):
                self.ecrire(f"brutes/P01/{geste}/essai_{n:02d}.csv", contenu_essai())
        erreurs, _ = self.valider(complet=True)
        self.assertEqual(erreurs, [])
        code, texte = self.lancer("--complet")
        self.assertEqual(code, 0)
        self.assertIn("Personnes complètes : 1 sur 1", texte)


class TestPersonnes(AvecArbre):
    def test_personnes_csv_absent(self):
        erreurs, _ = self.valider()
        self.assertTrue(any("personnes.csv" in e and "absent" in e for e in erreurs))

    def test_mauvais_en_tete(self):
        self.ecrire("personnes.csv", "personne,main\n")
        erreurs, _ = self.valider()
        self.assertTrue(any("en-tête" in e for e in erreurs))

    def test_valeurs_interdites(self):
        self.personnes("P01,centre,aucune,souris,2026-12-14,oui",
                       "P02,droite,expert,souris,2026-12-14,oui",
                       "P03,droite,aucune,clavier,2026-12-14,oui",
                       "P04,droite,aucune,souris,14/12/2026,oui",
                       "P05,droite,aucune,souris,2026-12-14,non",
                       "Dupont,droite,aucune,souris,2026-12-14,oui")
        erreurs, _ = self.valider()
        for attendu in ("main_dominante", "experience_vr", "dispositif", "date", "consentement",
                        "identifiant"):
            self.assertTrue(any(attendu in e for e in erreurs), attendu)

    def test_doublon(self):
        self.personnes(LIGNE_PERSONNE, LIGNE_PERSONNE)
        erreurs, _ = self.valider()
        self.assertTrue(any("deux fois" in e for e in erreurs))

    def test_mauvais_nombre_de_colonnes(self):
        self.personnes("P01,droite,aucune")
        erreurs, _ = self.valider()
        self.assertTrue(any("6 colonnes" in e for e in erreurs))


class TestDisposition(AvecArbre):
    def test_personne_absente_de_personnes_csv(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/P07/avancer/essai_01.csv", contenu_essai())
        erreurs, _ = self.valider()
        self.assertTrue(any("P07" in e and "personnes.csv" in e for e in erreurs))

    def test_nom_de_dossier_de_personne_inattendu(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/Marie/avancer/essai_01.csv", contenu_essai())
        erreurs, _ = self.valider()
        self.assertTrue(any("Marie" in e and "inattendu" in e for e in erreurs))

    def test_geste_inconnu(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/P01/sauter/essai_01.csv", contenu_essai())
        erreurs, _ = self.valider()
        self.assertTrue(any("geste inconnu" in e for e in erreurs))

    def test_noms_et_numeros_d_essai(self):
        self.personnes(LIGNE_PERSONNE)
        self.ecrire("brutes/P01/avancer/essai_1.csv", contenu_essai())
        self.ecrire("brutes/P01/avancer/essai_51.csv", contenu_essai())
        self.ecrire("brutes/P01/avancer/essai_00.csv", contenu_essai())
        erreurs, _ = self.valider()
        self.assertEqual(len([e for e in erreurs if "essai_" in e]), 3)

    def test_dossier_brutes_absent(self):
        shutil.rmtree(os.path.join(self.donnees, "brutes"))
        self.personnes(LIGNE_PERSONNE)
        erreurs, _ = self.valider()
        self.assertTrue(any("brutes" in e and "absent" in e for e in erreurs))

    def test_dossier_inexistant_donne_le_code_2(self):
        with contextlib.redirect_stdout(io.StringIO()):
            code = valider_donnees.main(["--donnees", os.path.join(self.donnees, "rien")])
        self.assertEqual(code, 2)


class TestEssais(AvecArbre):
    def setUp(self):
        super().setUp()
        self.personnes(LIGNE_PERSONNE)

    def test_trace_trop_courte(self):
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai(longueur=0.02))
        erreurs, comptes = self.valider()
        self.assertTrue(any("trop_court" in e for e in erreurs))
        self.assertEqual(comptes["P01"]["avancer"], set())

    def test_trop_peu_de_points(self):
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai(n=3))
        erreurs, _ = self.valider()
        self.assertTrue(any("trop_peu_de_points" in e for e in erreurs))

    def test_temps_non_croissant(self):
        contenu = contenu_essai().replace("16.667", "0.000", 1)
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu)
        erreurs, _ = self.valider()
        self.assertTrue(any("temps_non_croissant" in e for e in erreurs))

    def test_fichier_mal_forme(self):
        self.ecrire("brutes/P01/avancer/essai_01.csv", "t,x,y,z\n0,0,0,0\n")
        erreurs, _ = self.valider()
        self.assertTrue(any("première ligne" in e for e in erreurs))

    def test_complet_signale_les_essais_manquants(self):
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai())
        erreurs, _ = self.valider(complet=True)
        self.assertTrue(any("P01/avancer" in e and "49" in e for e in erreurs))
        self.assertTrue(any("P01/reculer" in e and "50" in e for e in erreurs))

    def test_complet_signale_une_personne_sans_aucun_essai(self):
        erreurs, _ = self.valider(complet=True)
        self.assertEqual(len([e for e in erreurs if "manquant" in e]), len(GESTES))

    def test_un_essai_invalide_n_est_pas_compte_comme_present(self):
        self.ecrire("brutes/P01/avancer/essai_01.csv", contenu_essai(longueur=0.02))
        erreurs, _ = self.valider(complet=True)
        self.assertTrue(any("P01/avancer" in e and "50" in e for e in erreurs))


if __name__ == "__main__":
    unittest.main()
