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
#include <vector>

namespace vr51 {

struct Cotes {
    double longueur = 0.0;   // en mètres, selon z
    double largeur = 0.0;    // en mètres, selon x
    double hauteur = 0.0;    // en mètres, selon y (sous plafond)
    double carreau = 0.0;    // facultatif : côté d'un carreau du sol, 0 = sol uni
};

// Lit un texte « nom,valeur_m » : une cote par ligne, le point comme séparateur décimal, les lignes
// vides et celles qui commencent par # sont ignorées, la ligne d'en-tête « nom,valeur_m » aussi.
// Les trois cotes longueur, largeur et hauteur sont obligatoires ; « carreau » (le carrelage du sol)
// est facultatif ; les autres noms sont acceptés et ignorés ici. Rend false et un message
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

// Ce qui est posé à plat sur un mur : la porte, les fenêtres, le tableau. Lu dans un fichier
// facultatif (murs.csv), une ligne par élément :
//     nom,mur,centre_m,bas_m,largeur_m,hauteur_m,couleur
// `mur` vaut avant, arriere, gauche ou droit (voir PlanSalle). `centre_m` est la position du milieu
// de l'élément le long du mur : x pour les murs avant et arriere, la distance au mur arrière pour les
// murs gauche et droit. `bas_m` est la hauteur de son bord bas, `couleur` s'écrit #rrggbb.
struct ElementMural {
    std::string nom;
    std::string mur;
    double centre = 0.0;
    double bas = 0.0;
    double largeur = 0.0;
    double hauteur = 0.0;
    double rouge = 0.0;
    double vert = 0.0;
    double bleu = 0.0;
};

constexpr double kSaillie = 0.02;    // épaisseur dessinée d'un élément mural
constexpr double kSurcote = 0.0005;  // ajoutée par rang : un élément écrit après un autre passe devant

// Refuse un élément qui sort de son mur, un mur inconnu, un nom en double ; le message cite la ligne.
bool ParserMurs(const std::string &texte, const Cotes &cotes, std::vector<ElementMural> &elements,
                std::string &erreur);

// La boîte à dessiner : contre la face intérieure du mur, en saillie de kSaillie + rang x kSurcote dans
// la pièce. `rang` est la place de l'élément dans le fichier : un cadre s'écrit avant sa vitre.
Boite BoiteDElement(const ElementMural &element, const Cotes &cotes, int rang);

}  // namespace vr51
