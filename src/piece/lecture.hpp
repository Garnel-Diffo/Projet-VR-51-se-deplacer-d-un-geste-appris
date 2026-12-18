// lecture.hpp - les petits outils de lecture des fichiers de données (cotes, murs, panneaux, sons).
//
// Rien ici ne dépend du kit du moteur. Ils étaient dans cotes.cpp ; le panneau et le son lisent les
// mêmes sortes de fichiers (une ligne par élément, des champs séparés par des virgules, le point
// comme séparateur décimal, # pour un commentaire), donc ils sont écrits une seule fois, ici.
#pragma once

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace vr51 {

// Enlève les espaces, les tabulations et les retours chariot aux deux bouts.
inline std::string Rogner(const std::string &s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

// Lit un nombre décimal avec le point ; refuse tout caractère en trop (« 6,00 », « 6m »).
inline bool LireNombre(const std::string &texte, double &valeur) {
    if (texte.empty()) return false;
    char *fin = nullptr;
    valeur = std::strtod(texte.c_str(), &fin);
    return fin != nullptr && *fin == '\0';
}

// Un nombre fini, sinon false (« nan » et « inf » sont lus par strtod, pas par nous).
inline bool LireNombreFini(const std::string &texte, double &valeur) {
    return LireNombre(texte, valeur) && std::isfinite(valeur);
}

inline int Hexa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// « #rrggbb » vers trois canaux de 0 à 1.
inline bool LireCouleur(const std::string &texte, double &r, double &v, double &b) {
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

// Un nom sans espace : lettres minuscules, chiffres et « _ » (il sert d'étiquette dans les journaux).
inline bool EstUnIdentifiant(const std::string &nom) {
    if (nom.empty()) return false;
    for (char c : nom) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

// Coupe une ligne aux virgules, chaque champ rogné. Avec `maximum` > 0, la ligne est coupée en au plus
// `maximum` champs : le dernier garde tout le reste, virgules comprises (un texte de panneau en contient).
inline std::vector<std::string> Champs(const std::string &ligne, size_t maximum = 0) {
    std::vector<std::string> champs;
    size_t debut = 0;
    for (;;) {
        const size_t virgule = ligne.find(',', debut);
        const bool dernier = virgule == std::string::npos || (maximum > 0 && champs.size() + 1 == maximum);
        champs.push_back(Rogner(ligne.substr(debut, dernier ? std::string::npos : virgule - debut)));
        if (dernier) break;
        debut = virgule + 1;
    }
    return champs;
}

}  // namespace vr51
