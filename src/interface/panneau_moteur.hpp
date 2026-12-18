// panneau_moteur.hpp - dessiner les panneaux avec le moteur du kit.
//
// Le texte d'un panneau est UN maillage : un carré par rectangle de cellules allumées (panneau.hpp), posé
// un peu devant la planche. La planche est une boîte teintée, comme les murs. Le tout est dessiné par le
// moteur, avec les mêmes lumières que la pièce ; aucune texture. Voir la décision D10.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "interface/panneau.hpp"

namespace vr51 {

struct PanneauPret {
    Panneau panneau;
    Mise mise;
    nkentseu::renderer::NkMeshHandle texte;   // le maillage du texte, dans le repère du panneau
};

// Crée le maillage du texte de chaque panneau. Rend false et un message si le moteur refuse un maillage.
bool PreparerLesPanneaux(nkentseu::renderer::NkMeshSystem *meshes, const std::vector<Panneau> &panneaux,
                         std::vector<PanneauPret> &prets, std::string &erreur);

// Soumet la planche et le texte de chaque panneau à la scène en cours.
void DessinerLesPanneaux(nkentseu::renderer::NkRender3D *r3d, nkentseu::renderer::NkMeshSystem *meshes,
                         const std::vector<PanneauPret> &prets);

// Écrit dans le journal ce qu'il faut pour relire le texte dans une capture sans le connaître d'avance :
// la position et les axes du panneau, la taille de la cellule, les couleurs, et la grille des cellules
// allumées. Lu par outils/mesurer_panneau.py.
void DecrireLesPanneaux(std::FILE *journal, const std::vector<PanneauPret> &prets);

}  // namespace vr51
