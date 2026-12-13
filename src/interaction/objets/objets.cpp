// objets.cpp - voir objets.hpp.
//
// Comme cotes.cpp, ce module utilise la bibliothèque standard pour rester testable sans le kit du
// moteur (décision D3 : à reprendre avec les types du moteur avant la livraison).
#include "interaction/objets/objets.hpp"
#include "piece/fichier.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace vr51 {

namespace {

std::string Rogner(const std::string &s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> Couper(const std::string &ligne) {
    std::vector<std::string> champs;
    std::string champ;
    std::istringstream flux(ligne);
    while (std::getline(flux, champ, ',')) champs.push_back(Rogner(champ));
    if (!ligne.empty() && ligne.back() == ',') champs.push_back("");
    return champs;
}

bool LireNombre(const std::string &texte, double &valeur) {
    if (texte.empty()) return false;
    char *fin = nullptr;
    valeur = std::strtod(texte.c_str(), &fin);
    return fin != nullptr && *fin == '\0' && std::isfinite(valeur);
}

bool NomValide(const std::string &nom) {
    if (nom.empty()) return false;
    for (char c : nom) {
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

int Hexa(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool LireCouleur(const std::string &texte, double &r, double &v, double &b) {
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

std::string Ligne(int numero) { return "ligne " + std::to_string(numero) + " : "; }

// Demi-étendues de l'empreinte selon les axes x et z de la pièce (boîte alignée qui l'enveloppe).
void DemiEtendues(const FicheObjet &f, double lacetDeg, double &ex, double &ez) {
    const double c = std::fabs(std::cos(Radians(lacetDeg)));
    const double s = std::fabs(std::sin(Radians(lacetDeg)));
    ex = c * f.longueur / 2 + s * f.largeur / 2;
    ez = s * f.longueur / 2 + c * f.largeur / 2;
}

// Les axes de l'objet dans la pièce : x (longueur) et z (largeur), au sol.
void Axes(double lacetDeg, Vec3 &ax, Vec3 &az) {
    ax = TournerLacet({1.0, 0.0, 0.0}, lacetDeg);
    az = TournerLacet({0.0, 0.0, 1.0}, lacetDeg);
}

// Rayon de l'empreinte projetée sur un axe du sol.
double RayonProjete(const FicheObjet &f, double lacetDeg, const Vec3 &axe) {
    Vec3 ax;
    Vec3 az;
    Axes(lacetDeg, ax, az);
    return std::fabs(Produit(ax, axe)) * f.longueur / 2 + std::fabs(Produit(az, axe)) * f.largeur / 2;
}

bool Contient(const std::vector<int> &liste, int valeur) {
    return std::find(liste.begin(), liste.end(), valeur) != liste.end();
}

// Pose de `p` exprimée dans le repère de `base`, et l'inverse.
Pose Relative(const Pose &base, const Pose &p) {
    const Vec3 d = TournerLacet({p.x - base.x, 0.0, p.z - base.z}, -base.lacetDeg);
    return {d.x, p.y - base.y, d.z, AngleNormal(p.lacetDeg - base.lacetDeg)};
}

Pose Composer(const Pose &base, const Pose &relative) {
    const Vec3 d = TournerLacet({relative.x, 0.0, relative.z}, base.lacetDeg);
    return {base.x + d.x, base.y + relative.y, base.z + d.z, AngleNormal(base.lacetDeg + relative.lacetDeg)};
}

// `j` est-il posé directement sur `k` ?
bool PoseSur(const Objet &j, const Objet &k) {
    return PeutPorter(k.fiche) && std::fabs(j.pose.y - (k.pose.y + k.fiche.hauteur)) <= kContact &&
           EmpreinteContenue(j.fiche, j.pose, k);
}

}  // namespace

bool LireTexte(const std::string &chemin, std::string &texte, std::string &erreur) {
    if (!LireTout(chemin, texte)) {
        erreur = "fichier introuvable : " + chemin;
        return false;
    }
    return true;
}

bool ParserCatalogue(const std::string &texte, std::vector<FicheObjet> &fiches, std::string &erreur) {
    fiches.clear();
    std::istringstream flux(texte);
    std::string brute;
    int numero = 0;
    while (std::getline(flux, brute)) {
        ++numero;
        const std::string ligne = Rogner(brute);
        if (ligne.empty() || ligne[0] == '#') continue;
        const std::vector<std::string> c = Couper(ligne);
        if (c.size() != 7) {
            erreur = Ligne(numero) + "attendu « nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele »";
            return false;
        }
        if (c[0] == "nom") continue;   // l'en-tête
        FicheObjet f;
        f.nom = c[0];
        f.forme = c[1];
        f.modele = c[6];
        if (!NomValide(f.nom)) {
            erreur = Ligne(numero) + "nom « " + f.nom + " » : lettres minuscules, chiffres et _ seulement";
            return false;
        }
        if (f.forme != "table" && f.forme != "chaise" && f.forme != "armoire" && f.forme != "ecran" &&
            f.forme != "boite" && f.forme != "bureau" && f.forme != "ordinateur" && f.forme != "fauteuil") {
            erreur = Ligne(numero) + "forme « " + f.forme +
                     " » inconnue (table, chaise, armoire, ecran, boite, bureau, ordinateur, fauteuil)";
            return false;
        }
        double *dimensions[3] = {&f.longueur, &f.largeur, &f.hauteur};
        for (int i = 0; i < 3; ++i) {
            if (!LireNombre(c[2 + i], *dimensions[i]) || *dimensions[i] <= 0.0) {
                erreur = Ligne(numero) + "« " + c[2 + i] +
                         " » n'est pas une dimension en mètres strictement positive (point décimal)";
                return false;
            }
        }
        if (!LireCouleur(c[5], f.rouge, f.vert, f.bleu)) {
            erreur = Ligne(numero) + "couleur « " + c[5] + " » : attendu #rrggbb";
            return false;
        }
        if (f.modele.size() < 5 || f.modele.compare(f.modele.size() - 4, 4, ".obj") != 0) {
            erreur = Ligne(numero) + "modèle « " + f.modele + " » : attendu un fichier .obj";
            return false;
        }
        for (const FicheObjet &autre : fiches) {
            if (autre.nom == f.nom) {
                erreur = Ligne(numero) + "l'objet « " + f.nom + " » est déjà dans le catalogue";
                return false;
            }
        }
        fiches.push_back(f);
    }
    if (fiches.empty()) {
        erreur = "le catalogue ne contient aucun objet";
        return false;
    }
    erreur.clear();
    return true;
}

bool ParserArrangement(const std::string &texte, const std::vector<FicheObjet> &fiches,
                       std::vector<Pose> &poses, std::string &erreur) {
    poses.assign(fiches.size(), Pose{});
    std::vector<bool> vus(fiches.size(), false);
    std::istringstream flux(texte);
    std::string brute;
    int numero = 0;
    while (std::getline(flux, brute)) {
        ++numero;
        const std::string ligne = Rogner(brute);
        if (ligne.empty() || ligne[0] == '#') continue;
        const std::vector<std::string> c = Couper(ligne);
        if (c.size() != 5) {
            erreur = Ligne(numero) + "attendu « nom,x_m,y_m,z_m,lacet_deg »";
            return false;
        }
        if (c[0] == "nom") continue;
        size_t i = 0;
        while (i < fiches.size() && fiches[i].nom != c[0]) ++i;
        if (i == fiches.size()) {
            erreur = Ligne(numero) + "l'objet « " + c[0] + " » n'est pas dans le catalogue";
            return false;
        }
        if (vus[i]) {
            erreur = Ligne(numero) + "l'objet « " + c[0] + " » est placé deux fois";
            return false;
        }
        Pose p;
        if (!LireNombre(c[1], p.x) || !LireNombre(c[2], p.y) || !LireNombre(c[3], p.z) ||
            !LireNombre(c[4], p.lacetDeg)) {
            erreur = Ligne(numero) + "une valeur n'est pas un nombre (point décimal)";
            return false;
        }
        p.lacetDeg = AngleNormal(p.lacetDeg);
        poses[i] = p;
        vus[i] = true;
    }
    for (size_t i = 0; i < fiches.size(); ++i) {
        if (!vus[i]) {
            erreur = "l'objet « " + fiches[i].nom + " » du catalogue n'est pas placé";
            return false;
        }
    }
    erreur.clear();
    return true;
}

bool DansLEmpreinte(const FicheObjet &fiche, const Pose &pose, double x, double z, double marge) {
    const Vec3 local = TournerLacet({x - pose.x, 0.0, z - pose.z}, -pose.lacetDeg);
    return std::fabs(local.x) <= fiche.longueur / 2 + marge && std::fabs(local.z) <= fiche.largeur / 2 + marge;
}

bool EmpreinteContenue(const FicheObjet &petit, const Pose &posePetit, const Objet &grand) {
    Vec3 ax;
    Vec3 az;
    Axes(posePetit.lacetDeg, ax, az);
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            const double x = posePetit.x + ax.x * sx * petit.longueur / 2 + az.x * sz * petit.largeur / 2;
            const double z = posePetit.z + ax.z * sx * petit.longueur / 2 + az.z * sz * petit.largeur / 2;
            if (!DansLEmpreinte(grand.fiche, grand.pose, x, z, kContact)) return false;
        }
    }
    return true;
}

bool Chevauchent(const FicheObjet &fa, const Pose &a, const FicheObjet &fb, const Pose &b) {
    // Les hauteurs d'abord : deux objets l'un au-dessus de l'autre ne se traversent pas.
    if (a.y >= b.y + fb.hauteur - kContact || b.y >= a.y + fa.hauteur - kContact) return false;
    // Puis les empreintes, deux rectangles tournés : ils sont disjoints s'il existe un axe (parmi les
    // quatre côtés) sur lequel leurs ombres ne se recouvrent pas (théorème de l'axe séparateur).
    Vec3 axes[4];
    Axes(a.lacetDeg, axes[0], axes[1]);
    Axes(b.lacetDeg, axes[2], axes[3]);
    const Vec3 entre = {b.x - a.x, 0.0, b.z - a.z};
    for (const Vec3 &axe : axes) {
        const double distance = std::fabs(Produit(entre, axe));
        if (distance >= RayonProjete(fa, a.lacetDeg, axe) + RayonProjete(fb, b.lacetDeg, axe) - kContact) {
            return false;
        }
    }
    return true;
}

bool DansLaPiece(const FicheObjet &fiche, const Pose &pose, const Cotes &cotes) {
    double ex = 0.0;
    double ez = 0.0;
    DemiEtendues(fiche, pose.lacetDeg, ex, ez);
    return pose.x - ex >= -kContact && pose.x + ex <= cotes.largeur + kContact &&
           pose.z - ez >= -cotes.longueur - kContact && pose.z + ez <= kContact && pose.y >= -kContact &&
           pose.y + fiche.hauteur <= cotes.hauteur + kContact;
}

void RamenerDansLaPiece(const FicheObjet &fiche, Pose &pose, const Cotes &cotes) {
    double ex = 0.0;
    double ez = 0.0;
    DemiEtendues(fiche, pose.lacetDeg, ex, ez);
    pose.x = (2 * ex >= cotes.largeur) ? cotes.largeur / 2 : std::max(ex, std::min(cotes.largeur - ex, pose.x));
    pose.z = (2 * ez >= cotes.longueur) ? -cotes.longueur / 2
                                        : std::max(-cotes.longueur + ez, std::min(-ez, pose.z));
}

bool PeutPorter(const FicheObjet &fiche) {
    return fiche.forme == "table" || fiche.forme == "bureau" || fiche.forme == "armoire" || fiche.forme == "boite";
}

double HauteurDAppui(const std::vector<Objet> &objets, int indice, const Pose &pose,
                     const std::vector<int> &exclus, int &support) {
    double haut = 0.0;
    support = -1;
    for (int j = 0; j < int(objets.size()); ++j) {
        if (j == indice || Contient(exclus, j) || !PeutPorter(objets[size_t(j)].fiche)) continue;
        const double dessus = objets[size_t(j)].pose.y + objets[size_t(j)].fiche.hauteur;
        if (dessus > haut && EmpreinteContenue(objets[size_t(indice)].fiche, pose, objets[size_t(j)])) {
            haut = dessus;
            support = j;
        }
    }
    return haut;
}

bool VerifierArrangement(const std::vector<Objet> &objets, const Cotes &cotes, std::string &erreur) {
    for (size_t i = 0; i < objets.size(); ++i) {
        const Objet &o = objets[i];
        if (!DansLaPiece(o.fiche, o.pose, cotes)) {
            erreur = "« " + o.fiche.nom + " » sort de la pièce";
            return false;
        }
        bool porte = std::fabs(o.pose.y) <= kContact;
        for (size_t j = 0; j < objets.size() && !porte; ++j) {
            porte = j != i && PoseSur(o, objets[j]);
        }
        if (!porte) {
            erreur = "« " + o.fiche.nom + " » flotte : sa base n'est ni au sol ni sur le dessus d'un objet";
            return false;
        }
        for (size_t j = i + 1; j < objets.size(); ++j) {
            if (Chevauchent(o.fiche, o.pose, objets[j].fiche, objets[j].pose)) {
                erreur = "« " + o.fiche.nom + " » et « " + objets[j].fiche.nom + " » se traversent";
                return false;
            }
        }
    }
    erreur.clear();
    return true;
}

bool IntersecterRayon(const Objet &objet, const Vec3 &o, const Vec3 &d, double &t) {
    const FicheObjet &f = objet.fiche;
    const Vec3 centre = {objet.pose.x, objet.pose.y + f.hauteur / 2, objet.pose.z};
    const Vec3 q = TournerLacet(o - centre, -objet.pose.lacetDeg);
    const Vec3 e = TournerLacet(d, -objet.pose.lacetDeg);
    const double demi[3] = {f.longueur / 2, f.hauteur / 2, f.largeur / 2};
    const double origine[3] = {q.x, q.y, q.z};
    const double direction[3] = {e.x, e.y, e.z};
    double entree = -1e300;
    double sortie = 1e300;
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(direction[a]) < 1e-12) {
            if (std::fabs(origine[a]) > demi[a]) return false;   // parallèle à la tranche, dehors
            continue;
        }
        double t1 = (-demi[a] - origine[a]) / direction[a];
        double t2 = (demi[a] - origine[a]) / direction[a];
        if (t1 > t2) std::swap(t1, t2);
        entree = std::max(entree, t1);
        sortie = std::min(sortie, t2);
        if (entree > sortie) return false;
    }
    if (sortie < 0.0) return false;   // l'objet est derrière
    t = std::max(entree, 0.0);
    return true;
}

int Viser(const std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d, double portee, double &t) {
    const double norme = Longueur(d);
    if (norme < 1e-12) return -1;
    const Vec3 u = d * (1.0 / norme);
    int meilleur = -1;
    for (int i = 0; i < int(objets.size()); ++i) {
        double ti = 0.0;
        if (IntersecterRayon(objets[size_t(i)], o, u, ti) && ti <= portee && (meilleur < 0 || ti < t)) {
            meilleur = i;
            t = ti;
        }
    }
    return meilleur;
}

int Manipulation::Saisir(const std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d) {
    if (tenu_ >= 0) return tenu_;
    double t = 0.0;
    const int i = Viser(objets, o, d, kPortee, t);
    if (i < 0) return -1;
    const Vec3 u = d * (1.0 / Longueur(d));
    const Vec3 prise = o + u * t;
    const Objet &objet = objets[size_t(i)];
    tenu_ = i;
    plan_ = prise.y;
    const Vec3 decalage = TournerLacet({objet.pose.x - prise.x, 0.0, objet.pose.z - prise.z},
                                       -objet.pose.lacetDeg);
    decalageX_ = decalage.x;
    decalageZ_ = decalage.z;
    aUnPoint_ = true;
    pointX_ = prise.x;
    pointZ_ = prise.z;

    // Ce qui est posé dessus, de proche en proche (un écran sur une table, un livre sur l'écran...).
    portes_.clear();
    std::vector<int> aVoir = {i};
    while (!aVoir.empty()) {
        const int k = aVoir.back();
        aVoir.pop_back();
        for (int j = 0; j < int(objets.size()); ++j) {
            if (j == i || Contient(portes_, j)) continue;
            if (PoseSur(objets[size_t(j)], objets[size_t(k)])) {
                portes_.push_back(j);
                aVoir.push_back(j);
            }
        }
    }
    relatives_.clear();
    permises_ = {objet.pose};
    for (int j : portes_) {
        relatives_.push_back(Relative(objet.pose, objets[size_t(j)].pose));
        permises_.push_back(objets[size_t(j)].pose);
    }
    valide_ = true;
    return i;
}

void Manipulation::Suivre(std::vector<Objet> &objets, const Vec3 &o, const Vec3 &d, double pivotDeg,
                          const Cotes &cotes) {
    if (tenu_ < 0) return;
    Objet &objet = objets[size_t(tenu_)];

    // Le point visé sur le plan de prise. Si le rayon ne rencontre pas ce plan (il s'en éloigne, ou il
    // lui est parallèle), ou le rencontre au-delà de la portée, le point reste à la portée, dans la
    // direction visée. Un rayon vertical ne dit aucune direction : le point ne bouge pas.
    const double horizontal = std::sqrt(d.x * d.x + d.z * d.z);
    if (horizontal > 1e-9) {
        double distance = kPortee;
        if (std::fabs(d.y) > 1e-9) {
            const double t = (plan_ - o.y) / d.y;
            if (t >= 0.0) distance = std::min(kPortee, t * horizontal);
        }
        pointX_ = o.x + d.x / horizontal * distance;
        pointZ_ = o.z + d.z / horizontal * distance;
        aUnPoint_ = true;
    }
    if (!aUnPoint_) return;

    Pose pose = objet.pose;
    pose.lacetDeg = AngleNormal(pose.lacetDeg + pivotDeg);
    const Vec3 decalage = TournerLacet({decalageX_, 0.0, decalageZ_}, pose.lacetDeg);
    pose.x = pointX_ + decalage.x;
    pose.z = pointZ_ + decalage.z;
    RamenerDansLaPiece(objet.fiche, pose, cotes);
    int support = -1;
    pose.y = HauteurDAppui(objets, tenu_, pose, portes_, support);

    objet.pose = pose;
    for (size_t k = 0; k < portes_.size(); ++k) {
        objets[size_t(portes_[k])].pose = Composer(pose, relatives_[k]);
    }

    // Permise ? Tout ce qui bouge reste dans la pièce et ne traverse rien de ce qui ne bouge pas.
    std::vector<int> bougent = portes_;
    bougent.push_back(tenu_);
    valide_ = true;
    for (int m : bougent) {
        const Objet &a = objets[size_t(m)];
        if (!DansLaPiece(a.fiche, a.pose, cotes)) valide_ = false;
        for (int j = 0; j < int(objets.size()) && valide_; ++j) {
            if (Contient(bougent, j)) continue;
            if (Chevauchent(a.fiche, a.pose, objets[size_t(j)].fiche, objets[size_t(j)].pose)) valide_ = false;
        }
        if (!valide_) break;
    }
    if (valide_) {
        permises_[0] = objet.pose;
        for (size_t k = 0; k < portes_.size(); ++k) permises_[k + 1] = objets[size_t(portes_[k])].pose;
    }
}

Relache Manipulation::Relacher(std::vector<Objet> &objets) {
    Relache r;
    if (tenu_ < 0) return r;
    r.objet = tenu_;
    r.portes = portes_;
    if (!valide_) {
        r.ramene = true;
        objets[size_t(tenu_)].pose = permises_[0];
        for (size_t k = 0; k < portes_.size(); ++k) objets[size_t(portes_[k])].pose = permises_[k + 1];
    }
    HauteurDAppui(objets, tenu_, objets[size_t(tenu_)].pose, portes_, r.support);
    if (std::fabs(objets[size_t(tenu_)].pose.y) <= kContact) r.support = -1;
    tenu_ = -1;
    portes_.clear();
    relatives_.clear();
    permises_.clear();
    aUnPoint_ = false;
    valide_ = true;
    return r;
}

}  // namespace vr51
