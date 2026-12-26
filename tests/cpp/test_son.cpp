// test_son.cpp - le fichier sons.csv et le modèle de ce qu'on doit entendre (azimut, distance, niveaux).
//
// La pièce de test est une pièce qui n'existe pas (4 m sur 5 m sur 2,5 m). Le modèle est comparé au moteur
// audio du kit par le programme salle (mode `son`), pas ici : ce test n'a pas besoin du kit.
#include "interface/son.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace vr51;

namespace {

int echecs = 0;

void Verifie(bool condition, const char *nom) {
    if (condition) {
        std::printf("ok : %s\n", nom);
    } else {
        ++echecs;
        std::printf("ECHEC : %s\n", nom);
    }
}

bool Proche(double a, double b, double tolerance = 1e-9) { return std::fabs(a - b) <= tolerance; }

Cotes Piece() {
    Cotes c;
    c.largeur = 4.0;
    c.longueur = 5.0;
    c.hauteur = 2.5;
    return c;
}

bool Refuse(const std::string &texte, const char *fragment) {
    std::vector<Source> s;
    std::string erreur;
    const bool lu = ParserSons(texte, Piece(), s, erreur);
    if (lu || erreur.find(fragment) == std::string::npos) {
        std::printf("   (erreur reçue : « %s »)\n", erreur.c_str());
        return false;
    }
    return true;
}

Source Balise() {
    Source s;
    s.nom = "balise";
    s.x = 2.0;
    s.y = 1.0;
    s.z = -3.0;
    s.frequence = 440.0;
    s.volume = 0.8;
    s.distanceMin = 1.0;
    s.distanceMax = 20.0;
    return s;
}

}  // namespace

int main() {
    // --- Le fichier ------------------------------------------------------------------------
    const std::string bon =
        "nom,x_m,y_m,z_m,frequence_hz,volume,distance_min_m,distance_max_m,rythme_hz\n"
        "# source de test\n"
        "balise,2.0,1.0,-3.0,440,0.8,1.0,20.0,2\n";
    std::vector<Source> liste;
    std::string erreur;
    Verifie(ParserSons(bon, Piece(), liste, erreur) && liste.size() == 1 && liste[0].nom == "balise" &&
                Proche(liste[0].z, -3.0) && Proche(liste[0].rythme, 2.0),
            "un fichier correct est lu");
    Verifie(Refuse("b,2,1,-3,440,0.8,1,20\n", "attendu"), "une ligne trop courte est refusée");
    Verifie(Refuse("b,2,1,-3,quatre,0.8,1,20,2\n", "frequence_hz"), "un nombre illisible est refusé, et nommé");
    Verifie(Refuse("b,4.5,1,-3,440,0.8,1,20,2\n", "hors de la pièce"), "une source hors de la pièce est refusée");
    Verifie(Refuse("b,2,1,3,440,0.8,1,20,2\n", "hors de la pièce"), "une source derrière le mur d'entrée est refusée");
    Verifie(Refuse("b,2,3,-3,440,0.8,1,20,2\n", "hors de la pièce"), "une source au-dessus du plafond est refusée");
    Verifie(Refuse("b,2,1,-3,20,0.8,1,20,2\n", "frequence_hz"), "une fréquence trop grave est refusée");
    Verifie(Refuse("b,2,1,-3,440,0,1,20,2\n", "volume"), "un volume nul est refusé");
    Verifie(Refuse("b,2,1,-3,440,1.5,1,20,2\n", "volume"), "un volume au-dessus de 1 est refusé");
    Verifie(Refuse("b,2,1,-3,440,0.8,5,5,2\n", "distance_max_m"), "une distance max qui n'est pas plus grande est refusée");
    Verifie(Refuse("b,2,1,-3,440,0.8,0,20,2\n", "distance_min_m"), "une distance min nulle est refusée");
    Verifie(Refuse("b,2,1,-3,440,0.8,1,20,50\n", "rythme_hz"), "un rythme trop rapide est refusé");
    Verifie(Refuse("Ma balise,2,1,-3,440,0.8,1,20,2\n", "lettres minuscules"), "un nom avec un espace est refusé");
    Verifie(Refuse("b,2,1,-3,440,0.8,1,20,2\nb,2,1,-2,440,0.8,1,20,2\n", "deux fois"), "un nom en double est refusé");
    Verifie(Refuse("b,2,1,-3,440,0.8,1,20,2\nc,2,1,-3,440,0.8,1,20,x\n", "ligne 2"), "l'erreur cite la ligne");
    Verifie(ParserSons("", Piece(), liste, erreur) && liste.empty(), "un fichier vide donne zéro source");

    // --- L'azimut --------------------------------------------------------------------------
    const Vec3 origine{2.0, 1.6, -1.0};
    Verifie(Proche(Azimut(origine, 0.0, {2.0, 1.0, -4.0}), 0.0), "une source droit devant est à 0 degré");
    Verifie(Proche(Azimut(origine, 0.0, {4.0, 1.0, -1.0}), 90.0), "une source à droite (x plus grand) est à +90");
    Verifie(Proche(Azimut(origine, 0.0, {0.0, 1.0, -1.0}), -90.0), "une source à gauche est à -90");
    Verifie(Proche(std::fabs(Azimut(origine, 0.0, {2.0, 1.0, 1.0})), 180.0), "une source derrière est à 180");
    Verifie(Proche(Azimut(origine, 0.0, {3.0, 1.0, -2.0}), 45.0), "la diagonale avant droite est à +45");
    // Le lacet +90 regarde vers -x (voir geometrie.hpp) : une source vers -x est alors devant.
    Verifie(Proche(Azimut(origine, 90.0, {0.0, 1.0, -1.0}), 0.0), "avec le lacet +90, une source vers -x est devant");
    Verifie(Proche(Azimut(origine, 90.0, {2.0, 1.0, -3.0}), 90.0),
            "avec le lacet +90, une source vers -z est à droite (on regarde -x, la droite est -z)");
    Verifie(Proche(Azimut(origine, -90.0, {4.0, 1.0, -1.0}), 0.0), "avec le lacet -90, une source vers +x est devant");
    Verifie(Proche(Azimut(origine, 0.0, {2.0, 5.0, -4.0}), 0.0), "la hauteur de la source ne change pas l'azimut");
    Verifie(Proche(Azimut(origine, 0.0, origine), 0.0), "une source sur l'auditeur : azimut 0, pas de division par zéro");
    Verifie(Proche(Azimut(origine, 360.0, {4.0, 1.0, -1.0}), Azimut(origine, 0.0, {4.0, 1.0, -1.0}), 1e-9),
            "un tour complet de lacet ne change rien");

    // --- La distance -----------------------------------------------------------------------
    Verifie(Proche(GainDistance(0.5, 1.0, 20.0), 1.0) && Proche(GainDistance(1.0, 1.0, 20.0), 1.0),
            "en deçà de la distance minimale, le gain est 1");
    Verifie(Proche(GainDistance(2.0, 1.0, 20.0), 0.5) && Proche(GainDistance(4.0, 1.0, 20.0), 0.25),
            "chaque doublement de la distance divise le gain par deux");
    Verifie(Proche(GainDistance(2.0, 2.0, 20.0), 1.0) && Proche(GainDistance(6.0, 2.0, 20.0), 1.0 / 3.0),
            "la distance minimale décale le début de la décroissance");
    Verifie(Proche(GainDistance(20.0, 1.0, 20.0), 0.05) && Proche(GainDistance(20.001, 1.0, 20.0), 0.0),
            "au-delà de la distance maximale, silence");

    // --- Le panoramique et les niveaux -----------------------------------------------------
    Verifie(Proche(Panoramique(0.0), 0.0) && Proche(Panoramique(45.0), 0.5) && Proche(Panoramique(90.0), 1.0) &&
                Proche(Panoramique(-45.0), -0.5),
            "le panoramique est l'azimut sur 90 degrés");
    Verifie(Proche(Panoramique(150.0), 1.0) && Proche(Panoramique(-180.0), -1.0),
            "au-delà de 90 degrés, le panoramique est borné (le modèle ne distingue pas devant et derrière)");
    const Source s = Balise();
    const Niveaux devant = NiveauxAttendus({2.0, 1.0, -1.0}, 0.0, s);   // la source est à 2 m devant
    Verifie(Proche(devant.gauche, devant.droite) && Proche(NiveauGlobal(devant), 0.5),
            "à 2 m droit devant : autant à gauche qu'à droite, niveau 1/2");
    const Niveaux droite = NiveauxAttendus({0.0, 1.0, -3.0}, 0.0, s);   // la source est à 2 m à droite
    Verifie(Proche(droite.gauche, 0.0) && Proche(droite.droite, 0.5), "source à 2 m à droite : tout à droite");
    const Niveaux gauche = NiveauxAttendus({4.0, 1.0, -3.0}, 0.0, s);   // la source est à 2 m à gauche
    Verifie(Proche(gauche.droite, 0.0) && Proche(gauche.gauche, 0.5), "source à 2 m à gauche : tout à gauche");
    bool puissance = true;
    for (double a = -180.0; a <= 180.0; a += 15.0) {
        const double r = Radians(a);
        const Vec3 auditeur{s.x - 3.0 * std::sin(r), s.y, s.z + 3.0 * std::cos(r)};
        // La source est à 3 m, à l'azimut a quand le lacet est 0 : on place l'auditeur en conséquence.
        const Niveaux n = NiveauxAttendus(auditeur, 0.0, s);
        puissance = puissance && Proche(NiveauGlobal(n), 1.0 / 3.0, 1e-9);
    }
    Verifie(puissance, "à 3 m, le niveau global est 1/3 sous tous les azimuts (panoramique à puissance constante)");
    const Niveaux a45 = NiveauxAttendus({s.x - 2.0 * std::sin(Radians(45.0)), 1.0, s.z + 2.0 * std::cos(Radians(45.0))},
                                        0.0, s);
    const Niveaux m45 = NiveauxAttendus({s.x + 2.0 * std::sin(Radians(45.0)), 1.0, s.z + 2.0 * std::cos(Radians(45.0))},
                                        0.0, s);
    Verifie(a45.droite > a45.gauche && Proche(a45.droite, m45.gauche) && Proche(a45.gauche, m45.droite),
            "deux sources symétriques ont les niveaux gauche et droite échangés");
    const Niveaux loin = NiveauxAttendus({2.0, 1.0, -0.0}, 0.0, s);   // 3 m
    const Niveaux pres = NiveauxAttendus({2.0, 1.0, -2.0}, 0.0, s);   // 1 m
    Verifie(NiveauGlobal(pres) > NiveauGlobal(loin) && Proche(NiveauGlobal(pres) / NiveauGlobal(loin), 3.0, 1e-9),
            "s'approcher de 3 m à 1 m triple le niveau");
    const Niveaux dehors = NiveauxAttendus({2.0, 1.0, 30.0}, 0.0, s);
    Verifie(Proche(NiveauGlobal(dehors), 0.0), "au-delà de la distance maximale, rien à entendre");

    // --- Les vraies sources du dépôt (positions estimées) : elles se chargent et s'entendent depuis l'entrée ---
    // La tête part, par défaut, au milieu de la largeur et à min(0,6 m ; longueur / 4) du mur arrière, les yeux
    // à 1,6 m (salle.cpp, PoseDeDepart) : la source doit être plus près que sa distance maximale, sinon
    // personne n'entend rien en entrant.
    for (const char *piece : {"donnees/maquette", "donnees/releve_photos"}) {
        const std::string dossier = std::string(piece) + "/";
        const std::string nom = piece;
        Cotes salle;
        std::vector<Source> sources;
        std::string e;
        bool trouve = false;
        const bool lues = LireCotes(dossier + "cotes.csv", salle, e) && LireSons(dossier + "sons.csv", salle, sources, trouve, e);
        if (!lues) std::printf("   %s\n", e.c_str());
        Verifie(lues && trouve && !sources.empty(), (nom + " : sons.csv se lit").c_str());
        const Vec3 tete = {salle.largeur / 2.0, 1.6, -std::min(0.6, salle.longueur / 4.0)};
        for (const Source &src : sources) {
            const Vec3 pos = {src.x, src.y, src.z};
            const double d = std::sqrt((pos.x - tete.x) * (pos.x - tete.x) + (pos.y - tete.y) * (pos.y - tete.y) +
                                       (pos.z - tete.z) * (pos.z - tete.z));
            if (d >= src.distanceMax) std::printf("   distance %.2f m, maximale %.2f m\n", d, src.distanceMax);
            Verifie(d < src.distanceMax, (nom + ", source « " + src.nom + " » : audible depuis l'entrée").c_str());
            const Niveaux n = NiveauxAttendus(tete, 0.0, src);
            Verifie(NiveauGlobal(n) > 0.0, (nom + ", source « " + src.nom + " » : niveau non nul depuis l'entrée").c_str());
        }
    }

    // --- Le repère de la tête (décision D15) ---------------------------------------------------------
    {
        const Vec3 zero{0.0, 0.0, 0.0}, moins_z{0.0, 0.0, -1.0}, plus_y{0.0, 1.0, 0.0};
        const auto egal = [](const Vec3 &a, const Vec3 &b) {
            return Proche(a.x, b.x, 1e-12) && Proche(a.y, b.y, 1e-12) && Proche(a.z, b.z, 1e-12);
        };
        Verifie(egal(DansLeRepereDeLaTete(zero, moins_z, plus_y, {2.0, 0.5, -5.0}), {2.0, 0.5, -5.0}),
                "tête droite à l'origine : la source garde ses coordonnées");
        Verifie(egal(DansLeRepereDeLaTete({1.0, 1.6, -2.0}, moins_z, plus_y, {3.0, 1.6, -7.0}), {2.0, 0.0, -5.0}),
                "tête droite ailleurs : la position de la tête est retranchée");
        // La tête tourne à droite de 90 degrés : elle regarde vers +x.
        const Vec3 vers_x{1.0, 0.0, 0.0};
        Verifie(egal(DansLeRepereDeLaTete(zero, vers_x, plus_y, {4.0, 0.0, 0.0}), {0.0, 0.0, -4.0}),
                "tête tournée à droite : ce qui est dans son regard est devant (-z)");
        Verifie(egal(DansLeRepereDeLaTete(zero, vers_x, plus_y, {0.0, 0.0, -3.0}), {-3.0, 0.0, 0.0}),
                "tête tournée à droite : ce qui était devant est maintenant à sa gauche");
        Verifie(egal(DansLeRepereDeLaTete(zero, vers_x, plus_y, {0.0, 0.0, 3.0}), {3.0, 0.0, 0.0}),
                "tête tournée à droite : ce qui était derrière est maintenant à sa droite");
        // La tête regarde vers le haut : son haut est +z.
        const Vec3 vers_y{0.0, 1.0, 0.0}, haut_z{0.0, 0.0, 1.0};
        Verifie(egal(DansLeRepereDeLaTete(zero, vers_y, haut_z, {0.0, 5.0, 0.0}), {0.0, 0.0, -5.0}),
                "tête qui regarde vers le haut : ce qui est au-dessus est devant");
        // Toute orientation garde la distance à la source.
        const double lacet = Radians(37.0);
        const Vec3 av{-std::sin(lacet), 0.0, -std::cos(lacet)};
        const Vec3 src{3.0, 1.0, -4.0}, pos{0.5, 1.6, -1.0};
        Verifie(Proche(Longueur(DansLeRepereDeLaTete(pos, av, plus_y, src)), Longueur(src - pos), 1e-12),
                "la distance à la source ne change pas");
        // Cohérent avec le modèle : l'azimut vu de la tête est celui de Azimut().
        const Vec3 v = DansLeRepereDeLaTete(pos, av, plus_y, src);
        Verifie(Proche(Degres(std::atan2(v.x, -v.z)), Azimut(pos, 37.0, src), 1e-9),
                "l'azimut vu de la tête est celui du modèle (0 devant, +90 à droite)");
    }

    std::printf("%s\n", echecs == 0 ? "TOUS LES TESTS PASSENT" : "DES TESTS ÉCHOUENT");
    return echecs == 0 ? 0 : 1;
}
