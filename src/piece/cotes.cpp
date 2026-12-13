// cotes.cpp - voir cotes.hpp.
//
// Ce module utilise la bibliothèque standard (chaînes, flux) pour rester testable sans le kit du
// moteur ; il est à reprendre avec les types du moteur avant la livraison (décision D3 de
// DECISIONS.md : le cadre demande les types du moteur là où il a l'équivalent).
#include "piece/cotes.hpp"
#include "piece/fichier.hpp"

#include <cmath>
#include <cstdlib>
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

int Hexa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// « #rrggbb » vers trois canaux de 0 à 1.
bool LireCouleur(const std::string &texte, double &r, double &v, double &b) {
    if (texte.size() != 7 || texte[0] != '#') return false;
    double canaux[3];
    for (int i = 0; i < 3; ++i) {
        const int fort = Hexa(texte[1 + 2 * i]);
        const int faible = Hexa(texte[2 + 2 * i]);
        if (fort < 0 || faible < 0) return false;
        canaux[i] = double(fort * 16 + faible) / 255.0;
    }
    r = canaux[0];
    v = canaux[1];
    b = canaux[2];
    return true;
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
        if (nom == "carreau") {
            if (valeur <= 0.0 || cotes.carreau > 0.0) {
                erreur = "ligne " + std::to_string(numero) + " : « carreau » doit être donné une fois, positif";
                return false;
            }
            cotes.carreau = valeur;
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
    std::string texte;
    if (!LireTout(chemin, texte)) {
        erreur = "fichier de cotes introuvable : " + chemin;
        return false;
    }
    return ParserCotes(texte, cotes, erreur);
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

bool ParserMurs(const std::string &texte, const Cotes &cotes, std::vector<ElementMural> &elements,
                std::string &erreur) {
    elements.clear();
    std::istringstream flux(texte);
    std::string ligne;
    int numero = 0;
    while (std::getline(flux, ligne)) {
        ++numero;
        ligne = Rogner(ligne);
        if (ligne.empty() || ligne[0] == '#') continue;
        const std::string ici = "ligne " + std::to_string(numero) + " : ";
        std::vector<std::string> champs;
        size_t debut = 0;
        for (;;) {
            const size_t virgule = ligne.find(',', debut);
            champs.push_back(Rogner(ligne.substr(debut, virgule == std::string::npos ? std::string::npos
                                                                                     : virgule - debut)));
            if (virgule == std::string::npos) break;
            debut = virgule + 1;
        }
        if (champs.size() != 7) {
            erreur = ici + "attendu « nom,mur,centre_m,bas_m,largeur_m,hauteur_m,couleur »";
            return false;
        }
        if (champs[0] == "nom") continue;   // l'en-tête
        ElementMural e;
        e.nom = champs[0];
        e.mur = champs[1];
        if (e.mur != "avant" && e.mur != "arriere" && e.mur != "gauche" && e.mur != "droit") {
            erreur = ici + "mur « " + e.mur + " » inconnu (avant, arriere, gauche, droit)";
            return false;
        }
        double *nombres[4] = {&e.centre, &e.bas, &e.largeur, &e.hauteur};
        for (int i = 0; i < 4; ++i) {
            if (!LireNombre(champs[2 + i], *nombres[i]) || !std::isfinite(*nombres[i]) || *nombres[i] < 0.0) {
                erreur = ici + "« " + champs[2 + i] + " » n'est pas un nombre positif en mètres";
                return false;
            }
        }
        if (!LireCouleur(champs[6], e.rouge, e.vert, e.bleu)) {
            erreur = ici + "couleur « " + champs[6] + " » : attendu #rrggbb";
            return false;
        }
        const double murLong = (e.mur == "avant" || e.mur == "arriere") ? cotes.largeur : cotes.longueur;
        if (e.largeur <= 0.0 || e.hauteur <= 0.0 || e.centre - e.largeur / 2 < -1e-9 ||
            e.centre + e.largeur / 2 > murLong + 1e-9 || e.bas + e.hauteur > cotes.hauteur + 1e-9) {
            erreur = ici + "« " + e.nom + " » ne tient pas sur le mur " + e.mur;
            return false;
        }
        for (const ElementMural &autre : elements) {
            if (autre.nom == e.nom) {
                erreur = ici + "« " + e.nom + " » est donné deux fois";
                return false;
            }
        }
        elements.push_back(e);
    }
    erreur.clear();
    return true;
}

Boite BoiteDElement(const ElementMural &e, const Cotes &c, int rang) {
    const double cy = e.bas + e.hauteur / 2;
    const double s = kSaillie + double(rang) * kSurcote;
    const double d = s / 2;   // le centre de la boîte, à cette distance du mur
    if (e.mur == "avant") return {e.centre, cy, -c.longueur + d, e.largeur, e.hauteur, s};
    if (e.mur == "arriere") return {e.centre, cy, -d, e.largeur, e.hauteur, s};
    if (e.mur == "gauche") return {d, cy, -e.centre, s, e.hauteur, e.largeur};
    return {c.largeur - d, cy, -e.centre, s, e.hauteur, e.largeur};
}

Cotes DimensionsInterieures(const PlanSalle &p) {
    Cotes c;
    c.largeur = (p.murDroit.cx - p.murDroit.tx / 2) - (p.murGauche.cx + p.murGauche.tx / 2);
    c.longueur = (p.murArriere.cz - p.murArriere.tz / 2) - (p.murAvant.cz + p.murAvant.tz / 2);
    c.hauteur = (p.plafond.cy - p.plafond.ty / 2) - (p.sol.cy + p.sol.ty / 2);
    return c;
}

}  // namespace vr51
