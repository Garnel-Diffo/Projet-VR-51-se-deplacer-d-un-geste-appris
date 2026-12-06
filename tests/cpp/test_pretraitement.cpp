// test_pretraitement.cpp - le pretraitement C++ doit donner le meme resultat que Python.
//
// Lancer depuis la racine du depot (python outils/lancer_les_tests.py le fait) : le programme relit
// tests/fixtures/synthetique_arc_gauche.csv et tests/fixtures/reference_pretraitement.txt, ce
// dernier fabrique par ml/generer_reference.py. Tolerance : 1e-9.
//
// Sortie : une ligne par controle, "ok" ou "ECHEC", puis un bilan. Code de retour 0 si tout passe.

#include "geste/pretraitement.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

using vr51::Echantillon;
using vr51::Pretraiter;
using vr51::Statut;

namespace {

int gEchecs = 0;
int gControles = 0;

void Verifie(bool condition, const std::string &nom) {
    ++gControles;
    if (!condition) ++gEchecs;
    std::printf("%s : %s\n", condition ? "ok" : "ECHEC", nom.c_str());
}

bool Proche(double a, double b, double tolerance = 1e-9) {
    return std::fabs(a - b) <= tolerance;
}

// Un trait droit calcule : n echantillons regulierement espaces dans le temps.
std::vector<Echantillon> TraitDroit(double longueur, int n, double dx, double dy, double dz,
                                    double cadence_ms = 16.667) {
    std::vector<Echantillon> trace;
    for (int i = 0; i < n; ++i) {
        const double s = longueur * i / (n - 1);
        trace.push_back({cadence_ms * i, 1.05 + s * dx, 1.05 + s * dy, s * dz});
    }
    return trace;
}

bool LireTraceCsv(const char *chemin, std::vector<Echantillon> &trace) {
    std::FILE *f = std::fopen(chemin, "rb");
    if (f == nullptr) return false;
    char ligne[256];
    bool entete = true;
    while (std::fgets(ligne, sizeof(ligne), f) != nullptr) {
        if (entete) {
            entete = false;
            if (std::strncmp(ligne, "t_ms,x_m,y_m,z_m", 16) != 0) {
                std::fclose(f);
                return false;
            }
            continue;
        }
        Echantillon e{};
        if (std::sscanf(ligne, "%lf,%lf,%lf,%lf", &e.t_ms, &e.x, &e.y, &e.z) != 4) {
            std::fclose(f);
            return false;
        }
        trace.push_back(e);
    }
    std::fclose(f);
    return true;
}

struct Reference {
    int points = 0;
    std::string statut;
    double duree_ms = 0.0;
    double longueur_m = 0.0;
    std::vector<double> v;
};

bool LireReference(const char *chemin, Reference &ref) {
    std::FILE *f = std::fopen(chemin, "rb");
    if (f == nullptr) return false;
    char ligne[256];
    while (std::fgets(ligne, sizeof(ligne), f) != nullptr) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r') continue;
        char cle[64];
        char valeur[128];
        if (std::sscanf(ligne, "%63s %127s", cle, valeur) != 2) continue;
        if (std::strcmp(cle, "points") == 0) ref.points = std::atoi(valeur);
        else if (std::strcmp(cle, "statut") == 0) ref.statut = valeur;
        else if (std::strcmp(cle, "duree_ms") == 0) ref.duree_ms = std::strtod(valeur, nullptr);
        else if (std::strcmp(cle, "longueur_m") == 0) ref.longueur_m = std::strtod(valeur, nullptr);
        else if (std::strcmp(cle, "v") == 0) ref.v.push_back(std::strtod(valeur, nullptr));
    }
    std::fclose(f);
    return true;
}

void TestParite() {
    std::vector<Echantillon> trace;
    Verifie(LireTraceCsv("tests/fixtures/synthetique_arc_gauche.csv", trace),
            "lecture de la trace synthetique");
    Reference ref;
    Verifie(LireReference("tests/fixtures/reference_pretraitement.txt", ref),
            "lecture du fichier de reference");
    Verifie(ref.points == static_cast<int>(vr51::kPointsParGeste),
            "le nombre de points de la reference est celui du C++");
    Verifie(ref.v.size() == vr51::kDimensionVecteur, "la reference a 96 valeurs");
    const vr51::Pretraitement r = Pretraiter(trace);
    Verifie(std::string(vr51::NomDuStatut(r.statut)) == ref.statut, "meme statut que Python");
    Verifie(Proche(r.duree_ms, ref.duree_ms), "meme duree que Python");
    Verifie(Proche(r.longueur_m, ref.longueur_m), "meme longueur que Python");
    double ecart = 0.0;
    for (std::size_t i = 0; i < vr51::kDimensionVecteur && i < ref.v.size(); ++i) {
        ecart = std::fmax(ecart, std::fabs(r.vecteur[i] - ref.v[i]));
    }
    std::printf("ecart maximal au vecteur de reference : %.3g\n", ecart);
    Verifie(ecart <= 1e-9, "les 96 valeurs sont celles de Python a 1e-9 pres");
}

void TestProprietes() {
    const vr51::Pretraitement r = Pretraiter(TraitDroit(0.3, 20, 0.0, 0.0, -1.0));
    Verifie(r.statut == Statut::Ok, "un trait droit est accepte");
    Verifie(r.vecteur[0] == 0.0 && r.vecteur[1] == 0.0 && r.vecteur[2] == 0.0,
            "le premier point est l'origine");
    Verifie(Proche(r.vecteur[vr51::kDimensionVecteur - 1], -1.0), "avancer finit a z = -1");

    const vr51::Pretraitement arriere = Pretraiter(TraitDroit(0.3, 20, 0.0, 0.0, 1.0));
    Verifie(Proche(arriere.vecteur[vr51::kDimensionVecteur - 1], 1.0), "reculer finit a z = +1");

    const vr51::Pretraitement petit = Pretraiter(TraitDroit(0.1, 20, 0.0, 0.0, -1.0));
    const vr51::Pretraitement grand = Pretraiter(TraitDroit(0.4, 20, 0.0, 0.0, -1.0));
    double ecart = 0.0;
    for (std::size_t i = 0; i < vr51::kDimensionVecteur; ++i) {
        ecart = std::fmax(ecart, std::fabs(petit.vecteur[i] - grand.vecteur[i]));
    }
    Verifie(ecart <= 1e-9, "invariance par echelle");
    Verifie(Proche(grand.longueur_m, 4.0 * petit.longueur_m), "la longueur suit l'echelle");

    const vr51::Pretraitement lent = Pretraiter(TraitDroit(0.3, 20, 0.0, 0.0, -1.0, 40.0));
    const vr51::Pretraitement vite = Pretraiter(TraitDroit(0.3, 20, 0.0, 0.0, -1.0, 10.0));
    ecart = 0.0;
    for (std::size_t i = 0; i < vr51::kDimensionVecteur; ++i) {
        ecart = std::fmax(ecart, std::fabs(lent.vecteur[i] - vite.vecteur[i]));
    }
    Verifie(ecart <= 1e-9, "invariance par vitesse");
    Verifie(Proche(lent.duree_ms, 4.0 * vite.duree_ms), "la duree suit la vitesse");
}

void TestRejets() {
    const vr51::Pretraitement peu = Pretraiter(TraitDroit(0.3, 4, 0.0, 0.0, -1.0));
    Verifie(peu.statut == Statut::TropPeuDePoints, "4 echantillons : trop peu de points");
    bool zeros = true;
    for (double v : peu.vecteur) zeros = zeros && (v == 0.0);
    Verifie(zeros, "un rejet rend un vecteur de zeros");

    std::vector<Echantillon> nan_ = TraitDroit(0.3, 20, 0.0, 0.0, -1.0);
    nan_[7].x = std::numeric_limits<double>::quiet_NaN();
    Verifie(Pretraiter(nan_).statut == Statut::ValeurNonFinie, "NaN : valeur non finie");
    nan_[7].x = std::numeric_limits<double>::infinity();
    Verifie(Pretraiter(nan_).statut == Statut::ValeurNonFinie, "infini : valeur non finie");

    std::vector<Echantillon> egal = TraitDroit(0.3, 20, 0.0, 0.0, -1.0);
    egal[5].t_ms = egal[4].t_ms;
    Verifie(Pretraiter(egal).statut == Statut::TempsNonCroissant, "meme temps : non croissant");
    std::vector<Echantillon> recule = TraitDroit(0.3, 20, 0.0, 0.0, -1.0);
    recule[5].t_ms = recule[4].t_ms - 1.0;
    Verifie(Pretraiter(recule).statut == Statut::TempsNonCroissant, "temps qui recule");

    const vr51::Pretraitement court = Pretraiter(TraitDroit(0.04, 20, 0.0, 0.0, -1.0));
    Verifie(court.statut == Statut::TropCourt, "4 cm : trop court");
    Verifie(Proche(court.longueur_m, 0.04, 1e-12) && court.duree_ms > 0.0,
            "trop court rend quand meme longueur et duree");
    Verifie(Pretraiter(TraitDroit(0.0500001, 20, 0.0, 0.0, -1.0)).statut == Statut::Ok,
            "juste au-dessus du seuil : accepte");
}

void TestSegmentsNuls() {
    std::vector<Echantillon> trace;
    for (int i = 0; i < 5; ++i) trace.push_back({double(i), 0.0, 0.0, 0.0});
    for (int i = 0; i < 6; ++i) trace.push_back({5.0 + i, 0.0, 0.0, -0.1 * (i + 1)});
    Verifie(Pretraiter(trace).statut == Statut::Ok, "des segments de longueur nulle sont acceptes");
}

}   // namespace

int main() {
    TestParite();
    TestProprietes();
    TestRejets();
    TestSegmentsNuls();
    std::printf("%d controles, %d echec(s)\n", gControles, gEchecs);
    return gEchecs == 0 ? 0 : 1;
}
