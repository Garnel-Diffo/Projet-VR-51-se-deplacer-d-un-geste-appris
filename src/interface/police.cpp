// police.cpp - voir police.hpp.
#include "interface/police.hpp"

#include <map>

namespace vr51 {

namespace {

// Une ligne de cinq cellules, « # » allumée, « . » éteinte, en un nombre de 5 bits.
uint8_t Ligne(const char *cinq) {
    uint8_t v = 0;
    for (int i = 0; i < kColonnes; ++i) v = uint8_t((v << 1) | (cinq[i] == '#' ? 1 : 0));
    return v;
}

struct Dessin {
    char32_t point;
    const char *corps[kCorps];
    const char *dessous;   // nullptr : rien sous la base
};

// Les glyphes de base. Chaque capitale est lisible à la main : le dessin ci-dessous EST la police.
const Dessin kDessins[] = {
    {U' ', {".....", ".....", ".....", ".....", ".....", ".....", "....."}, nullptr},
    {U'A', {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}, nullptr},
    {U'B', {"####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."}, nullptr},
    {U'C', {".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."}, nullptr},
    {U'D', {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."}, nullptr},
    {U'E', {"#####", "#....", "#....", "####.", "#....", "#....", "#####"}, nullptr},
    {U'F', {"#####", "#....", "#....", "####.", "#....", "#....", "#...."}, nullptr},
    {U'G', {".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".###."}, nullptr},
    {U'H', {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}, nullptr},
    {U'I', {".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}, nullptr},
    {U'J', {"..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."}, nullptr},
    {U'K', {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"}, nullptr},
    {U'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}, nullptr},
    {U'M', {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"}, nullptr},
    {U'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"}, nullptr},
    {U'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}, nullptr},
    {U'P', {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."}, nullptr},
    {U'Q', {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"}, nullptr},
    {U'R', {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"}, nullptr},
    {U'S', {".####", "#....", "#....", ".###.", "....#", "....#", "####."}, nullptr},
    {U'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}, nullptr},
    {U'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}, nullptr},
    {U'V', {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."}, nullptr},
    {U'W', {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"}, nullptr},
    {U'X', {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"}, nullptr},
    {U'Y', {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."}, nullptr},
    {U'Z', {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"}, nullptr},
    {U'0', {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."}, nullptr},
    {U'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}, nullptr},
    {U'2', {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}, nullptr},
    {U'3', {"#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."}, nullptr},
    {U'4', {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}, nullptr},
    {U'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}, nullptr},
    {U'6', {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}, nullptr},
    {U'7', {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."}, nullptr},
    {U'8', {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}, nullptr},
    {U'9', {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}, nullptr},
    {U'.', {".....", ".....", ".....", ".....", ".....", ".##..", ".##.."}, nullptr},
    {U',', {".....", ".....", ".....", ".....", ".....", "..##.", "..##."}, ".#..."},
    {U':', {".....", ".....", "..#..", ".....", ".....", "..#..", "....."}, nullptr},
    {U';', {".....", ".....", "..#..", ".....", ".....", "..##.", "..##."}, ".#..."},
    {U'!', {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."}, nullptr},
    {U'?', {".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."}, nullptr},
    {U'\'', {"..#..", "..#..", ".#...", ".....", ".....", ".....", "....."}, nullptr},
    {U'"', {".#.#.", ".#.#.", ".....", ".....", ".....", ".....", "....."}, nullptr},
    {U'-', {".....", ".....", ".....", "#####", ".....", ".....", "....."}, nullptr},
    {U'+', {".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."}, nullptr},
    {U'=', {".....", ".....", "#####", ".....", "#####", ".....", "....."}, nullptr},
    {U'/', {"....#", "....#", "...#.", "..#..", ".#...", "#....", "#...."}, nullptr},
    {U'(', {"...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."}, nullptr},
    {U')', {".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."}, nullptr},
    {U'<', {"...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."}, nullptr},
    {U'>', {".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."}, nullptr},
    {U'_', {".....", ".....", ".....", ".....", ".....", ".....", "#####"}, nullptr},
    {U'°', {".##..", "#..#.", ".##..", ".....", ".....", ".....", "....."}, nullptr},
    {U'%', {"##...", "##..#", "...#.", "..#..", ".#...", "#..##", "...##"}, nullptr},
    {U'←', {".....", "..#..", ".#...", "#####", ".#...", "..#..", "....."}, nullptr},
    {U'→', {".....", "..#..", "...#.", "#####", "...#.", "..#..", "....."}, nullptr},
    {U'↑', {"..#..", ".###.", "#.#.#", "..#..", "..#..", "..#..", "..#.."}, nullptr},
    {U'↓', {"..#..", "..#..", "..#..", "..#..", "#.#.#", ".###.", "..#.."}, nullptr},
};

enum class Marque { Aigu, Grave, Circonflexe, Trema, Cedille };

struct Accentuee {
    char32_t point;
    char32_t base;
    Marque marque;
};

const Accentuee kAccentuees[] = {
    {U'À', U'A', Marque::Grave},       {U'Â', U'A', Marque::Circonflexe}, {U'Ä', U'A', Marque::Trema},
    {U'É', U'E', Marque::Aigu},        {U'È', U'E', Marque::Grave},       {U'Ê', U'E', Marque::Circonflexe},
    {U'Ë', U'E', Marque::Trema},       {U'Î', U'I', Marque::Circonflexe}, {U'Ï', U'I', Marque::Trema},
    {U'Ô', U'O', Marque::Circonflexe}, {U'Ö', U'O', Marque::Trema},       {U'Ù', U'U', Marque::Grave},
    {U'Û', U'U', Marque::Circonflexe}, {U'Ü', U'U', Marque::Trema},       {U'Ç', U'C', Marque::Cedille},
};

// Les deux lignes d'accent, la plus haute d'abord.
void Marquer(Glyphe &g, Marque m) {
    switch (m) {
        case Marque::Aigu: g.accent[0] = Ligne("...#."); g.accent[1] = Ligne("..#.."); break;
        case Marque::Grave: g.accent[0] = Ligne(".#..."); g.accent[1] = Ligne("..#.."); break;
        case Marque::Circonflexe: g.accent[0] = Ligne("..#.."); g.accent[1] = Ligne(".#.#."); break;
        case Marque::Trema: g.accent[0] = 0; g.accent[1] = Ligne(".#.#."); break;
        case Marque::Cedille: g.dessous = Ligne("..#.."); break;
    }
}

Glyphe Construire(const Dessin &d) {
    Glyphe g;
    for (int i = 0; i < kCorps; ++i) g.corps[i] = Ligne(d.corps[i]);
    if (d.dessous != nullptr) g.dessous = Ligne(d.dessous);
    return g;
}

const std::map<char32_t, Glyphe> &Table() {
    static const std::map<char32_t, Glyphe> table = [] {
        std::map<char32_t, Glyphe> t;
        for (const Dessin &d : kDessins) t[d.point] = Construire(d);
        for (const Accentuee &a : kAccentuees) {
            Glyphe g = t.at(a.base);
            Marquer(g, a.marque);
            t[a.point] = g;
        }
        return t;
    }();
    return table;
}

}  // namespace

bool DecoderUtf8(const std::string &texte, std::vector<char32_t> &points) {
    points.clear();
    const size_t n = texte.size();
    size_t i = 0;
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(texte[i]);
        int suite = 0;
        char32_t p = 0;
        char32_t minimum = 0;
        if (c < 0x80) {
            p = c;
        } else if ((c & 0xE0) == 0xC0) {
            suite = 1;
            p = c & 0x1F;
            minimum = 0x80;
        } else if ((c & 0xF0) == 0xE0) {
            suite = 2;
            p = c & 0x0F;
            minimum = 0x800;
        } else if ((c & 0xF8) == 0xF0) {
            suite = 3;
            p = c & 0x07;
            minimum = 0x10000;
        } else {
            return false;
        }
        for (int k = 1; k <= suite; ++k) {
            if (i + size_t(k) >= n) return false;
            const unsigned char s = static_cast<unsigned char>(texte[i + size_t(k)]);
            if ((s & 0xC0) != 0x80) return false;
            p = (p << 6) | (s & 0x3F);
        }
        if (suite > 0 && p < minimum) return false;
        points.push_back(p);
        i += size_t(suite) + 1;
    }
    return true;
}

char32_t EnCapitale(char32_t p) {
    if (p >= U'a' && p <= U'z') return p - 32;
    if (p >= 0xE0 && p <= 0xFE && p != 0xF7) return p - 0x20;
    if (p == 0x153) return 0x152;                       // œ
    if (p == 0x2018 || p == 0x2019) return U'\'';        // ‘ ’
    if (p == 0xAB || p == 0xBB) return U'"';             // « »
    if (p == 0xA0) return U' ';                          // espace insécable
    return p;
}

bool GlypheDe(char32_t point, Glyphe &glyphe) {
    const std::map<char32_t, Glyphe> &t = Table();
    const auto it = t.find(point);
    if (it == t.end()) return false;
    glyphe = it->second;
    return true;
}

int Decomposer(char32_t point, char32_t sortie[2]) {
    if (point == 0x152) {   // Œ
        sortie[0] = U'O';
        sortie[1] = U'E';
        return 2;
    }
    sortie[0] = point;
    return 1;
}

std::string EnUtf8(char32_t p) {
    std::string s;
    if (p < 0x80) {
        s += char(p);
    } else if (p < 0x800) {
        s += char(0xC0 | (p >> 6));
        s += char(0x80 | (p & 0x3F));
    } else if (p < 0x10000) {
        s += char(0xE0 | (p >> 12));
        s += char(0x80 | ((p >> 6) & 0x3F));
        s += char(0x80 | (p & 0x3F));
    } else {
        s += char(0xF0 | (p >> 18));
        s += char(0x80 | ((p >> 12) & 0x3F));
        s += char(0x80 | ((p >> 6) & 0x3F));
        s += char(0x80 | (p & 0x3F));
    }
    return s;
}

}  // namespace vr51
