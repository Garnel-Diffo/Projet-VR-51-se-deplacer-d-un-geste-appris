// panneau.hpp - un panneau de texte posé dans la pièce : la lecture du fichier, la mise en page, et le
// calcul de ce qu'on y lit (combien de pixels par cellule de la police, à quelle distance).
//
// Rien ici ne dépend du kit du moteur : ce module se teste seul (tests/cpp/test_panneau.cpp). Le
// programme salle en fait un maillage (un carré par suite de cellules allumées) et le dessine.
//
// Repère du panneau : l'origine est le centre de sa face avant, x vers la droite de la personne qui le
// lit de face, y vers le haut, z vers elle (la normale). Dans la pièce, un panneau placé en (x, y, z)
// avec un lacet L est lu de face par une personne dont le regard a le lacet L (convention de
// geometrie.hpp : lacet 0, on regarde vers -z, donc le panneau du mur du fond a le lacet 0).
//
// Le fichier panneaux.csv, une ligne par panneau :
//   nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,encre,texte
// `alignement` vaut gauche ou centre ; fond et encre s'écrivent #rrggbb ; le texte est le reste de la
// ligne (il peut contenir des virgules), « | » y marque un saut de ligne voulu.
#pragma once

#include <string>
#include <vector>

#include "interaction/objets/objets.hpp"
#include "piece/cotes.hpp"

namespace vr51 {

enum class Alignement { Gauche, Centre };

struct Couleur {
    double rouge = 0.0;
    double vert = 0.0;
    double bleu = 0.0;
};

struct Panneau {
    std::string nom;
    double x = 0.0, y = 0.0, z = 0.0;   // le centre de sa face avant, dans la pièce
    double lacetDeg = 0.0;              // le lacet de la personne qui le lit de face
    double largeur = 0.0;               // m ; sa hauteur vient du texte
    double hauteurLettre = 0.0;         // m : la hauteur d'une capitale (7 cellules)
    Alignement alignement = Alignement::Gauche;
    Couleur fond;
    Couleur encre;
    std::string texte;                  // UTF-8
};

constexpr double kEpaisseurPanneau = 0.02;    // l'épaisseur de la planche, derrière la face avant
constexpr double kReliefTexte = 0.003;        // le texte flotte à cette distance devant la face
constexpr int kMarge = 3;                     // la marge autour du texte, en cellules
constexpr double kReculMin = 0.30;            // un panneau a au moins ça de pièce devant sa face

struct Rect {
    double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0;   // dans le repère du panneau, en mètres
};

struct Mise {
    std::vector<std::string> lignes;   // le texte après mise en capitales et retour à la ligne
    int colonnes = 0;
    int rangees = 0;
    std::vector<std::string> grille;   // `rangees` chaînes de `colonnes` caractères, # allumée, . éteinte
    double cellule = 0.0;              // le côté d'une cellule, en mètres
    double largeurPanneau = 0.0;
    double hauteurPanneau = 0.0;
    double origineX = 0.0;             // le coin haut gauche de la grille, dans le repère du panneau
    double origineY = 0.0;
};

// Lit panneaux.csv. Refuse, en citant la ligne : un champ illisible, un caractère que la police ne sait
// pas faire, un mot plus long qu'une ligne, un panneau qui sort de la pièce, un nom en double.
bool ParserPanneaux(const std::string &texte, const Cotes &cotes, std::vector<Panneau> &panneaux,
                    std::string &erreur);

// Le fichier d'un dossier de pièce ; false et un message s'il existe mais qu'il est mauvais.
// Un fichier absent n'est pas une erreur : `trouve` vaut alors false et la liste est vide.
bool LirePanneaux(const std::string &chemin, const Cotes &cotes, std::vector<Panneau> &panneaux,
                  bool &trouve, std::string &erreur);

// La mise en page : texte en capitales, retour à la ligne aux espaces, grille de cellules.
bool MettreEnPage(const Panneau &panneau, Mise &mise, std::string &erreur);

// Les rectangles à dessiner : les cellules allumées d'une ligne qui se suivent sont un seul rectangle,
// et deux lignes qui se suivent avec le même rectangle n'en font qu'un.
std::vector<Rect> Carres(const Mise &mise);

// Le nom du premier objet que la planche ou le texte du panneau traverse, ou une chaîne vide. Le
// panneau est échantillonné tous les 5 cm sur sa largeur, aux trois profondeurs de la planche et du
// texte, et seuls comptent les objets dont la hauteur recoupe celle du panneau.
std::string ObjetTraverse(const Panneau &panneau, const Mise &mise, const std::vector<Objet> &objets);

// Le nom du premier élément mural (porte, fenêtre, tableau, voir cotes.hpp) dont la boîte recoupe celle
// du panneau, ou une chaîne vide. Un élément mural est dessiné en saillie de kSaillie + rang x kSurcote
// contre son mur : un panneau posé trop près du mur est caché derrière lui. Deux boîtes qui se touchent
// à un millimètre près ne se recoupent pas. Pour un lacet qui n'est pas un multiple de 90 degrés, la
// boîte du panneau est la plus petite boîte alignée sur les axes qui le contient : le test est alors
// prudent (il peut refuser un panneau qui passerait de justesse).
std::string ElementMuralTraverse(const Panneau &panneau, const Mise &mise, const Cotes &cotes,
                                 const std::vector<ElementMural> &elements);

// Les quatre coins de la face avant, puis les quatre de l'arrière, dans la pièce (x, y, z).
struct Coin {
    double x = 0.0, y = 0.0, z = 0.0;
};
std::vector<Coin> CoinsDansLaPiece(const Panneau &panneau, const Mise &mise);

// ---------------------------------------------------------------------------------------------
// Ce qu'on lit : de la distance au nombre de pixels par cellule
// ---------------------------------------------------------------------------------------------

// Notre critère de lisibilité (décision D10) : au moins 1,5 pixel par cellule de la police, soit une
// capitale de 10,5 pixels. En dessous, des cellules voisines tombent dans le même pixel et la lettre
// se défait. Le critère est vérifié sur des captures (outils/mesurer_panneau.py), pas seulement posé.
constexpr double kCellulePixelsMin = 1.5;

// La focale d'une image, en pixels : (largeur / 2) / tan(champ horizontal / 2).
double FocalePixels(double largeurImagePx, double champHorizontalRad);

// Les pixels que prend une longueur `tailleM`, perpendiculaire au regard, à la profondeur `profondeurM`.
double TaillePixels(double tailleM, double profondeurM, double focalePx);

// La profondeur au-delà de laquelle une cellule de `celluleM` fait moins de `pixelsMin` pixels.
double ProfondeurMaxLisible(double celluleM, double focalePx, double pixelsMin = kCellulePixelsMin);

// La hauteur de capitale minimale (m) pour qu'on lise à cette profondeur.
double HauteurLettreMinimale(double profondeurM, double focalePx, double pixelsMin = kCellulePixelsMin);

}  // namespace vr51
