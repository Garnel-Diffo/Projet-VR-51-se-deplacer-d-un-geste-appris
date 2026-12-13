// objets.hpp - les objets de la pièce : leur catalogue, leur disposition, et la saisie à la main.
//
// Rien ici ne dépend du kit du moteur : ce module se teste seul (tests/cpp/test_objets.cpp). Le
// programme de la salle charge les modèles (.obj) par le moteur et appelle ce module pour tout le
// reste : viser, saisir, déplacer, poser.
//
// Deux fichiers de données, jamais de dimensions dans le code :
//   - donnees/piece/objets.csv : le CATALOGUE. Un objet réel de la pièce par ligne, ses dimensions
//     hors tout mesurées au mètre ruban, sa teinte et le fichier de son modèle.
//         nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele
//   - donnees/piece/arrangement.csv : la DISPOSITION. Où est posé chaque objet.
//         nom,x_m,y_m,z_m,lacet_deg
//     (x, z) est le centre de l'empreinte au sol, y la hauteur de la base (0 = au sol), le lacet
//     tourne l'objet autour de la verticale (voir interaction/geometrie.hpp).
//
// Le repère d'un objet : origine au centre de sa base, longueur selon x, hauteur selon y, largeur
// selon z. C'est aussi le repère de son modèle .obj (outils/modeler_objets.py).
//
// Les règles de la pose (décision D6 de DECISIONS.md) :
//   - un objet se pose sur le sol, ou sur le dessus d'un autre objet si son empreinte y tient
//     entièrement (le plus haut des dessus possibles) ; seuls les tables, les bureaux, les armoires
//     et les boîtes ont un dessus (le haut d'une chaise est celui de son dossier, celui d'un écran une tranche) ;
//   - deux objets ne s'interpénètrent jamais, et un objet reste dans la pièce ;
//   - relâché à une place interdite, l'objet revient à la dernière place permise qu'il a traversée ;
//   - ce qui est posé sur un objet le suit quand on le déplace.
#pragma once

#include "interaction/geometrie.hpp"
#include "piece/cotes.hpp"

#include <string>
#include <vector>

namespace vr51 {

struct FicheObjet {
    std::string nom;        // identifiant sans espace (lettres minuscules, chiffres, _)
    std::string forme;      // la forme du modèle : table, chaise, armoire, ecran, boite, bureau, ordinateur, fauteuil
    double longueur = 0.0;  // m, selon x
    double largeur = 0.0;   // m, selon z
    double hauteur = 0.0;   // m, selon y
    double rouge = 0.0;     // teinte, de 0 à 1 (écrite #rrggbb dans le fichier)
    double vert = 0.0;
    double bleu = 0.0;
    std::string modele;     // fichier .obj, relatif à la racine du dépôt
};

struct Pose {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double lacetDeg = 0.0;
};

struct Objet {
    FicheObjet fiche;
    Pose pose;
};

// Tolérance des contacts : deux faces à moins d'un millimètre se touchent sans se traverser.
constexpr double kContact = 0.001;

bool LireTexte(const std::string &chemin, std::string &texte, std::string &erreur);

// Les lignes vides et celles qui commencent par # sont ignorées, la ligne d'en-tête aussi. Rendent
// false et un message qui cite la ligne si le texte est inutilisable.
bool ParserCatalogue(const std::string &texte, std::vector<FicheObjet> &fiches, std::string &erreur);
// Une pose par objet du catalogue, rendue dans l'ordre du catalogue ; chaque objet exactement une fois.
bool ParserArrangement(const std::string &texte, const std::vector<FicheObjet> &fiches,
                       std::vector<Pose> &poses, std::string &erreur);

// La disposition est-elle possible ? Chaque objet dans la pièce, posé sur le sol ou sur un autre objet
// qui le porte, et aucun ne traverse un autre.
bool VerifierArrangement(const std::vector<Objet> &objets, const Cotes &cotes, std::string &erreur);

// Le point (x, z) est-il dans l'empreinte au sol de l'objet (élargie de `marge`) ?
bool DansLEmpreinte(const FicheObjet &fiche, const Pose &pose, double x, double z, double marge);
// L'empreinte de `petit` (à la pose donnée) tient-elle entièrement dans celle de `grand` ?
bool EmpreinteContenue(const FicheObjet &petit, const Pose &posePetit, const Objet &grand);
// Les deux objets se traversent-ils ? Se toucher (à kContact près) n'est pas se traverser.
bool Chevauchent(const FicheObjet &fa, const Pose &a, const FicheObjet &fb, const Pose &b);
// L'objet est-il entièrement dans la pièce (sol, murs, plafond), à kContact près ?
bool DansLaPiece(const FicheObjet &fiche, const Pose &pose, const Cotes &cotes);
// Décale (x, z) au plus près pour que l'empreinte tienne entre les murs.
void RamenerDansLaPiece(const FicheObjet &fiche, Pose &pose, const Cotes &cotes);

// Cette forme a-t-elle un dessus plat où poser quelque chose ? (table, bureau, armoire, boite)
bool PeutPorter(const FicheObjet &fiche);

// La hauteur où l'objet `indice` se pose s'il est en (pose.x, pose.z) au lacet pose.lacetDeg : le
// dessus le plus haut des objets porteurs (hors `exclus`) dont l'empreinte contient entièrement la
// sienne, ou 0.
// `support` reçoit l'objet porteur, -1 pour le sol.
double HauteurDAppui(const std::vector<Objet> &objets, int indice, const Pose &pose,
                     const std::vector<int> &exclus, int &support);

// Le rayon (origine o, direction d, non nulle) touche-t-il l'objet ? `t` reçoit la distance du point
// d'entrée, en unités de d (0 si l'origine est dans l'objet).
bool IntersecterRayon(const Objet &objet, const Vec3 &o, const Vec3 &d, double &t);
// L'objet le plus proche touché par le rayon à moins de `portee` mètres ; -1 si aucun.
int Viser(const std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d, double portee, double &t);

// Ce qu'a donné un relâchement.
struct Relache {
    int objet = -1;            // l'objet relâché, -1 si rien n'était tenu
    bool ramene = false;       // place interdite : l'objet est revenu à sa dernière place permise
    int support = -1;          // l'objet qui le porte, -1 pour le sol
    std::vector<int> portes;   // les objets posés sur lui, qui l'ont suivi
};

// La main qui saisit, déplace et pose. L'objet tenu suit le point où le rayon de la main croise le
// plan horizontal du point de prise : on le pousse en visant plus loin, on le rapproche en visant
// plus près. Il garde son orientation ; `pivotDeg` le fait tourner autour du point de prise.
class Manipulation {
  public:
    static constexpr double kPortee = 6.0;    // m : portée de la main, et distance de poussée maximale
    static constexpr double kLevage = 0.02;   // m : l'objet tenu est dessiné un peu soulevé

    // Si le rayon touche un objet à portée, il est saisi (avec ce qu'il porte) ; rend son indice ou -1.
    int Saisir(const std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d);
    // À chaque trame où l'objet est tenu.
    void Suivre(std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d, double pivotDeg,
                const Cotes &cotes);
    // Le bouton est lâché : l'objet est posé là, ou ramené à sa dernière place permise.
    Relache Relacher(std::vector<Objet> &objets);

    int Tenu() const { return tenu_; }
    bool PoseValide() const { return valide_; }
    const std::vector<int> &Portes() const { return portes_; }

  private:
    int tenu_ = -1;
    double plan_ = 0.0;                 // hauteur du plan de prise
    double decalageX_ = 0.0;            // du point de prise au centre, dans le repère de l'objet
    double decalageZ_ = 0.0;
    bool aUnPoint_ = false;
    double pointX_ = 0.0;               // dernier point visé sur le plan
    double pointZ_ = 0.0;
    std::vector<int> portes_;           // posés sur l'objet tenu (directement ou non)
    std::vector<Pose> relatives_;       // leur pose dans le repère de l'objet tenu
    std::vector<Pose> permises_;        // dernière place permise : l'objet tenu puis ses portés
    bool valide_ = true;
};

}  // namespace vr51
