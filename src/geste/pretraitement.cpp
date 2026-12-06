// pretraitement.cpp - voir pretraitement.hpp. Meme algorithme que ml/pretraitement.py.

#include "geste/pretraitement.hpp"

#include <algorithm>
#include <cmath>

namespace vr51 {

namespace {

Pretraitement Echec(Statut statut, double duree_ms = 0.0, double longueur_m = 0.0) {
    Pretraitement r;
    r.statut = statut;
    r.duree_ms = duree_ms;
    r.longueur_m = longueur_m;
    return r;   // le vecteur reste a zero
}

struct Point {
    double x;
    double y;
    double z;
};

}   // namespace

const char *NomDuStatut(Statut statut) {
    switch (statut) {
        case Statut::Ok: return "ok";
        case Statut::TropPeuDePoints: return "trop_peu_de_points";
        case Statut::ValeurNonFinie: return "valeur_non_finie";
        case Statut::TempsNonCroissant: return "temps_non_croissant";
        case Statut::TropCourt: return "trop_court";
    }
    return "inconnu";
}

Pretraitement Pretraiter(const std::vector<Echantillon> &trace) {
    const std::size_t n = trace.size();
    if (n < kEchantillonsMin) return Echec(Statut::TropPeuDePoints);
    for (const Echantillon &e : trace) {
        if (!(std::isfinite(e.t_ms) && std::isfinite(e.x) && std::isfinite(e.y) &&
              std::isfinite(e.z))) {
            return Echec(Statut::ValeurNonFinie);
        }
    }
    for (std::size_t i = 1; i < n; ++i) {
        if (!(trace[i].t_ms > trace[i - 1].t_ms)) return Echec(Statut::TempsNonCroissant);
    }

    // Translation : le premier point devient l'origine.
    const double x0 = trace[0].x;
    const double y0 = trace[0].y;
    const double z0 = trace[0].z;
    std::vector<Point> pts(n);
    for (std::size_t i = 0; i < n; ++i) {
        pts[i] = Point{trace[i].x - x0, trace[i].y - y0, trace[i].z - z0};
    }

    // Abscisse curviligne cumulee.
    std::vector<double> cumul(n, 0.0);
    for (std::size_t i = 1; i < n; ++i) {
        const double dx = pts[i].x - pts[i - 1].x;
        const double dy = pts[i].y - pts[i - 1].y;
        const double dz = pts[i].z - pts[i - 1].z;
        cumul[i] = cumul[i - 1] + std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    const double longueur = cumul[n - 1];
    const double duree = trace[n - 1].t_ms - trace[0].t_ms;
    if (longueur < kLongueurMinM) return Echec(Statut::TropCourt, duree, longueur);

    // Reechantillonnage : kPointsParGeste points regulierement espaces le long du trace.
    const double pas = longueur / static_cast<double>(kPointsParGeste - 1);
    std::array<Point, kPointsParGeste> sortie{};
    std::size_t j = 0;
    for (std::size_t k = 0; k < kPointsParGeste; ++k) {
        if (k == kPointsParGeste - 1) {
            sortie[k] = pts[n - 1];   // le dernier point est exactement le dernier echantillon
            break;
        }
        const double s = static_cast<double>(k) * pas;
        while (j < n - 2 && cumul[j + 1] < s) ++j;
        const double segment = cumul[j + 1] - cumul[j];
        const double t = (segment <= 0.0) ? 0.0 : (s - cumul[j]) / segment;
        const Point &a = pts[j];
        const Point &b = pts[j + 1];
        sortie[k] = Point{a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z)};
    }

    // Mise a l'echelle : plus grand cote de la boite englobante.
    double cote = 0.0;
    {
        double mini[3] = {sortie[0].x, sortie[0].y, sortie[0].z};
        double maxi[3] = {sortie[0].x, sortie[0].y, sortie[0].z};
        for (const Point &p : sortie) {
            const double v[3] = {p.x, p.y, p.z};
            for (int d = 0; d < 3; ++d) {
                mini[d] = std::min(mini[d], v[d]);
                maxi[d] = std::max(maxi[d], v[d]);
            }
        }
        for (int d = 0; d < 3; ++d) cote = std::max(cote, maxi[d] - mini[d]);
    }
    if (!(cote > 0.0)) return Echec(Statut::TropCourt, duree, longueur);

    Pretraitement r;
    r.statut = Statut::Ok;
    r.duree_ms = duree;
    r.longueur_m = longueur;
    for (std::size_t k = 0; k < kPointsParGeste; ++k) {
        r.vecteur[3 * k + 0] = sortie[k].x / cote;
        r.vecteur[3 * k + 1] = sortie[k].y / cote;
        r.vecteur[3 * k + 2] = sortie[k].z / cote;
    }
    return r;
}

}   // namespace vr51
