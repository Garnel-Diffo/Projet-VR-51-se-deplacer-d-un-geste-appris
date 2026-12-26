// son.hpp - un son placé dans la pièce : la lecture du fichier, et le modèle de ce qu'on doit entendre.
//
// Rien ici ne dépend du kit du moteur : ce module se teste seul (tests/cpp/test_son.cpp). La
// spatialisation est faite par le moteur audio du kit (son_moteur.hpp) ; le modèle ci-dessous est
// l'ATTENDU, écrit à part, contre lequel le programme compare ce que le moteur rend vraiment
// (mode `salle son`, résultats dans MESURES.md). Un écart entre les deux est un constat, pas un
// réglage : on dit lequel des deux a tort.
//
// Le fichier sons.csv, une ligne par source :
//   nom,x_m,y_m,z_m,frequence_hz,volume,distance_min_m,distance_max_m,rythme_hz
// `distance_min_m` : en deçà, le son n'augmente plus ; `distance_max_m` : au-delà, silence ; `rythme_hz` :
// nombre de pulsations par seconde (0 : son continu). Un son qui pulse se repère mieux qu'un son continu.
#pragma once

#include <string>
#include <vector>

#include "interaction/geometrie.hpp"
#include "piece/cotes.hpp"

namespace vr51 {

struct Source {
    std::string nom;
    double x = 0.0, y = 0.0, z = 0.0;   // dans la pièce
    double frequence = 0.0;             // Hz
    double volume = 0.0;                // de 0 (exclu) à 1
    double distanceMin = 0.0;           // m
    double distanceMax = 0.0;           // m
    double rythme = 0.0;                // pulsations par seconde, 0 = continu
};

constexpr double kFrequenceMin = 100.0;
constexpr double kFrequenceMax = 8000.0;
constexpr double kRythmeMax = 10.0;

// Lit sons.csv. Refuse, en citant la ligne : un champ illisible, une source hors de la pièce, une
// distance maximale qui n'est pas plus grande que la minimale, un nom en double.
bool ParserSons(const std::string &texte, const Cotes &cotes, std::vector<Source> &sources, std::string &erreur);

// Le fichier d'un dossier de pièce ; un fichier absent n'est pas une erreur (`trouve` vaut false).
bool LireSons(const std::string &chemin, const Cotes &cotes, std::vector<Source> &sources, bool &trouve,
              std::string &erreur);

// ---------------------------------------------------------------------------------------------
// Le modèle de ce qu'on doit entendre
// ---------------------------------------------------------------------------------------------

// L'angle, en degrés, entre le regard de l'auditeur (lacet `lacetDeg`, voir geometrie.hpp) et la
// source, vu de dessus : 0 devant, +90 à droite, -90 à gauche, 180 derrière. L'auditeur est en
// `auditeur`, la source en `source` ; la hauteur est ignorée.
double Azimut(const Vec3 &auditeur, double lacetDeg, const Vec3 &source);

// Le gain de la distance : 1 jusqu'à `distanceMin`, puis distanceMin / d (loi en 1/d), 0 au-delà de
// `distanceMax`.
double GainDistance(double distance, double distanceMin, double distanceMax);

// Le panoramique de -1 (tout à gauche) à +1 (tout à droite) : l'azimut divisé par 90 degrés, borné.
double Panoramique(double azimutDeg);

struct Niveaux {
    double gauche = 0.0;
    double droite = 0.0;
};

// Les niveaux gauche et droite à l'oreille : le gain de la distance partagé à puissance constante
// (gauche = g cos t, droite = g sin t, avec t = (pan + 1) pi / 4), donc gauche² + droite² = g².
Niveaux NiveauxAttendus(const Vec3 &auditeur, double lacetDeg, const Source &source);

// Le niveau global (racine de la somme des carrés) : celui qui ne dépend que de la distance.
double NiveauGlobal(const Niveaux &n);

// Où est la source vue de la tête (décision D15) : x vers la droite, y vers le haut, -z devant, qui est le
// repère que suppose le filtre de tête (HRTF) du moteur, lequel ignore l'orientation de l'auditeur. La tête
// est en `position`, son regard `avant` et le haut de sa tête `haut` (deux vecteurs unitaires, orthogonaux) ;
// la droite est avant x haut, comme dans le moteur. La distance à la source ne change pas.
Vec3 DansLeRepereDeLaTete(const Vec3 &position, const Vec3 &avant, const Vec3 &haut, const Vec3 &source);

}  // namespace vr51
