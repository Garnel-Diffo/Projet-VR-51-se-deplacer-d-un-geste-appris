// son_moteur.hpp - jouer les sons placés avec le moteur audio du kit.
//
// Chaque source de sons.csv est un ton (ou une suite d'impulsions) joué en boucle, positionnel : c'est
// le moteur audio qui règle son niveau et son panoramique d'après la position de la source et celle de
// l'auditeur, que le programme met à jour à chaque image avec la tête. Deux sorties : celle du système
// (jouer) ou aucune sortie (mesure hors ligne, `salle son`) où le mélange est rendu dans un tampon.
#pragma once

#include <string>
#include <vector>

#include "NKAudio/NkAudio.h"
#include "interaction/geometrie.hpp"
#include "interface/son.hpp"

namespace vr51 {

class SonPlace {
public:
    // Ouvre le moteur audio. `sortieNulle` : aucune sortie, le mélange se rend avec Mesurer.
    // `filtreDeTete` (HRTF, décision D15) : charge le jeu de filtres synthétique du moteur (modèle de tête
    // sphérique) et l'applique à chaque voix démarrée ensuite ; sans lui, le moteur ne fait que régler
    // le niveau de chaque oreille. Le moteur calcule l'azimut du filtre dans le repère du monde, sans tenir
    // compte de l'orientation de l'auditeur (NkAudioEngineCore.cpp, `atan2(dx, -dz)`) : tourner la tête ne
    // déplacerait pas le son. `FiltreDeTete::Tete` le corrige de notre côté : l'auditeur reste à l'origine,
    // tourné vers -z, et c'est chaque source qui est placée dans le repère de la tête.
    enum class FiltreDeTete { Aucun, Moteur, Tete };
    bool Ouvrir(bool sortieNulle, std::string &erreur, FiltreDeTete filtre = FiltreDeTete::Aucun);
    // Une voix en boucle par source. Rend false et un message si le moteur en refuse une.
    bool Demarrer(const std::vector<Source> &sources, std::string &erreur);
    // La tête : sa position dans la pièce, la direction de son regard, le haut de sa tête.
    void PlacerAuditeur(const Vec3 &position, const Vec3 &avant, const Vec3 &haut);
    // Hors ligne : remet les voix au début, rend un tour de la boucle la plus longue après un court
    // échauffement, et donne le niveau de chaque oreille (racine de la moyenne des carrés). `fenetres`, si
    // donné, reçoit le niveau global de chaque fenêtre de 50 ms : une source qui pulse y fait des creux.
    // `retard`, s'il est donné, reçoit le retard de l'oreille droite sur la gauche en échantillons (positif :
    // le son arrive d'abord à gauche), cherché par intercorrélation entre -96 et +96 échantillons (2 ms) ;
    // `correlation`, s'il est donné, reçoit la valeur du pic, entre -1 et 1 (0 si une oreille n'entend rien).
    bool Mesurer(double &gauche, double &droite, std::vector<double> *fenetres = nullptr, int *retard = nullptr,
                 double *correlation = nullptr);
    void Fermer();

    bool EstOuvert() const { return ouvert_; }
    FiltreDeTete Filtre() const { return filtre_; }
    const char *NomDuPilote() const;
    int FrequenceEchantillonnage() const;

private:
    bool ouvert_ = false;
    FiltreDeTete filtre_ = FiltreDeTete::Aucun;
    std::vector<Source> sources_;   // les positions de la pièce, pour les replacer dans le repère de la tête
    std::vector<nkentseu::audio::AudioHandle> voix_;
    std::vector<nkentseu::audio::AudioSample> echantillons_;
};

}  // namespace vr51
