// panneau.cpp - voir panneau.hpp.
//
// Ce module utilise la bibliothèque standard (chaînes, tableaux) pour rester testable sans le kit du
// moteur ; il est à reprendre avec les types du moteur avant la livraison (décision D3).
#include "interface/panneau.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <utility>

#include "interaction/geometrie.hpp"
#include "interface/police.hpp"
#include "piece/fichier.hpp"
#include "piece/lecture.hpp"

namespace vr51 {

namespace {

using Mot = std::vector<char32_t>;

std::string EnTexte(const Mot &mot) {
    std::string s;
    for (char32_t p : mot) s += EnUtf8(p);
    return s;
}

// Le texte en paragraphes (séparés par « | »), chacun en mots de glyphes. Refuse un caractère que la
// police ne connaît pas.
bool Decouper(const std::string &texte, std::vector<std::vector<Mot>> &paragraphes, std::string &erreur) {
    std::vector<char32_t> points;
    if (!DecoderUtf8(texte, points)) {
        erreur = "le texte n'est pas de l'UTF-8 valide";
        return false;
    }
    paragraphes.assign(1, std::vector<Mot>());
    Mot mot;
    auto finMot = [&] {
        if (!mot.empty()) paragraphes.back().push_back(mot);
        mot.clear();
    };
    for (char32_t brut : points) {
        const char32_t p = EnCapitale(brut);
        if (p == U'|') {
            finMot();
            paragraphes.emplace_back();
            continue;
        }
        if (p == U' ') {
            finMot();
            continue;
        }
        char32_t glyphes[2];
        const int n = Decomposer(p, glyphes);
        for (int i = 0; i < n; ++i) {
            Glyphe g;
            if (!GlypheDe(glyphes[i], g)) {
                erreur = "le caractère « " + EnUtf8(brut) + " » n'est pas dans la police du panneau";
                return false;
            }
            mot.push_back(glyphes[i]);
        }
    }
    finMot();
    return true;
}

int LargeurEnCellules(size_t glyphes) { return glyphes == 0 ? 0 : int(glyphes) * kPasCaractere - 1; }

void Allumer(std::vector<std::string> &grille, int rangee, int colonne, uint8_t bits) {
    for (int c = 0; c < kColonnes; ++c) {
        if ((bits >> (kColonnes - 1 - c)) & 1) grille[size_t(rangee)][size_t(colonne + c)] = '#';
    }
}

}  // namespace

bool MettreEnPage(const Panneau &p, Mise &mise, std::string &erreur) {
    mise = Mise{};
    if (!(p.largeur > 0.0) || !(p.hauteurLettre > 0.0) || !std::isfinite(p.largeur) ||
        !std::isfinite(p.hauteurLettre)) {
        erreur = "la largeur et la hauteur de lettre doivent être strictement positives";
        return false;
    }
    const double cellule = p.hauteurLettre / double(kCorps);
    const double largeurEnCellules = p.largeur / cellule;
    // n glyphes tiennent s'ils font n * 6 - 1 cellules et que la marge est de chaque côté.
    const int parLigne = int(std::floor((largeurEnCellules - 2.0 * kMarge + 1.0) / double(kPasCaractere) + 1e-9));
    if (parLigne < 1) {
        erreur = "le panneau est trop étroit pour une seule lettre à cette hauteur";
        return false;
    }
    std::vector<std::vector<Mot>> paragraphes;
    if (!Decouper(p.texte, paragraphes, erreur)) return false;

    // Retour à la ligne : on remplit chaque ligne de mots tant que ça tient.
    std::vector<Mot> lignes;
    for (const std::vector<Mot> &mots : paragraphes) {
        if (mots.empty()) {
            lignes.emplace_back();   // une ligne vide voulue (« || »)
            continue;
        }
        Mot courante;
        for (const Mot &mot : mots) {
            if (int(mot.size()) > parLigne) {
                erreur = "le mot « " + EnTexte(mot) + " » (" + std::to_string(mot.size()) +
                         " lettres) ne tient pas sur une ligne de " + std::to_string(parLigne) +
                         " lettres : élargir le panneau ou réduire la lettre";
                return false;
            }
            const size_t avec = courante.empty() ? mot.size() : courante.size() + 1 + mot.size();
            if (int(avec) > parLigne) {
                lignes.push_back(courante);
                courante = mot;
            } else {
                if (!courante.empty()) courante.push_back(U' ');
                courante.insert(courante.end(), mot.begin(), mot.end());
            }
        }
        lignes.push_back(courante);
    }
    if (std::all_of(lignes.begin(), lignes.end(), [](const Mot &l) { return l.empty(); })) {
        erreur = "le texte est vide";
        return false;
    }

    // La hauteur de chaque ligne : 3 cellules d'accent si une lettre en a un, puis le pas de ligne.
    std::vector<int> accents(lignes.size(), 0);
    size_t largeurMax = 0;
    for (size_t i = 0; i < lignes.size(); ++i) {
        for (char32_t point : lignes[i]) {
            Glyphe g;
            if (GlypheDe(point, g) && g.accentue()) accents[i] = kAccent;
        }
        largeurMax = std::max(largeurMax, lignes[i].size());
    }
    int rangees = 0;
    for (int a : accents) rangees += a + kPasLigne;
    rangees -= 1;   // pas de vide sous la dernière ligne
    const int colonnes = LargeurEnCellules(largeurMax);

    mise.colonnes = colonnes;
    mise.rangees = rangees;
    mise.grille.assign(size_t(rangees), std::string(size_t(colonnes), '.'));
    int haut = 0;
    for (size_t i = 0; i < lignes.size(); ++i) {
        const int decalage = p.alignement == Alignement::Centre
                                 ? (colonnes - LargeurEnCellules(lignes[i].size())) / 2
                                 : 0;
        for (size_t k = 0; k < lignes[i].size(); ++k) {
            Glyphe g;
            GlypheDe(lignes[i][k], g);
            const int colonne = decalage + int(k) * kPasCaractere;
            if (accents[i] > 0) {
                Allumer(mise.grille, haut, colonne, g.accent[0]);
                Allumer(mise.grille, haut + 1, colonne, g.accent[1]);
            }
            for (int r = 0; r < kCorps; ++r) Allumer(mise.grille, haut + accents[i] + r, colonne, g.corps[r]);
            if (g.dessous != 0 && haut + accents[i] + kCorps < rangees) {
                Allumer(mise.grille, haut + accents[i] + kCorps, colonne, g.dessous);
            }
        }
        haut += accents[i] + kPasLigne;
    }
    for (const Mot &l : lignes) mise.lignes.push_back(EnTexte(l));

    mise.cellule = cellule;
    mise.largeurPanneau = p.largeur;
    mise.hauteurPanneau = double(rangees + 2 * kMarge) * cellule;
    mise.origineY = mise.hauteurPanneau / 2.0 - double(kMarge) * cellule;
    mise.origineX = p.alignement == Alignement::Centre ? -double(colonnes) * cellule / 2.0
                                                       : -p.largeur / 2.0 + double(kMarge) * cellule;
    erreur.clear();
    return true;
}

std::vector<Rect> Carres(const Mise &mise) {
    std::vector<Rect> rects;
    // Les rectangles encore ouverts à la rangée précédente, par (colonne de début, colonne de fin).
    std::map<std::pair<int, int>, size_t> ouverts;
    for (int r = 0; r < mise.rangees; ++r) {
        std::map<std::pair<int, int>, size_t> suivants;
        const std::string &ligne = mise.grille[size_t(r)];
        int c = 0;
        while (c < mise.colonnes) {
            if (ligne[size_t(c)] != '#') {
                ++c;
                continue;
            }
            int fin = c;
            while (fin + 1 < mise.colonnes && ligne[size_t(fin + 1)] == '#') ++fin;
            const std::pair<int, int> cle(c, fin);
            const auto it = ouverts.find(cle);
            size_t indice;
            if (it != ouverts.end()) {
                indice = it->second;
            } else {
                indice = rects.size();
                rects.emplace_back();
                rects[indice].x0 = mise.origineX + double(c) * mise.cellule;
                rects[indice].x1 = mise.origineX + double(fin + 1) * mise.cellule;
                rects[indice].y0 = mise.origineY - double(r) * mise.cellule;
            }
            rects[indice].y1 = mise.origineY - double(r + 1) * mise.cellule;
            suivants[cle] = indice;
            c = fin + 1;
        }
        ouverts.swap(suivants);
    }
    // y0 est le bord haut, y1 le bord bas : on les range du bas vers le haut.
    for (Rect &r : rects) std::swap(r.y0, r.y1);
    return rects;
}

std::vector<Coin> CoinsDansLaPiece(const Panneau &p, const Mise &m) {
    const double l = m.largeurPanneau / 2.0;
    const double h = m.hauteurPanneau / 2.0;
    const double profondeurs[2] = {kReliefTexte, -kEpaisseurPanneau};
    std::vector<Coin> coins;
    for (double w : profondeurs) {
        const double us[4] = {-l, l, l, -l};
        const double vs[4] = {-h, -h, h, h};
        for (int i = 0; i < 4; ++i) {
            const Vec3 d = TournerLacet({us[i], vs[i], w}, p.lacetDeg);
            coins.push_back({p.x + d.x, p.y + d.y, p.z + d.z});
        }
    }
    return coins;
}

std::string ObjetTraverse(const Panneau &p, const Mise &m, const std::vector<Objet> &objets) {
    const double bas = p.y - m.hauteurPanneau / 2.0;
    const double haut = p.y + m.hauteurPanneau / 2.0;
    const int pas = std::max(1, int(std::ceil(m.largeurPanneau / 0.05)));
    const double profondeurs[3] = {-kEpaisseurPanneau, 0.0, kReliefTexte};
    for (const Objet &o : objets) {
        if (o.pose.y > haut || o.pose.y + o.fiche.hauteur < bas) continue;   // au-dessous ou au-dessus
        for (double w : profondeurs) {
            for (int i = 0; i <= pas; ++i) {
                const double u = -m.largeurPanneau / 2.0 + m.largeurPanneau * double(i) / double(pas);
                const Vec3 d = TournerLacet({u, 0.0, w}, p.lacetDeg);
                if (DansLEmpreinte(o.fiche, o.pose, p.x + d.x, p.z + d.z, 0.0)) return o.fiche.nom;
            }
        }
    }
    return std::string();
}

std::string ElementMuralTraverse(const Panneau &p, const Mise &m, const Cotes &cotes,
                                 const std::vector<ElementMural> &elements) {
    const std::vector<Coin> coins = CoinsDansLaPiece(p, m);
    double mini[3] = {coins[0].x, coins[0].y, coins[0].z};
    double maxi[3] = {coins[0].x, coins[0].y, coins[0].z};
    for (const Coin &c : coins) {
        const double v[3] = {c.x, c.y, c.z};
        for (int i = 0; i < 3; ++i) {
            mini[i] = std::min(mini[i], v[i]);
            maxi[i] = std::max(maxi[i], v[i]);
        }
    }
    constexpr double kContact = 0.001;
    for (size_t rang = 0; rang < elements.size(); ++rang) {
        const Boite b = BoiteDElement(elements[rang], cotes, int(rang));
        const double centre[3] = {b.cx, b.cy, b.cz};
        const double taille[3] = {b.tx, b.ty, b.tz};
        bool recoupe = true;
        for (int i = 0; i < 3; ++i) {
            const double bas = centre[i] - taille[i] / 2.0;
            const double haut = centre[i] + taille[i] / 2.0;
            if (maxi[i] <= bas + kContact || mini[i] >= haut - kContact) recoupe = false;
        }
        if (recoupe) return elements[rang].nom;
    }
    return std::string();
}

bool ParserPanneaux(const std::string &texte, const Cotes &cotes, std::vector<Panneau> &panneaux,
                    std::string &erreur) {
    panneaux.clear();
    std::istringstream flux(texte);
    std::string ligne;
    int numero = 0;
    while (std::getline(flux, ligne)) {
        ++numero;
        ligne = Rogner(ligne);
        if (ligne.empty() || ligne[0] == '#') continue;
        const std::string ici = "ligne " + std::to_string(numero) + " : ";
        const std::vector<std::string> champs = Champs(ligne, 11);
        if (champs.size() != 11) {
            erreur = ici + "attendu « nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,"
                           "encre,texte »";
            return false;
        }
        if (champs[0] == "nom") continue;   // l'en-tête
        Panneau p;
        p.nom = champs[0];
        if (!EstUnIdentifiant(p.nom)) {
            erreur = ici + "le nom « " + p.nom + " » doit être fait de lettres minuscules, de chiffres et de _";
            return false;
        }
        double *nombres[6] = {&p.x, &p.y, &p.z, &p.lacetDeg, &p.largeur, &p.hauteurLettre};
        const char *noms[6] = {"x_m", "y_m", "z_m", "lacet_deg", "largeur_m", "hauteur_lettre_m"};
        for (int i = 0; i < 6; ++i) {
            if (!LireNombreFini(champs[size_t(1 + i)], *nombres[i])) {
                erreur = ici + noms[i] + " : « " + champs[size_t(1 + i)] + " » n'est pas un nombre";
                return false;
            }
        }
        if (p.largeur <= 0.0 || p.hauteurLettre <= 0.0) {
            erreur = ici + "largeur_m et hauteur_lettre_m doivent être strictement positives";
            return false;
        }
        if (champs[7] == "gauche") {
            p.alignement = Alignement::Gauche;
        } else if (champs[7] == "centre") {
            p.alignement = Alignement::Centre;
        } else {
            erreur = ici + "alignement « " + champs[7] + " » inconnu (gauche, centre)";
            return false;
        }
        if (!LireCouleur(champs[8], p.fond.rouge, p.fond.vert, p.fond.bleu) ||
            !LireCouleur(champs[9], p.encre.rouge, p.encre.vert, p.encre.bleu)) {
            erreur = ici + "fond et encre s'écrivent #rrggbb";
            return false;
        }
        p.texte = champs[10];
        Mise mise;
        std::string motif;
        if (!MettreEnPage(p, mise, motif)) {
            erreur = ici + "« " + p.nom + " » : " + motif;
            return false;
        }
        for (const Coin &c : CoinsDansLaPiece(p, mise)) {
            if (c.x < -1e-9 || c.x > cotes.largeur + 1e-9 || c.y < -1e-9 || c.y > cotes.hauteur + 1e-9 ||
                c.z > 1e-9 || c.z < -cotes.longueur - 1e-9) {
                erreur = ici + "« " + p.nom + " » sort de la pièce (un coin tombe en x " + std::to_string(c.x) +
                         ", y " + std::to_string(c.y) + ", z " + std::to_string(c.z) + ")";
                return false;
            }
        }
        // Il doit regarder vers l'intérieur : une planche collée au mur, tournée vers lui, ne sort pas de la
        // pièce mais son texte est caché (le lacet est alors à l'envers : voir panneau.hpp).
        const Vec3 devant = TournerLacet({0.0, 0.0, kReculMin}, p.lacetDeg);
        const double ex = p.x + devant.x, ez = p.z + devant.z;
        if (ex < 0.0 || ex > cotes.largeur || ez > 0.0 || ez < -cotes.longueur) {
            erreur = ici + "« " + p.nom + " » regarde vers un mur (moins de 30 cm de pièce devant lui) : le lacet "
                           "est peut-être à l'envers (un mur lointain se lit avec le lacet de la personne qui le regarde)";
            return false;
        }
        for (const Panneau &autre : panneaux) {
            if (autre.nom == p.nom) {
                erreur = ici + "« " + p.nom + " » est donné deux fois";
                return false;
            }
        }
        panneaux.push_back(p);
    }
    erreur.clear();
    return true;
}

bool LirePanneaux(const std::string &chemin, const Cotes &cotes, std::vector<Panneau> &panneaux, bool &trouve,
                  std::string &erreur) {
    panneaux.clear();
    std::FILE *f = Ouvrir(chemin, "rb");
    if (f == nullptr) {
        trouve = false;
        erreur.clear();
        return true;
    }
    trouve = true;
    std::string contenu;
    char tampon[4096];
    size_t n;
    while ((n = std::fread(tampon, 1, sizeof tampon, f)) > 0) contenu.append(tampon, n);
    std::fclose(f);
    if (!ParserPanneaux(contenu, cotes, panneaux, erreur)) {
        erreur = chemin + " " + erreur;
        return false;
    }
    return true;
}

double FocalePixels(double largeurImagePx, double champHorizontalRad) {
    return (largeurImagePx / 2.0) / std::tan(champHorizontalRad / 2.0);
}

double TaillePixels(double tailleM, double profondeurM, double focalePx) {
    return focalePx * tailleM / profondeurM;
}

double ProfondeurMaxLisible(double celluleM, double focalePx, double pixelsMin) {
    return focalePx * celluleM / pixelsMin;
}

double HauteurLettreMinimale(double profondeurM, double focalePx, double pixelsMin) {
    return double(kCorps) * pixelsMin * profondeurM / focalePx;
}

}  // namespace vr51
