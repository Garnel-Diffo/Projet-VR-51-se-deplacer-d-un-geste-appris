// pretraitement.hpp - la trace brute d'un geste devient un vecteur pour le reseau.
//
// C'est la version C++ de ml/pretraitement.py : MEME algorithme, memes constantes, meme ordre des
// operations en double. Le test tests/cpp/test_pretraitement.cpp verifie, sur le fichier de
// reference fabrique par Python, que les deux donnent le meme resultat a 1e-9 pres.
//
// Aucune dependance : ni le kit du moteur, ni Python. Ce fichier se compile seul (C++17).

#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace vr51 {

// Constantes communes (a garder identiques a ml/constantes.py).
constexpr std::size_t kPointsParGeste = 32;
constexpr std::size_t kDimensionVecteur = kPointsParGeste * 3;
constexpr std::size_t kEchantillonsMin = 5;
constexpr double kLongueurMinM = 0.05;

// Un echantillon de la manette : temps depuis l'appui (ms) et position (m), repere de la scene.
struct Echantillon {
    double t_ms;
    double x;
    double y;
    double z;
};

enum class Statut {
    Ok,
    TropPeuDePoints,
    ValeurNonFinie,
    TempsNonCroissant,
    TropCourt,
};

struct Pretraitement {
    Statut statut = Statut::TropPeuDePoints;
    std::array<double, kDimensionVecteur> vecteur{};   // des zeros si le statut n'est pas Ok
    double duree_ms = 0.0;                              // 0 sauf pour Ok et TropCourt
    double longueur_m = 0.0;                            // idem
};

// Pretraite une trace. Ne leve jamais d'exception : le statut dit pourquoi une trace est ecartee.
Pretraitement Pretraiter(const std::vector<Echantillon> &trace);

// Le nom du statut, identique a celui de ml/pretraitement.py ("ok", "trop_court", ...).
const char *NomDuStatut(Statut statut);

}   // namespace vr51
