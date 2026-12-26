// police.hpp - la police du panneau : des capitales de 5 colonnes sur 7 lignes, dessinées par nous.
//
// Pourquoi une police à nous : toute la scène est faite de boîtes teintées, sans texture ; le texte
// l'est aussi, en un seul maillage de petits carrés (un carré par suite de cellules allumées d'une
// ligne). Le cadre demande un texte « lisible », donc mesurable : avec une grille de cellules, on sait
// exactement combien de pixels fait chaque cellule à une distance donnée (voir panneau.hpp) et on
// peut relire le texte dans une capture (outils/mesurer_panneau.py). Voir la décision D10.
//
// Le texte est écrit en UTF-8 ; il est mis en capitales à la lecture (« é » devient « É »). Les
// caractères pris en charge sont ceux que le français d'une consigne demande : les lettres (avec
// é è ê ë à â ä î ï ô ö ù û ü ç œ), les chiffres, la ponctuation . , : ; ! ? ' " - + = / ( ) < > _ ° %
// et les quatre flèches ← → ↑ ↓. Tout autre caractère est refusé à la lecture du fichier, avec le
// numéro de ligne : on ne dessine pas un carré à la place d'une lettre qu'on ne sait pas faire.
//
// Rien ici ne dépend du kit du moteur : testé par tests/cpp/test_panneau.cpp.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace vr51 {

constexpr int kColonnes = 5;          // largeur d'un glyphe, en cellules
constexpr int kCorps = 7;             // hauteur d'une capitale, en cellules
constexpr int kAccent = 3;            // au-dessus : 2 lignes d'accent et 1 ligne vide
constexpr int kPasCaractere = 6;      // de la gauche d'un glyphe à la gauche du suivant (5 + 1 vide)
constexpr int kPasLigne = 9;          // d'une ligne à la suivante : corps 7, cédille ou virgule 1, vide 1

struct Glyphe {
    // Chaque ligne est un nombre de 5 bits : le bit 4 est la colonne de gauche, le bit 0 celle de droite.
    uint8_t corps[kCorps] = {};
    uint8_t accent[2] = {};     // les deux lignes au-dessus de la capitale (la plus haute d'abord)
    uint8_t dessous = 0;        // la ligne sous la base : cédille, queue de la virgule
    bool accentue() const { return accent[0] != 0 || accent[1] != 0; }
};

// Décode un texte UTF-8. Rend false s'il est mal formé (octet isolé, séquence tronquée, surlongue).
bool DecoderUtf8(const std::string &texte, std::vector<char32_t> &points);

// Les capitales : a-z et les lettres accentuées passent en capitales ; les autres points restent.
char32_t EnCapitale(char32_t point);

// Le glyphe d'un point de code (déjà en capitale). Rend false si la police ne le connaît pas.
bool GlypheDe(char32_t point, Glyphe &glyphe);

// Le point de code, écrit en UTF-8 (pour les messages d'erreur).
std::string EnUtf8(char32_t point);

// Un point de code qui s'écrit avec deux glyphes (œ donne O puis E) : rend le nombre de glyphes et
// les remplit ; pour tous les autres, 1.
int Decomposer(char32_t point, char32_t sortie[2]);

}  // namespace vr51
