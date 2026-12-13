// test_cotes.cpp - lecture des cotes et fidélité de la salle vide (limite du cadre : 2 cm).
//
// Les cotes utilisées ici sont des NOMBRES DE TEST (une pièce de 4 m sur 5 m sur 2,5 m qui
// n'existe pas), choisis différents l'un de l'autre pour qu'une confusion de deux axes se voie.
// Les vraies cotes sont dans donnees/piece/cotes.csv et docs/PIECE.md.
#include "piece/cotes.hpp"
#include "piece/fichier.hpp"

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

bool MurRefuse(const Cotes &c, const char *ligne, const char *fragment) {
    std::vector<vr51::ElementMural> e;
    std::string erreur;
    return !vr51::ParserMurs(ligne, c, e, erreur) && erreur.find(fragment) != std::string::npos;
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

    // Les éléments muraux (porte, fenêtres, tableau) : chacun tient sur son mur et s'y colle.
    const char *murs =
        "nom,mur,centre_m,bas_m,largeur_m,hauteur_m,couleur\n# de test\n"
        "porte,arriere,0.80,0,0.90,2.10,#6b4226\n"
        "tableau,avant,2.00,1.10,2.40,1.20,#ffffff\n"
        "fenetre_g,gauche,1.00,0.90,1.20,1.20,#bfe3ff\n"
        "fenetre_d,droit,3.00,0.90,1.20,1.20,#bfe3ff\n";
    std::vector<vr51::ElementMural> elements;
    Verifie(vr51::ParserMurs(murs, c, elements, erreur) && elements.size() == 4, "quatre éléments muraux sont lus");
    const vr51::Boite porte = vr51::BoiteDElement(elements[0], c, 0);
    Verifie(std::fabs(porte.cx - 0.80) < 1e-9 && std::fabs(porte.tx - 0.90) < 1e-9 &&
                std::fabs(porte.cz + vr51::kSaillie / 2) < 1e-9 && std::fabs(porte.ty - 2.10) < 1e-9,
            "la porte est contre le mur arrière (z = 0), à ses cotes");
    const vr51::Boite tableau = vr51::BoiteDElement(elements[1], c, 0);
    Verifie(std::fabs(tableau.cz - (-c.longueur + vr51::kSaillie / 2)) < 1e-9 && std::fabs(tableau.cy - 1.70) < 1e-9,
            "le tableau est contre le mur avant");
    const vr51::Boite gauche = vr51::BoiteDElement(elements[2], c, 0);
    Verifie(std::fabs(gauche.cx - vr51::kSaillie / 2) < 1e-9 && std::fabs(gauche.cz + 1.0) < 1e-9 &&
                std::fabs(gauche.tz - 1.20) < 1e-9,
            "la fenêtre de gauche est à 1 m du mur arrière, contre x = 0");
    const vr51::Boite droite = vr51::BoiteDElement(elements[3], c, 0);
    Verifie(std::fabs(droite.cx - (c.largeur - vr51::kSaillie / 2)) < 1e-9, "celle de droite contre x = largeur");

    const vr51::Boite devant = vr51::BoiteDElement(elements[0], c, 2);
    Verifie(std::fabs(devant.tz - (vr51::kSaillie + 2 * vr51::kSurcote)) < 1e-12 &&
                std::fabs(devant.cz + devant.tz / 2) < 1e-12,
            "un rang plus haut dépasse un peu plus, sans quitter le mur");

    Cotes carrele;
    Verifie(vr51::ParserCotes("longueur,5\nlargeur,4\nhauteur,2.5\ncarreau,0.5\n", carrele, erreur) &&
                carrele.carreau == 0.5 && c.carreau == 0.0,
            "le carrelage est facultatif");
    Verifie(Refuse("longueur,5\nlargeur,4\nhauteur,2.5\ncarreau,0\n", "carreau"), "un carreau nul est refusé");

    Verifie(MurRefuse(c, "a,plafond,1,0,1,1,#000000\n", "inconnu"), "un mur inconnu est refusé");
    Verifie(MurRefuse(c, "a,avant,3.9,0,1,1,#000000\n", "ne tient pas"), "un élément qui dépasse du mur est refusé");
    Verifie(MurRefuse(c, "a,avant,2,2.0,1,1,#000000\n", "ne tient pas"), "un élément plus haut que la pièce aussi");
    Verifie(MurRefuse(c, "a,avant,2,0,0,1,#000000\n", "ne tient pas"), "une largeur nulle aussi");
    Verifie(MurRefuse(c, "a,avant,2,0,1,1,bleu\n", "couleur"), "une couleur illisible est refusée");
    Verifie(MurRefuse(c, "a,avant,2,0,1,1\n", "attendu"), "un champ manquant est refusé");
    Verifie(MurRefuse(c, "a,avant,2,0,1,1,#000000\na,avant,1,0,1,1,#000000\n", "deux fois"), "un nom en double aussi");

    // Un chemin avec des caractères non ASCII (le défaut trouvé le 13 décembre : sous Windows, le
    // programme ne lisait rien dans un dossier nommé avec l'apostrophe typographique de « l’XR »).
    const std::string accentue = "build/cotes d\xc3\xa9 l\xe2\x80\x99" "essai.csv";
    std::FILE *f = vr51::Ouvrir(accentue, "wb");
    Verifie(f != nullptr, "un fichier au nom accentué s'écrit");
    if (f != nullptr) {
        std::fputs("longueur,5\nlargeur,4\nhauteur,2.5\n", f);
        std::fclose(f);
        Cotes relu;
        Verifie(vr51::LireCotes(accentue, relu, erreur) && relu.largeur == 4.0, "et se relit par LireCotes");
    }

    std::printf("%d controles, %d echec(s)\n", controles, echecs);
    return echecs == 0 ? 0 : 1;
}
