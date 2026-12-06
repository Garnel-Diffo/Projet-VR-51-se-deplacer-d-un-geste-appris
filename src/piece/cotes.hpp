// cotes.hpp - les cotes de la pièce, lues dans un fichier, et la géométrie de la salle vide.
//
// Rien ici ne dépend du kit du moteur : ce module se teste seul (tests/cpp/test_cotes.cpp).
// Aucune dimension de pièce n'est écrite dans le code : elles viennent de donnees/piece/cotes.csv,
// qui reprend les mesures de docs/PIECE.md.
//
// Repère de la scène (celui du simulateur NKXR : x vers la droite, y vers le haut, z vers l'arrière,
// donc l'avant est -z) : l'origine est le coin de la pièce au sol. La pièce occupe
//   x de 0 à largeur,  y de 0 à hauteur,  z de -longueur à 0.
// Les murs, le sol et le plafond sont des boîtes de 10 cm d'épaisseur posées À L'EXTÉRIEUR de ce
// volume : les dimensions intérieures de la salle sont donc exactement les cotes.
#pragma once

#include <string>

namespace vr51 {

struct Cotes {
    double longueur = 0.0;   // en mètres, selon z
    double largeur = 0.0;    // en mètres, selon x
    double hauteur = 0.0;    // en mètres, selon y (sous plafond)
};

// Lit un texte « nom,valeur_m » : une cote par ligne, le point comme séparateur décimal, les lignes
// vides et celles qui commencent par # sont ignorées, la ligne d'en-tête « nom,valeur_m » aussi.
// Les trois cotes longueur, largeur et hauteur sont obligatoires ; les autres noms sont acceptés
// et ignorés ici (la porte, les fenêtres... sont dans docs/PIECE.md). Rend false et un message
// dans `erreur` si le texte est inutilisable.
bool ParserCotes(const std::string &texte, Cotes &cotes, std::string &erreur);

// Lit le fichier puis appelle ParserCotes.
bool LireCotes(const std::string &chemin, Cotes &cotes, std::string &erreur);

struct Boite {
    double cx = 0.0, cy = 0.0, cz = 0.0;   // centre
    double tx = 0.0, ty = 0.0, tz = 0.0;   // taille selon x, y et z
};

struct PlanSalle {
    Boite sol;
    Boite plafond;
    Boite murArriere;   // côté z = 0
    Boite murAvant;     // côté z = -longueur
    Boite murGauche;    // côté x = 0
    Boite murDroit;     // côté x = largeur
};

constexpr double kEpaisseurMur = 0.10;

// Les six boîtes de la salle vide pour ces cotes (qui doivent être strictement positives).
PlanSalle PlanerLaSalle(const Cotes &cotes);

// Les dimensions intérieures qu'on lit sur les boîtes (distance entre les faces intérieures).
// C'est ce que la scène montre vraiment ; le test la compare à la mesure.
Cotes DimensionsInterieures(const PlanSalle &plan);

}  // namespace vr51
