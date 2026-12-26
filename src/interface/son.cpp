// son.cpp - voir son.hpp.
//
// Ce module utilise la bibliothèque standard (chaînes, flux) pour rester testable sans le kit du
// moteur ; il est à reprendre avec les types du moteur avant la livraison (décision D3).
#include "interface/son.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "piece/fichier.hpp"
#include "piece/lecture.hpp"

namespace vr51 {

bool ParserSons(const std::string &texte, const Cotes &cotes, std::vector<Source> &sources, std::string &erreur) {
    sources.clear();
    std::istringstream flux(texte);
    std::string ligne;
    int numero = 0;
    while (std::getline(flux, ligne)) {
        ++numero;
        ligne = Rogner(ligne);
        if (ligne.empty() || ligne[0] == '#') continue;
        const std::string ici = "ligne " + std::to_string(numero) + " : ";
        const std::vector<std::string> champs = Champs(ligne);
        if (champs.size() != 9) {
            erreur = ici + "attendu « nom,x_m,y_m,z_m,frequence_hz,volume,distance_min_m,distance_max_m,rythme_hz »";
            return false;
        }
        if (champs[0] == "nom") continue;   // l'en-tête
        Source s;
        s.nom = champs[0];
        if (!EstUnIdentifiant(s.nom)) {
            erreur = ici + "le nom « " + s.nom + " » doit être fait de lettres minuscules, de chiffres et de _";
            return false;
        }
        double *nombres[8] = {&s.x, &s.y, &s.z, &s.frequence, &s.volume, &s.distanceMin, &s.distanceMax, &s.rythme};
        const char *noms[8] = {"x_m", "y_m", "z_m", "frequence_hz", "volume", "distance_min_m", "distance_max_m",
                               "rythme_hz"};
        for (int i = 0; i < 8; ++i) {
            if (!LireNombreFini(champs[size_t(1 + i)], *nombres[i])) {
                erreur = ici + noms[i] + " : « " + champs[size_t(1 + i)] + " » n'est pas un nombre";
                return false;
            }
        }
        if (s.x < 0.0 || s.x > cotes.largeur || s.y < 0.0 || s.y > cotes.hauteur || s.z > 0.0 ||
            s.z < -cotes.longueur) {
            erreur = ici + "« " + s.nom + " » est hors de la pièce";
            return false;
        }
        if (s.frequence < kFrequenceMin || s.frequence > kFrequenceMax) {
            erreur = ici + "frequence_hz doit être entre 100 et 8000";
            return false;
        }
        if (!(s.volume > 0.0) || s.volume > 1.0) {
            erreur = ici + "volume doit être dans ]0, 1]";
            return false;
        }
        if (!(s.distanceMin > 0.0) || !(s.distanceMax > s.distanceMin)) {
            erreur = ici + "distance_min_m doit être positive et distance_max_m plus grande";
            return false;
        }
        if (s.rythme < 0.0 || s.rythme > kRythmeMax) {
            erreur = ici + "rythme_hz doit être entre 0 et 10";
            return false;
        }
        for (const Source &autre : sources) {
            if (autre.nom == s.nom) {
                erreur = ici + "« " + s.nom + " » est donné deux fois";
                return false;
            }
        }
        sources.push_back(s);
    }
    erreur.clear();
    return true;
}

bool LireSons(const std::string &chemin, const Cotes &cotes, std::vector<Source> &sources, bool &trouve,
              std::string &erreur) {
    sources.clear();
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
    if (!ParserSons(contenu, cotes, sources, erreur)) {
        erreur = chemin + " " + erreur;
        return false;
    }
    return true;
}

double Azimut(const Vec3 &auditeur, double lacetDeg, const Vec3 &source) {
    const double dx = source.x - auditeur.x;
    const double dz = source.z - auditeur.z;
    const double c = std::cos(Radians(lacetDeg));
    const double s = std::sin(Radians(lacetDeg));
    const double devant = dx * (-s) + dz * (-c);
    const double droite = dx * c + dz * (-s);
    if (std::fabs(devant) < 1e-12 && std::fabs(droite) < 1e-12) return 0.0;
    return Degres(std::atan2(droite, devant));
}

double GainDistance(double distance, double distanceMin, double distanceMax) {
    if (distance > distanceMax) return 0.0;
    return distance <= distanceMin ? 1.0 : distanceMin / distance;
}

double Panoramique(double azimutDeg) { return std::max(-1.0, std::min(1.0, azimutDeg / 90.0)); }

Niveaux NiveauxAttendus(const Vec3 &auditeur, double lacetDeg, const Source &source) {
    const Vec3 position{source.x, source.y, source.z};
    const Vec3 ecart = position - auditeur;
    const double distance = Longueur(ecart);
    const double g = GainDistance(distance, source.distanceMin, source.distanceMax);
    const double t = (Panoramique(Azimut(auditeur, lacetDeg, position)) + 1.0) * kPi / 4.0;
    return {g * std::cos(t), g * std::sin(t)};
}

double NiveauGlobal(const Niveaux &n) { return std::sqrt(n.gauche * n.gauche + n.droite * n.droite); }

Vec3 DansLeRepereDeLaTete(const Vec3 &position, const Vec3 &avant, const Vec3 &haut, const Vec3 &source) {
    const Vec3 droite{avant.y * haut.z - avant.z * haut.y, avant.z * haut.x - avant.x * haut.z,
                      avant.x * haut.y - avant.y * haut.x};
    const Vec3 d = source - position;
    return {Produit(d, droite), Produit(d, haut), -Produit(d, avant)};
}

}  // namespace vr51
