// cotes.cpp - voir cotes.hpp.
//
// Ce module utilise la bibliothèque standard (chaînes, flux) pour rester testable sans le kit du
// moteur ; il est à reprendre avec les types du moteur avant la livraison (décision D3 de
// DECISIONS.md : le cadre demande les types du moteur là où il a l'équivalent).
#include "piece/cotes.hpp"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace vr51 {

namespace {

std::string Rogner(const std::string &s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

// Lit un nombre décimal avec le point ; refuse tout caractère en trop (« 6,00 », « 6m »).
bool LireNombre(const std::string &texte, double &valeur) {
    if (texte.empty()) return false;
    char *fin = nullptr;
    valeur = std::strtod(texte.c_str(), &fin);
    return fin != nullptr && *fin == '\0';
}

}  // namespace

bool ParserCotes(const std::string &texte, Cotes &cotes, std::string &erreur) {
    cotes = Cotes{};
    bool aLongueur = false;
    bool aLargeur = false;
    bool aHauteur = false;
    std::istringstream flux(texte);
    std::string ligne;
    int numero = 0;
    while (std::getline(flux, ligne)) {
        ++numero;
        ligne = Rogner(ligne);
        if (ligne.empty() || ligne[0] == '#') continue;
        const size_t virgule = ligne.find(',');
        if (virgule == std::string::npos || ligne.find(',', virgule + 1) != std::string::npos) {
            erreur = "ligne " + std::to_string(numero) + " : attendu « nom,valeur_m »";
            return false;
        }
        const std::string nom = Rogner(ligne.substr(0, virgule));
        const std::string brut = Rogner(ligne.substr(virgule + 1));
        if (nom == "nom") continue;   // la ligne d'en-tête
        double valeur = 0.0;
        if (!LireNombre(brut, valeur) || !std::isfinite(valeur)) {
            erreur = "ligne " + std::to_string(numero) + " : « " + brut +
                     " » n'est pas un nombre en mètres (point décimal)";
            return false;
        }
        if (nom != "longueur" && nom != "largeur" && nom != "hauteur") continue;
        if (valeur <= 0.0) {
            erreur = "ligne " + std::to_string(numero) + " : la cote « " + nom +
                     " » doit être strictement positive";
            return false;
        }
        bool *vue = nom == "longueur" ? &aLongueur : (nom == "largeur" ? &aLargeur : &aHauteur);
        if (*vue) {
            erreur = "ligne " + std::to_string(numero) + " : la cote « " + nom + " » est donnée deux fois";
            return false;
        }
        *vue = true;
        (nom == "longueur" ? cotes.longueur : (nom == "largeur" ? cotes.largeur : cotes.hauteur)) = valeur;
    }
    if (!aLongueur || !aLargeur || !aHauteur) {
        erreur = std::string("cote manquante :") + (aLongueur ? "" : " longueur") +
                 (aLargeur ? "" : " largeur") + (aHauteur ? "" : " hauteur") +
                 " (à mesurer, voir docs/PIECE.md)";
        return false;
    }
    erreur.clear();
    return true;
}

bool LireCotes(const std::string &chemin, Cotes &cotes, std::string &erreur) {
    std::ifstream f(chemin, std::ios::binary);
    if (!f) {
        erreur = "fichier de cotes introuvable : " + chemin;
        return false;
    }
    std::ostringstream tout;
    tout << f.rdbuf();
    return ParserCotes(tout.str(), cotes, erreur);
}

PlanSalle PlanerLaSalle(const Cotes &c) {
    const double e = kEpaisseurMur;
    PlanSalle p;
    p.sol = {c.largeur / 2, -e / 2, -c.longueur / 2, c.largeur + 2 * e, e, c.longueur + 2 * e};
    p.plafond = {c.largeur / 2, c.hauteur + e / 2, -c.longueur / 2, c.largeur + 2 * e, e,
                 c.longueur + 2 * e};
    p.murArriere = {c.largeur / 2, c.hauteur / 2, e / 2, c.largeur + 2 * e, c.hauteur, e};
    p.murAvant = {c.largeur / 2, c.hauteur / 2, -c.longueur - e / 2, c.largeur + 2 * e, c.hauteur, e};
    p.murGauche = {-e / 2, c.hauteur / 2, -c.longueur / 2, e, c.hauteur, c.longueur};
    p.murDroit = {c.largeur + e / 2, c.hauteur / 2, -c.longueur / 2, e, c.hauteur, c.longueur};
    return p;
}

Cotes DimensionsInterieures(const PlanSalle &p) {
    Cotes c;
    c.largeur = (p.murDroit.cx - p.murDroit.tx / 2) - (p.murGauche.cx + p.murGauche.tx / 2);
    c.longueur = (p.murArriere.cz - p.murArriere.tz / 2) - (p.murAvant.cz + p.murAvant.tz / 2);
    c.hauteur = (p.plafond.cy - p.plafond.ty / 2) - (p.sol.cy + p.sol.ty / 2);
    return c;
}

}  // namespace vr51
