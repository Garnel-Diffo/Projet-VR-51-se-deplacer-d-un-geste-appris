"""Constantes communes du projet VR-51 (geste appris).

Ces valeurs doivent rester identiques dans src/geste/pretraitement.hpp : le test de parité
(tests/cpp/test_pretraitement.cpp) le vérifie en relisant le fichier de référence.
"""

# Les cinq gestes (voir docs/gestes.md). L'ordre fixe l'indice de chaque étiquette du réseau.
GESTES = ("avancer", "reculer", "tourner_gauche", "tourner_droite", "demi_tour")

# Prétraitement (voir docs/architecture.md).
POINTS_PAR_GESTE = 32
DIMENSION_VECTEUR = POINTS_PAR_GESTE * 3
ECHANTILLONS_MIN = 5
LONGUEUR_MIN_M = 0.05

# Format des fichiers de données (voir docs/format-donnees.md).
ENTETE_CSV = "t_ms,x_m,y_m,z_m"
ENTETE_PERSONNES = "personne,main_dominante,experience_vr,dispositif,date,consentement"
ESSAIS_PAR_GESTE = 50
