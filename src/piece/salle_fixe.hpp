// salle_fixe.hpp - la salle fixe (murs, joints du carrelage, éléments muraux, mètre virtuel) comme liste de
// boîtes, et sa fusion en un maillage par teinte (décision D13). Sans le moteur : testé sur les vraies
// pièces du dépôt par tests/cpp/test_boites.cpp.
//
// La liste est la seule description de la salle fixe : `salle` la dessine boîte par boîte (avant D13, et avec
// --sans-fusion) ou fusionnée (par défaut). Les deux chemins ne peuvent donc pas diverger.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "piece/boites.hpp"
#include "piece/cotes.hpp"

namespace vr51 {

struct Teinte {
    float r, g, b;
    bool operator==(const Teinte &o) const { return r == o.r && g == o.g && b == o.b; }
};

// Donne à `boite(centre x, y, z, taille x, y, z, teinte)` chaque boîte alignée sur les axes de la salle fixe.
template <typename Fn>
void ListerLaSalleFixe(const Cotes &c, const std::vector<ElementMural> &elements, Fn &&boite) {
    const PlanSalle plan = PlanerLaSalle(c);
    const Boite *murs[6] = {&plan.sol, &plan.plafond, &plan.murAvant, &plan.murArriere, &plan.murGauche, &plan.murDroit};
    // Des teintes de salle ordinaire : sol carrelé crème, plafond blanc, murs clairs, chacun à peine teinté
    // pour qu'on sache vers lequel on regarde (sol, plafond, avant, arrière, gauche, droit).
    const Teinte teintes[6] = {{0.56f, 0.53f, 0.46f}, {0.92f, 0.92f, 0.90f}, {0.66f, 0.72f, 0.80f},
                               {0.84f, 0.78f, 0.64f}, {0.80f, 0.71f, 0.66f}, {0.68f, 0.76f, 0.68f}};
    for (int i = 0; i < 6; ++i) {
        const Boite &b = *murs[i];
        boite(b.cx, b.cy, b.cz, b.tx, b.ty, b.tz, teintes[i]);
    }
    // Les joints du carrelage (facultatif) : un repère de distance au sol, utile quand on avance.
    if (c.carreau > 0.0) {
        const Teinte joint = {0.20f, 0.17f, 0.15f};
        for (int i = 1; double(i) * c.carreau < c.largeur - 1e-9; ++i) {
            boite(double(i) * c.carreau, 0.0005, -c.longueur / 2, 0.008, 0.001, c.longueur, joint);
        }
        for (int i = 1; double(i) * c.carreau < c.longueur - 1e-9; ++i) {
            boite(c.largeur / 2, 0.0005, -double(i) * c.carreau, c.largeur, 0.001, 0.008, joint);
        }
    }
    for (size_t rang = 0; rang < elements.size(); ++rang) {
        const ElementMural &e = elements[rang];
        const Boite b = BoiteDElement(e, c, int(rang));
        boite(b.cx, b.cy, b.cz, b.tx, b.ty, b.tz, Teinte{float(e.rouge), float(e.vert), float(e.bleu)});
    }
    // Le mètre virtuel : un ruban gradué tous les 10 cm au pied du mur du fond (z = -longueur), rouge
    // à chaque mètre entier, sur toute la largeur ; et un mètre debout de 1 m contre ce mur.
    const double pas = 0.10;
    const int segments = int(std::floor(c.largeur / pas + 1e-9));
    const Teinte rouge = {0.90f, 0.10f, 0.10f}, blanc = {0.97f, 0.97f, 0.97f}, noir = {0.08f, 0.08f, 0.08f};
    for (int i = 0; i < segments; ++i) {
        const bool metre = (i % 10) == 0;
        const Teinte teinte = metre ? rouge : ((i % 2) == 0 ? blanc : noir);
        boite((double(i) + 0.5) * pas, 0.006, -c.longueur + 0.06, pas, 0.012, 0.12, teinte);
    }
    for (int i = 0; i < 10; ++i) {
        const Teinte teinte = (i == 0 || i == 9) ? rouge : ((i % 2) == 0 ? blanc : noir);
        boite(c.largeur / 2.0, (double(i) + 0.5) * pas, -c.longueur + 0.02, 0.06, pas, 0.04, teinte);
    }
}

// Les boîtes d'une même teinte, fusionnées en un seul maillage (positions dans la pièce, pas de matrice).
struct GroupeFixe {
    Teinte teinte{0.f, 0.f, 0.f};
    std::vector<SommetDeBoite> sommets;
    std::vector<std::uint32_t> indices;
    float min[3] = {1e30f, 1e30f, 1e30f};   // la boîte englobante du groupe
    float max[3] = {-1e30f, -1e30f, -1e30f};
    size_t boites = 0;
};

inline std::vector<GroupeFixe> FusionnerLaSalleFixe(const Cotes &c, const std::vector<ElementMural> &elements) {
    std::vector<GroupeFixe> groupes;
    ListerLaSalleFixe(c, elements, [&](double cx, double cy, double cz, double tx, double ty, double tz, const Teinte &teinte) {
        GroupeFixe *g = nullptr;
        for (GroupeFixe &candidat : groupes) {
            if (candidat.teinte == teinte) g = &candidat;
        }
        if (g == nullptr) {
            groupes.emplace_back();
            g = &groupes.back();
            g->teinte = teinte;
        }
        AjouterUneBoite(g->sommets, g->indices, cx, cy, cz, tx, ty, tz);
        ++g->boites;
        const double centre[3] = {cx, cy, cz}, taille[3] = {tx, ty, tz};
        for (int a = 0; a < 3; ++a) {
            g->min[a] = std::min(g->min[a], float(centre[a] - taille[a] / 2));
            g->max[a] = std::max(g->max[a], float(centre[a] + taille[a] / 2));
        }
    });
    return groupes;
}

}  // namespace vr51
