// test_cotes.cpp - lecture des cotes et fidélité de la salle vide (limite du cadre : 2 cm).
//
// Les cotes utilisées ici sont des NOMBRES DE TEST (une pièce de 4 m sur 5 m sur 2,5 m qui
// n'existe pas), choisis différents l'un de l'autre pour qu'une confusion de deux axes se voie.
// Les vraies cotes sont dans donnees/piece/cotes.csv et docs/PIECE.md.
#include "piece/cotes.hpp"

#include <cmath>
#include <cstdio>
#include <string>

using vr51::Cotes;

namespace {

int echecs = 0;
int controles = 0;

void Verifie(bool condition, const char *nom) {
    ++controles;
    if (condition) {
        std::printf("ok : %s\n", nom);
    } else {
        ++echecs;
        std::printf("ECHEC : %s\n", nom);
    }
}

bool Refuse(const char *texte, const char *fragmentDuMessage) {
    Cotes c;
    std::string erreur;
    const bool lu = vr51::ParserCotes(texte, c, erreur);
    return !lu && erreur.find(fragmentDuMessage) != std::string::npos;
}

}  // namespace

int main() {
    const char *bon = "nom,valeur_m\n# pièce de test\nlongueur,5.00\nlargeur,4.00\nhauteur,2.50\nporte_largeur,0.90\n";
    Cotes c;
    std::string erreur;
    Verifie(vr51::ParserCotes(bon, c, erreur), "un fichier correct est lu");
    Verifie(c.longueur == 5.0 && c.largeur == 4.0 && c.hauteur == 2.5, "chaque cote va sur son axe");

    Verifie(Refuse("longueur,5\nlargeur,4\n", "hauteur"), "une cote manquante est refusée et nommée");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,0\n", "strictement positive"), "zéro est refusé");
    Verifie(Refuse("longueur,5\nlargeur,-4\nhauteur,2.5\n", "strictement positive"), "négatif refusé");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,nan\n", "pas un nombre"), "NaN refusé");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,inf\n", "pas un nombre"), "infini refusé");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,2,5\n", "attendu"), "virgule décimale refusée");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,2.5m\n", "pas un nombre"), "unité collée refusée");
    Verifie(Refuse("longueur,5\nlongueur,6\nlargeur,4\nhauteur,2.5\n", "deux fois"), "doublon refusé");
    Verifie(Refuse("", "cote manquante"), "un fichier vide est refusé");
    Verifie(Refuse("longueur 5\n", "attendu"), "une ligne sans virgule est refusée");

    std::string e2;
    Cotes inconnu;
    Verifie(!vr51::LireCotes("donnees/piece/inexistant.csv", inconnu, e2) &&
                e2.find("introuvable") != std::string::npos,
            "un fichier absent est signalé");

    // La salle vide : les dimensions qu'on lit sur les boîtes sont les cotes, à 2 cm près (en fait à
    // l'arrondi des flottants près) même si les murs ont une épaisseur.
    const vr51::PlanSalle plan = vr51::PlanerLaSalle(c);
    const Cotes vu = vr51::DimensionsInterieures(plan);
    std::printf("dimensions lues sur la scène : longueur %.6f, largeur %.6f, hauteur %.6f\n", vu.longueur,
                vu.largeur, vu.hauteur);
    Verifie(std::fabs(vu.longueur - c.longueur) < 0.02, "longueur de la scène à 2 cm près");
    Verifie(std::fabs(vu.largeur - c.largeur) < 0.02, "largeur de la scène à 2 cm près");
    Verifie(std::fabs(vu.hauteur - c.hauteur) < 0.02, "hauteur de la scène à 2 cm près");
    Verifie(std::fabs(vu.longueur - c.longueur) < 1e-9 && std::fabs(vu.largeur - c.largeur) < 1e-9 &&
                std::fabs(vu.hauteur - c.hauteur) < 1e-9,
            "et même à 1e-9 près");

    // Les murs sont à l'extérieur : le sol touche la pièce par le haut, le plafond par le bas.
    Verifie(std::fabs(plan.sol.cy + plan.sol.ty / 2) < 1e-12, "le dessus du sol est à y = 0");
    Verifie(std::fabs((plan.plafond.cy - plan.plafond.ty / 2) - c.hauteur) < 1e-12,
            "le dessous du plafond est à y = hauteur");
    Verifie(std::fabs(plan.murGauche.cx + plan.murGauche.tx / 2) < 1e-12, "la face intérieure du mur gauche est à x = 0");
    Verifie(std::fabs(plan.murAvant.cz + plan.murAvant.tz / 2 + c.longueur) < 1e-12,
            "la face intérieure du mur avant est à z = -longueur");

    // Une cote qui change doit changer la scène (la scène ne code aucune dimension en dur).
    Cotes autre = c;
    autre.largeur = 6.0;
    Verifie(std::fabs(vr51::DimensionsInterieures(vr51::PlanerLaSalle(autre)).largeur - 6.0) < 1e-9,
            "changer la largeur change la scène");

    std::printf("%d controles, %d echec(s)\n", controles, echecs);
    return echecs == 0 ? 0 : 1;
}
