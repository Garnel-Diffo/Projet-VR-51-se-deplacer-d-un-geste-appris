// deplacement.cpp - voir deplacement.hpp.
#include "interaction/deplacement/deplacement.hpp"

#include <algorithm>
#include <cmath>

namespace vr51 {

namespace {

// Une coordonnée de la tête après un pas, bornée à [bas, haut] : un pas qui sort de la zone est
// arrêté au bord, mais une tête déjà dehors n'est pas tirée vers l'intérieur (pas de saut), et elle
// peut toujours y revenir.
double Borner(double avant, double pas, double bas, double haut) {
    const double apres = avant + pas;
    if (pas > 0.0 && apres > haut) return std::max(avant, haut);
    if (pas < 0.0 && apres < bas) return std::min(avant, bas);
    return apres;
}

}  // namespace

Vec3 VersLaPiece(const Corps &corps, const Vec3 &pointStage) {
    const Vec3 tourne = TournerLacet(pointStage, corps.lacetDeg);
    return {corps.x + tourne.x, tourne.y, corps.z + tourne.z};
}

Vec3 DirectionVersLaPiece(const Corps &corps, const Vec3 &directionStage) {
    return TournerLacet(directionStage, corps.lacetDeg);
}

Corps Avancer(const Corps &corps, const Vec3 &teteStage, const Vec3 &regardPiece, double avance,
              double dt, const Cotes &cotes, const ReglagesDeplacement &reglages) {
    const double a = std::max(-1.0, std::min(1.0, avance));
    if (a == 0.0 || dt <= 0.0) return corps;
    const double sol = std::sqrt(regardPiece.x * regardPiece.x + regardPiece.z * regardPiece.z);
    if (sol < 1e-6) return corps;   // regard vertical : aucune direction au sol
    const double distance = reglages.vitesse * a * dt;
    const double dx = regardPiece.x / sol * distance;
    const double dz = regardPiece.z / sol * distance;

    const Vec3 tete = VersLaPiece(corps, teteStage);
    const double m = reglages.marge;
    const double x = Borner(tete.x, dx, m, cotes.largeur - m);
    const double z = Borner(tete.z, dz, -cotes.longueur + m, -m);
    Corps suivant = corps;
    suivant.x += x - tete.x;
    suivant.z += z - tete.z;
    return suivant;
}

Corps Tourner(const Corps &corps, const Vec3 &teteStage, int sens, const ReglagesDeplacement &reglages) {
    if (sens == 0) return corps;
    const Vec3 tete = VersLaPiece(corps, teteStage);
    const double lacet = AngleNormal(corps.lacetDeg + (sens > 0 ? 1.0 : -1.0) * reglages.pasRotationDeg);
    return PoserLaTete(teteStage, tete.x, tete.z, lacet);
}

Corps PoserLaTete(const Vec3 &teteStage, double x, double z, double lacetDeg) {
    const Vec3 tourne = TournerLacet(teteStage, lacetDeg);
    Corps c;
    c.x = x - tourne.x;
    c.z = z - tourne.z;
    c.lacetDeg = AngleNormal(lacetDeg);
    return c;
}

}  // namespace vr51
