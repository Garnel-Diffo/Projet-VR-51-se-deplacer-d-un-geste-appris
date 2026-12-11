// test_deplacement.cpp - le déplacement continu aux touches (src/interaction/deplacement).
//
// La pièce de test fait 4 m sur 5 m sur 2,5 m : des NOMBRES DE TEST, pas la vraie pièce (ses cotes
// sont dans donnees/piece/cotes.csv). La vitesse, le pas de rotation et la marge sont les valeurs de
// départ du module.
#include "interaction/deplacement/deplacement.hpp"

#include <cmath>
#include <cstdio>

using vr51::Corps;
using vr51::Vec3;

namespace {

int echecs = 0;
int controles = 0;

void Verifie(bool condition, const char *nom) {
    ++controles;
    if (condition) {
        std::printf("ok : %s\n", nom);
    } else {
        ++echecs;
        std::printf("ECHEC : %s\n", nom);
    }
}

bool Proche(double a, double b, double tolerance = 1e-9) { return std::fabs(a - b) <= tolerance; }

// Avance pendant `secondes`, par trames de 1/72 s comme le simulateur.
Corps Marcher(Corps c, const Vec3 &tete, const Vec3 &regardStage, double avance, double secondes,
              const vr51::Cotes &cotes, const vr51::ReglagesDeplacement &r) {
    const int trames = int(std::lround(secondes * 72.0));
    for (int i = 0; i < trames; ++i) {
        c = vr51::Avancer(c, tete, vr51::DirectionVersLaPiece(c, regardStage), avance, 1.0 / 72.0, cotes, r);
    }
    return c;
}

}  // namespace

int main() {
    vr51::Cotes cotes;
    cotes.longueur = 5.0;
    cotes.largeur = 4.0;
    cotes.hauteur = 2.5;
    const vr51::ReglagesDeplacement r;
    const Vec3 teteAuCentre = {0.0, 1.6, 0.0};
    const Vec3 devant = {0.0, 0.0, -1.0};

    // Au départ : la tête au milieu de la pièce, qui regarde vers le mur avant (-z).
    const Corps depart = vr51::PoserLaTete(teteAuCentre, 2.0, -2.5, 0.0);
    const Vec3 t0 = vr51::VersLaPiece(depart, teteAuCentre);
    Verifie(Proche(t0.x, 2.0) && Proche(t0.z, -2.5) && Proche(t0.y, 1.6), "PoserLaTete met la tête au point demandé");

    // Une seconde de flèche haut : 1,4 m vers l'avant, rien sur le côté.
    Corps c = Marcher(depart, teteAuCentre, devant, 1.0, 1.0, cotes, r);
    Vec3 t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.z, -2.5 - 1.4, 1e-9) && Proche(t.x, 2.0), "1 s vers l'avant : 1,4 m vers -z");

    // Reculer ramène au point de départ.
    c = Marcher(c, teteAuCentre, devant, -1.0, 1.0, cotes, r);
    t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.z, -2.5, 1e-9) && Proche(t.x, 2.0, 1e-9), "1 s en arrière : retour au départ");

    // Regarder ses pieds en avançant : on avance au sol, on ne plonge pas.
    const Vec3 versLeBas = {0.0, -0.9, -0.1};
    c = vr51::Avancer(depart, teteAuCentre, vr51::DirectionVersLaPiece(depart, versLeBas), 1.0, 0.5, cotes, r);
    t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.y, 1.6) && Proche(t.z, -2.5 - 0.7, 1e-9), "le regard vers le bas avance au sol, à la même vitesse");

    // Le corps tourné de 90 degrés (vers la gauche) : la flèche haut mène vers -x.
    const Corps tourne = vr51::PoserLaTete(teteAuCentre, 2.0, -2.5, 90.0);
    c = vr51::Avancer(tourne, teteAuCentre, vr51::DirectionVersLaPiece(tourne, devant), 1.0, 1.0, cotes, r);
    t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.x, 2.0 - 1.4, 1e-9) && Proche(t.z, -2.5, 1e-9), "lacet +90 : l'avant est -x (la gauche)");

    // Le mur : en marchant 10 s vers l'avant, la tête s'arrête à la marge du mur avant.
    c = Marcher(depart, teteAuCentre, devant, 1.0, 10.0, cotes, r);
    t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.z, -cotes.longueur + r.marge, 1e-9), "la tête s'arrête à 20 cm du mur avant");
    // ... et elle peut repartir en arrière.
    Corps retour = vr51::Avancer(c, teteAuCentre, vr51::DirectionVersLaPiece(c, devant), -1.0, 0.5, cotes, r);
    Verifie(vr51::VersLaPiece(retour, teteAuCentre).z > t.z + 0.69, "on repart du mur en reculant");

    // En biais contre un mur : on glisse le long du mur au lieu de s'y coller.
    const Corps biais = vr51::PoserLaTete(teteAuCentre, 0.5, -2.5, 45.0);   // regarde vers -x et -z
    c = Marcher(biais, teteAuCentre, devant, 1.0, 1.0, cotes, r);
    t = vr51::VersLaPiece(c, teteAuCentre);
    Verifie(Proche(t.x, r.marge, 1e-9) && t.z < -2.5 - 0.9, "contre le mur gauche, on glisse le long du mur");

    // Une tête déjà hors de la zone (le simulateur la fait marcher dans le STAGE) n'est pas
    // ramenée d'un coup, et un pas vers l'extérieur ne l'éloigne pas davantage.
    const Vec3 teteDecalee = {0.0, 1.6, -3.0};   // trois mètres devant le centre du STAGE
    const Corps dehors = vr51::PoserLaTete(teteDecalee, 2.0, -4.9, 0.0);   // à 10 cm du mur avant
    c = vr51::Avancer(dehors, teteDecalee, vr51::DirectionVersLaPiece(dehors, devant), 1.0, 0.5, cotes, r);
    Verifie(Proche(vr51::VersLaPiece(c, teteDecalee).z, -4.9, 1e-9), "tête déjà dehors : pas de saut, pas plus loin");

    // Tourner : la tête reste au même point de la pièce, seule la vue tourne de 30 degrés.
    const Vec3 teteAilleurs = {0.4, 1.6, -0.3};   // la tête n'est pas au centre du STAGE
    const Corps avant = vr51::PoserLaTete(teteAilleurs, 1.0, -1.0, 0.0);
    const Corps apres = vr51::Tourner(avant, teteAilleurs, +1, r);
    const Vec3 ta = vr51::VersLaPiece(avant, teteAilleurs);
    const Vec3 tb = vr51::VersLaPiece(apres, teteAilleurs);
    Verifie(Proche(ta.x, tb.x) && Proche(ta.z, tb.z), "tourner ne déplace pas la tête");
    Verifie(Proche(apres.lacetDeg, 30.0), "flèche gauche : +30 degrés");
    Verifie(Proche(vr51::Tourner(avant, teteAilleurs, -1, r).lacetDeg, -30.0), "flèche droite : -30 degrés");
    const Vec3 regard = vr51::DirectionVersLaPiece(apres, devant);
    Verifie(Proche(regard.x, -0.5, 1e-12) && regard.z < 0.0, "après +30 degrés, le regard part vers la gauche");

    // Douze pas dans le même sens : un tour complet, le corps revient exactement où il était.
    Corps tour = avant;
    for (int i = 0; i < 12; ++i) tour = vr51::Tourner(tour, teteAilleurs, +1, r);
    Verifie(Proche(tour.x, avant.x, 1e-9) && Proche(tour.z, avant.z, 1e-9) && Proche(tour.lacetDeg, avant.lacetDeg, 1e-9),
            "douze pas de 30 degrés font un tour complet");
    // Six pas : un demi-tour.
    Corps demi = avant;
    for (int i = 0; i < 6; ++i) demi = vr51::Tourner(demi, teteAilleurs, -1, r);
    Verifie(Proche(std::fabs(demi.lacetDeg), 180.0, 1e-9), "six pas : un demi-tour");

    Verifie(Proche(vr51::Avancer(depart, teteAuCentre, devant, 0.0, 1.0, cotes, r).z, depart.z), "sans flèche, rien ne bouge");
    Verifie(Proche(vr51::Tourner(depart, teteAuCentre, 0, r).lacetDeg, depart.lacetDeg), "sens 0 : rien ne tourne");

    std::printf("%d controles, %d echec(s)\n", controles, echecs);
    return echecs == 0 ? 0 : 1;
}
