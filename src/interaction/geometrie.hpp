// geometrie.hpp - les quelques outils de géométrie partagés par le déplacement et les objets.
//
// Rien ici ne dépend du kit du moteur, pour que la logique des modules se teste seule. Le repère est
// celui de la scène (et du simulateur NKXR) : x vers la droite, y vers le haut, z vers l'arrière,
// donc l'avant est -z ; l'unité est le mètre.
//
// Le LACET est une rotation autour de l'axe vertical, en degrés. Lacet 0 : on regarde vers -z.
// Lacet +90 : on regarde vers -x (un lacet positif tourne vers la GAUCHE, vu de dessus). C'est la
// convention du simulateur : avant = (-sin lacet, 0, -cos lacet).
#pragma once

#include <cmath>

namespace vr51 {

constexpr double kPi = 3.14159265358979323846;

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

inline Vec3 operator+(const Vec3 &a, const Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(const Vec3 &a, double k) { return {a.x * k, a.y * k, a.z * k}; }

inline double Produit(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double Longueur(const Vec3 &a) { return std::sqrt(Produit(a, a)); }

inline double Radians(double degres) { return degres * kPi / 180.0; }
inline double Degres(double radians) { return radians * 180.0 / kPi; }

// Ramène un angle en degrés dans ]-180, 180].
inline double AngleNormal(double degres) {
    double a = std::fmod(degres, 360.0);
    if (a <= -180.0) a += 360.0;
    if (a > 180.0) a -= 360.0;
    return a;
}

// Tourne un vecteur autour de l'axe vertical, du lacet donné (degrés).
inline Vec3 TournerLacet(const Vec3 &v, double lacetDeg) {
    const double c = std::cos(Radians(lacetDeg));
    const double s = std::sin(Radians(lacetDeg));
    return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}

// Le lacet (degrés) de la projection au sol d'une direction ; 0 si elle est verticale.
inline double LacetDe(const Vec3 &direction) {
    if (std::fabs(direction.x) < 1e-12 && std::fabs(direction.z) < 1e-12) return 0.0;
    return Degres(std::atan2(-direction.x, -direction.z));
}

}  // namespace vr51
