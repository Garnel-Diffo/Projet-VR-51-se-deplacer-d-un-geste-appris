// deplacement.hpp - le déplacement continu aux touches (mode C de l'étude, décisions D2 et D5).
//
// Rien ici ne dépend du kit du moteur : ce module se teste seul (tests/cpp/test_deplacement.cpp).
//
// Le principe. Le simulateur (ou un casque) donne la tête dans l'espace STAGE, dont l'origine est au
// sol. L'application pose cet espace dans la pièce : c'est le CORPS, une position au sol et un lacet.
//     point de la pièce = position du corps + (point du STAGE tourné du lacet du corps)
// Se déplacer, c'est déplacer le corps ; la tête suit, puisqu'elle est posée sur lui. Le simulateur,
// lui, continue de faire bouger la tête DANS le STAGE (souris, ZQSD) : c'est l'équivalent du corps
// réel qui bouge dans la zone de jeu, et ce module n'y touche pas.
//
// Les commandes, lues par l'application dans l'action « deplacer » de NKXR (les flèches du clavier
// dans le simulateur, le stick gauche d'une manette) :
//   - haut / bas : avancer / reculer en continu, dans la direction où regarde la tête, au sol ;
//   - gauche / droite : tourner d'un PAS de 30 degrés, autour de la tête (décision D5).
// Le déplacement ne fait jamais sortir la tête de la pièce : elle s'arrête à une marge des murs.
#pragma once

#include "interaction/geometrie.hpp"
#include "piece/cotes.hpp"

namespace vr51 {

// Où l'espace STAGE est posé dans la pièce.
struct Corps {
    double x = 0.0;
    double z = 0.0;
    double lacetDeg = 0.0;
};

// Valeurs de départ, à régler à l'essai comme celles des gestes (docs/gestes.md).
struct ReglagesDeplacement {
    double vitesse = 1.4;          // m/s, la marche courante d'un adulte
    double pasRotationDeg = 30.0;  // le même angle que les gestes tourner_gauche et tourner_droite
    double marge = 0.20;           // m entre la tête et un mur
};

// Un point, puis une direction, du STAGE vers la pièce.
Vec3 VersLaPiece(const Corps &corps, const Vec3 &pointStage);
Vec3 DirectionVersLaPiece(const Corps &corps, const Vec3 &directionStage);

// Avance pendant dt secondes. `avance` est l'axe vertical des flèches, dans [-1, 1] (1 = avancer,
// -1 = reculer). `regardPiece` est la direction du regard dans la pièce : on avance selon sa
// projection au sol (regarder ses pieds ne fait pas plonger). `teteStage` est la position de la tête
// dans le STAGE. Le corps rendu garde la tête dans la pièce, à la marge près, sans jamais la ramener
// de force si elle était déjà dehors (elle peut toujours revenir vers l'intérieur).
Corps Avancer(const Corps &corps, const Vec3 &teteStage, const Vec3 &regardPiece, double avance,
              double dt, const Cotes &cotes, const ReglagesDeplacement &reglages);

// Tourne d'un pas, `sens` = +1 vers la gauche, -1 vers la droite, autour de la tête : la tête reste
// au même point de la pièce, seule la vue tourne.
Corps Tourner(const Corps &corps, const Vec3 &teteStage, int sens, const ReglagesDeplacement &reglages);

// Le corps qui met la tête (vue dans le STAGE en `teteStage`) au point (x, z) de la pièce, le corps
// tourné du lacet donné. Sert à poser la personne au départ.
Corps PoserLaTete(const Vec3 &teteStage, double x, double z, double lacetDeg);

}  // namespace vr51
