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
    bool Ouvrir(bool sortieNulle, std::string &erreur);
    // Une voix en boucle par source. Rend false et un message si le moteur en refuse une.
    bool Demarrer(const std::vector<Source> &sources, std::string &erreur);
    // La tête : sa position dans la pièce, la direction de son regard, le haut de sa tête.
    void PlacerAuditeur(const Vec3 &position, const Vec3 &avant, const Vec3 &haut);
    // Hors ligne : remet les voix au début, rend un tour de la boucle la plus longue après un court
    // échauffement, et donne le niveau de chaque oreille (racine de la moyenne des carrés). `fenetres`, si
    // donné, reçoit le niveau global de chaque fenêtre de 50 ms : une source qui pulse y fait des creux.
    bool Mesurer(double &gauche, double &droite, std::vector<double> *fenetres = nullptr);
    void Fermer();

    bool EstOuvert() const { return ouvert_; }
    const char *NomDuPilote() const;
    int FrequenceEchantillonnage() const;

private:
    bool ouvert_ = false;
    std::vector<nkentseu::audio::AudioHandle> voix_;
    std::vector<nkentseu::audio::AudioSample> echantillons_;
};

}  // namespace vr51
