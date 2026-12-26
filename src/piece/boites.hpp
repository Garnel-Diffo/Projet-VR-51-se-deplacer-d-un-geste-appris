// boites.hpp - la géométrie d'une boîte alignée sur les axes, sans le moteur (décision D13).
//
// `salle` fusionne les boîtes fixes de la salle (murs, joints du carrelage, éléments muraux, mètre
// virtuel) en un maillage par teinte, bâti une fois au chargement. Cette géométrie est écrite ici,
// sans le moteur, pour être testée (tests/cpp/test_boites.cpp) : normales sortantes, triangles
// vus de l'extérieur dans le sens des aiguilles d'une montre (celui du moteur), aire de la boîte.
#pragma once

#include <cstdint>
#include <vector>

namespace vr51 {

// Un sommet : position, normale de la face, tangente (le premier axe de la face), coordonnées de texture.
struct SommetDeBoite {
    float x, y, z;
    float nx, ny, nz;
    float tx, ty, tz;
    float u, v;
};

// Ajoute une boîte de centre (cx, cy, cz) et de taille (tx, ty, tz) à un maillage : 24 sommets (quatre par
// face, pour que chaque face ait sa normale) et 36 indices (12 triangles). Le cube du moteur est de côté 1,
// centré à l'origine : la boîte a la même géométrie, mise à l'échelle puis posée.
//
// Le sens des triangles : le moteur (DirectX 11) tient pour face avant celle dont les sommets tournent dans
// le sens des aiguilles d'une montre vue de l'extérieur (repère x à droite, y en haut, z vers soi). Ce n'est
// pas écrit dans les en-têtes du kit : mesuré le 26 décembre. Dans l'autre sens (notre première version,
// triangles dans le sens inverse), le moteur ne dessinait que l'intérieur des boîtes : plafond blanc, sol
// sombre (MESURES.md, D13).
inline void AjouterUneBoite(std::vector<SommetDeBoite> &sommets, std::vector<std::uint32_t> &indices, double cx, double cy,
                            double cz, double tx, double ty, double tz) {
    // Pour chaque face : la normale sortante n, puis deux axes u et v tels que u x v = n.
    static const float faces[6][9] = {{1, 0, 0, 0, 1, 0, 0, 0, 1},  {-1, 0, 0, 0, 0, 1, 0, 1, 0},
                                      {0, 1, 0, 0, 0, 1, 1, 0, 0},  {0, -1, 0, 1, 0, 0, 0, 0, 1},
                                      {0, 0, 1, 1, 0, 0, 0, 1, 0},  {0, 0, -1, 0, 1, 0, 1, 0, 0}};
    static const float coins[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
    const float taille[3] = {float(tx), float(ty), float(tz)};
    const float centre[3] = {float(cx), float(cy), float(cz)};
    for (const auto &f : faces) {
        const std::uint32_t base = std::uint32_t(sommets.size());
        for (const auto &coin : coins) {
            float p[3];
            for (int a = 0; a < 3; ++a) {
                p[a] = centre[a] + taille[a] * (0.5f * f[a] + coin[0] * f[3 + a] + coin[1] * f[6 + a]);
            }
            sommets.push_back({p[0], p[1], p[2], f[0], f[1], f[2], f[3], f[4], f[5], coin[0] + 0.5f, coin[1] + 0.5f});
        }
        static const std::uint32_t modele[6] = {0, 2, 1, 0, 3, 2};
        for (std::uint32_t m : modele) indices.push_back(base + m);
    }
}

}  // namespace vr51
