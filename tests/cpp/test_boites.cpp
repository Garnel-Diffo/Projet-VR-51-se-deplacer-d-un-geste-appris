// test_boites.cpp - la fusion de la salle fixe en un maillage par teinte (décision D13), sans le moteur.
//
// Deux parties. D'abord la géométrie d'une boîte (src/piece/boites.hpp), sur des boîtes de test : normales
// sortantes, triangles vus de l'extérieur dans le sens des aiguilles d'une montre (le sens de face du moteur,
// mesuré : un test seul ne peut pas le savoir), aire, boîte
// englobante. Puis, sur les VRAIS fichiers du dépôt (la salle estimée d'après photos et la maquette), la
// fusion (src/piece/salle_fixe.hpp) : aucune boîte perdue ni déplacée, la même aire, et combien d'appels de
// dessin il reste. Le nombre de maillages est écrit dans la sortie : c'est le chiffre de D13.
#include "interaction/objets/objets.hpp"
#include "piece/boites.hpp"
#include "piece/cotes.hpp"
#include "piece/fichier.hpp"
#include "piece/salle_fixe.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using vr51::GroupeFixe;
using vr51::SommetDeBoite;

namespace {

int echecs = 0;
int controles = 0;

void Verifie(bool condition, const std::string &nom) {
    ++controles;
    if (condition) {
        std::printf("ok : %s\n", nom.c_str());
    } else {
        ++echecs;
        std::printf("ECHEC : %s\n", nom.c_str());
    }
}

struct V3 {
    double x, y, z;
};

V3 Pos(const SommetDeBoite &s) { return {double(s.x), double(s.y), double(s.z)}; }
V3 Moins(const V3 &a, const V3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Croix(const V3 &a, const V3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double Point(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double Norme(const V3 &a) { return std::sqrt(Point(a, a)); }

// L'aire des triangles de indices[debut, fin).
double Aire(const std::vector<SommetDeBoite> &s, const std::vector<std::uint32_t> &idx, size_t debut, size_t fin) {
    double a = 0.0;
    for (size_t i = debut; i + 2 < fin + 1; i += 3) {
        const V3 p0 = Pos(s[idx[i]]), p1 = Pos(s[idx[i + 1]]), p2 = Pos(s[idx[i + 2]]);
        a += 0.5 * Norme(Croix(Moins(p1, p0), Moins(p2, p0)));
    }
    return a;
}

// Les contrôles d'une boîte seule (la première d'un maillage vide) et du maillage qu'elle forme.
void VerifieUneBoite(const std::string &nom, double cx, double cy, double cz, double tx, double ty, double tz) {
    std::vector<SommetDeBoite> s;
    std::vector<std::uint32_t> idx;
    vr51::AjouterUneBoite(s, idx, cx, cy, cz, tx, ty, tz);
    Verifie(s.size() == 24 && idx.size() == 36, nom + " : 24 sommets et 12 triangles");
    bool dansLaBorne = true;
    for (std::uint32_t i : idx) dansLaBorne = dansLaBorne && i < s.size();
    Verifie(dansLaBorne, nom + " : tous les indices désignent un sommet");

    bool sortantes = true, unitaires = true, horsDuCentre = true;
    for (const SommetDeBoite &v : s) {
        const V3 n = {double(v.nx), double(v.ny), double(v.nz)};
        unitaires = unitaires && std::fabs(Norme(n) - 1.0) < 1e-6;
        horsDuCentre = horsDuCentre && Point(n, Moins(Pos(v), {cx, cy, cz})) > 0.0;
    }
    bool sensDirect = true;
    for (size_t i = 0; i < idx.size(); i += 3) {
        const V3 p0 = Pos(s[idx[i]]), p1 = Pos(s[idx[i + 1]]), p2 = Pos(s[idx[i + 2]]);
        const V3 c = Croix(Moins(p1, p0), Moins(p2, p0));
        for (int k = 0; k < 3; ++k) {
            const SommetDeBoite &v = s[idx[i + size_t(k)]];
            // Dans le sens des aiguilles d'une montre vu de l'extérieur : la normale géométrique va à l'opposé de la normale sortante.
            sensDirect = sensDirect && Point(c, {double(v.nx), double(v.ny), double(v.nz)}) < 0.0;
        }
    }
    sortantes = horsDuCentre && sensDirect;
    Verifie(unitaires, nom + " : les normales sont unitaires");
    Verifie(horsDuCentre, nom + " : chaque normale s'éloigne du centre de la boîte");
    Verifie(sortantes, nom + " : chaque triangle est vu de l'extérieur dans le sens des aiguilles d'une montre (celui du moteur)");

    const double attendue = 2.0 * (tx * ty + ty * tz + tz * tx);
    const double mesuree = Aire(s, idx, 0, idx.size());
    Verifie(std::fabs(mesuree - attendue) <= 1e-4 * attendue, nom + " : l'aire des triangles est celle de la boîte");

    double mn[3] = {1e30, 1e30, 1e30}, mx[3] = {-1e30, -1e30, -1e30};
    for (const SommetDeBoite &v : s) {
        const double p[3] = {v.x, v.y, v.z};
        for (int a = 0; a < 3; ++a) {
            mn[a] = std::min(mn[a], p[a]);
            mx[a] = std::max(mx[a], p[a]);
        }
    }
    const double c[3] = {cx, cy, cz}, t[3] = {tx, ty, tz};
    bool englobante = true;
    for (int a = 0; a < 3; ++a) {
        englobante = englobante && std::fabs(mn[a] - (c[a] - t[a] / 2)) < 1e-5 && std::fabs(mx[a] - (c[a] + t[a] / 2)) < 1e-5;
    }
    Verifie(englobante, nom + " : la boîte englobante est le centre plus ou moins la demi-taille");
}

struct Salle {
    vr51::Cotes cotes;
    std::vector<vr51::ElementMural> murs;
};

bool Charge(const std::string &dossier, Salle &s) {
    std::string texte, erreur;
    return vr51::LireCotes(dossier + "/cotes.csv", s.cotes, erreur) && vr51::LireTexte(dossier + "/murs.csv", texte, erreur) &&
           vr51::ParserMurs(texte, s.cotes, s.murs, erreur);
}

// La fusion d'une vraie pièce : tout y est, au bon endroit, et il reste peu de maillages.
void VerifieUnePiece(const std::string &dossier) {
    Salle s;
    Verifie(Charge(dossier, s), dossier + " : cotes et murs lus");
    struct Boite3 {
        double c[3], t[3];
        vr51::Teinte teinte;
    };
    std::vector<Boite3> liste;
    double aireIndividuelle = 0.0;
    vr51::ListerLaSalleFixe(s.cotes, s.murs, [&](double cx, double cy, double cz, double tx, double ty, double tz,
                                                  const vr51::Teinte &teinte) {
        liste.push_back({{cx, cy, cz}, {tx, ty, tz}, teinte});
        aireIndividuelle += 2.0 * (tx * ty + ty * tz + tz * tx);
    });
    const std::vector<GroupeFixe> groupes = vr51::FusionnerLaSalleFixe(s.cotes, s.murs);
    std::printf("%s : %zu boîtes, %zu maillages fusionnés (une teinte chacun)\n", dossier.c_str(), liste.size(), groupes.size());

    size_t somme = 0, sommets = 0, indices = 0;
    double aireFusionnee = 0.0;
    for (const GroupeFixe &g : groupes) {
        somme += g.boites;
        sommets += g.sommets.size();
        indices += g.indices.size();
        aireFusionnee += Aire(g.sommets, g.indices, 0, g.indices.size());
    }
    Verifie(!liste.empty(), dossier + " : la salle fixe a des boîtes");
    Verifie(somme == liste.size(), dossier + " : aucune boîte perdue ni comptée deux fois");
    Verifie(sommets == 24 * liste.size() && indices == 36 * liste.size(), dossier + " : 24 sommets et 36 indices par boîte");
    Verifie(std::fabs(aireFusionnee - aireIndividuelle) <= 1e-4 * aireIndividuelle, dossier + " : la même aire, fusionnée ou non");
    Verifie(groupes.size() * 4 <= liste.size(), dossier + " : au moins quatre fois moins de maillages que de boîtes");

    // Chaque boîte est, dans son groupe, à la place qu'elle avait : ses 24 sommets ont sa boîte englobante.
    std::vector<size_t> rang(groupes.size(), 0);
    bool bonnePlace = true, bonneTeinte = true;
    for (const Boite3 &b : liste) {
        size_t gi = groupes.size();
        for (size_t i = 0; i < groupes.size(); ++i) {
            if (groupes[i].teinte == b.teinte) gi = i;
        }
        if (gi == groupes.size()) {
            bonneTeinte = false;
            continue;
        }
        const GroupeFixe &g = groupes[gi];
        const size_t debut = 24 * rang[gi]++;
        for (int a = 0; a < 3; ++a) {
            double mn = 1e30, mx = -1e30;
            for (size_t k = debut; k < debut + 24 && k < g.sommets.size(); ++k) {
                const SommetDeBoite &v = g.sommets[k];
                const double p[3] = {v.x, v.y, v.z};
                mn = std::min(mn, p[a]);
                mx = std::max(mx, p[a]);
            }
            bonnePlace = bonnePlace && std::fabs(mn - (b.c[a] - b.t[a] / 2)) < 1e-5 && std::fabs(mx - (b.c[a] + b.t[a] / 2)) < 1e-5;
        }
    }
    Verifie(bonneTeinte, dossier + " : chaque boîte a un groupe de sa teinte");
    Verifie(bonnePlace, dossier + " : chaque boîte est restée à sa place dans son groupe");

    // La boîte englobante d'un groupe contient toutes ses boîtes (c'est elle que le moteur teste pour ne pas
    // dessiner ce qui est hors du champ).
    bool contient = true;
    for (const GroupeFixe &g : groupes) {
        for (const SommetDeBoite &v : g.sommets) {
            const float p[3] = {v.x, v.y, v.z};
            for (int a = 0; a < 3; ++a) contient = contient && p[a] >= g.min[a] - 1e-6f && p[a] <= g.max[a] + 1e-6f;
        }
    }
    Verifie(contient, dossier + " : la boîte englobante de chaque groupe contient tous ses sommets");
}

}  // namespace

int main() {
    // Des boîtes de test, de formes très différentes : un cube, un mur, un joint de carrelage très fin.
    VerifieUneBoite("cube unité à l'origine", 0.0, 0.0, 0.0, 1.0, 1.0, 1.0);
    VerifieUneBoite("mur de 5 x 3 x 0,2 m", 2.5, 1.5, -5.0, 5.0, 3.0, 0.2);
    VerifieUneBoite("joint de 8 mm x 1 mm x 10 m", 1.2, 0.0005, -5.0, 0.008, 0.001, 10.0);
    VerifieUneBoite("boîte à coordonnées négatives", -3.0, 0.7, -2.25, 0.6, 1.4, 0.35);

    // Deux boîtes dans le même maillage : les indices de la seconde repartent après les 24 sommets de la première.
    {
        std::vector<SommetDeBoite> s;
        std::vector<std::uint32_t> idx;
        vr51::AjouterUneBoite(s, idx, 0, 0, 0, 1, 1, 1);
        vr51::AjouterUneBoite(s, idx, 4, 0, 0, 2, 1, 1);
        bool premiereSeule = true, secondeSeule = true;
        for (size_t i = 0; i < 36; ++i) premiereSeule = premiereSeule && idx[i] < 24;
        for (size_t i = 36; i < 72; ++i) secondeSeule = secondeSeule && idx[i] >= 24 && idx[i] < 48;
        Verifie(s.size() == 48 && idx.size() == 72, "deux boîtes : 48 sommets et 72 indices");
        Verifie(premiereSeule && secondeSeule, "deux boîtes : chaque triangle ne désigne que les sommets de sa boîte");
    }

    // Les vraies salles du dépôt (le programme de test se lance depuis la racine du dépôt).
    VerifieUnePiece("donnees/releve_photos");
    VerifieUnePiece("donnees/maquette");

    std::printf("%d controles, %d echec(s)\n", controles, echecs);
    return echecs == 0 ? 0 : 1;
}
