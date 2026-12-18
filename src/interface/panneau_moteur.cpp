// panneau_moteur.cpp - voir panneau_moteur.hpp.
#include "interface/panneau_moteur.hpp"

#include <algorithm>
#include <cmath>

#include "NKMath/NkAngle.h"
#include "NKMath/NkMat.h"
#include "interaction/geometrie.hpp"

namespace vr51 {

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

NkVec3f Vers(double x, double y, double z) { return NkVec3f(float(x), float(y), float(z)); }

// Le repère du panneau vers la pièce : la face avant au point (x, y, z), tournée du lacet.
NkMat4f PoseDuPanneau(const Panneau &p) {
    return NkMat4f::Translate(Vers(p.x, p.y, p.z)) * NkMat4f::RotationY(math::NkAngle::FromDeg(float(p.lacetDeg)));
}

}  // namespace

bool PreparerLesPanneaux(NkMeshSystem *meshes, const std::vector<Panneau> &panneaux, std::vector<PanneauPret> &prets,
                         std::string &erreur) {
    prets.clear();
    for (const Panneau &p : panneaux) {
        PanneauPret pret;
        pret.panneau = p;
        if (!MettreEnPage(p, pret.mise, erreur)) {
            erreur = "panneau « " + p.nom + " » : " + erreur;
            return false;
        }
        const std::vector<Rect> carres = Carres(pret.mise);
        std::vector<NkVertex3D> sommets;
        std::vector<uint32> indices;
        sommets.reserve(carres.size() * 4);
        indices.reserve(carres.size() * 12);
        const float z = float(kReliefTexte);
        float xmin = 1e9f, ymin = 1e9f, xmax = -1e9f, ymax = -1e9f;
        for (const Rect &r : carres) {
            const uint32 base = uint32(sommets.size());
            const float xs[4] = {float(r.x0), float(r.x1), float(r.x1), float(r.x0)};
            const float ys[4] = {float(r.y0), float(r.y0), float(r.y1), float(r.y1)};
            for (int i = 0; i < 4; ++i) {
                NkVertex3D s;
                s.pos = NkVec3f(xs[i], ys[i], z);
                s.normal = NkVec3f(0.f, 0.f, 1.f);
                s.tangent = NkVec3f(1.f, 0.f, 0.f);
                s.uv = NkVec2f(0.f, 0.f);
                s.uv2 = NkVec2f(0.f, 0.f);
                s.color = 0xFFFFFFFFu;
                sommets.push_back(s);
                xmin = std::min(xmin, xs[i]);
                xmax = std::max(xmax, xs[i]);
                ymin = std::min(ymin, ys[i]);
                ymax = std::max(ymax, ys[i]);
            }
            // Deux triangles dans chaque sens : le texte se lit du bon côté quel que soit le sens de
            // face du moteur ; de l'autre côté, il est caché par la planche.
            const uint32 modele[12] = {0, 1, 2, 0, 2, 3, 0, 2, 1, 0, 3, 2};
            for (uint32 k : modele) indices.push_back(base + k);
        }
        NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), sommets.data(), uint32(sommets.size()),
                                           indices.data(), uint32(indices.size()));
        md.bounds = {{xmin, ymin, z}, {xmax, ymax, z}};
        md.debugName = NkString(p.nom.c_str());
        pret.texte = meshes->Create(md);
        if (!pret.texte.IsValid()) {
            erreur = "le moteur refuse le maillage du texte du panneau « " + p.nom + " »";
            return false;
        }
        prets.push_back(pret);
    }
    erreur.clear();
    return true;
}

void DessinerLesPanneaux(NkRender3D *r3d, NkMeshSystem *meshes, const std::vector<PanneauPret> &prets) {
    for (const PanneauPret &pret : prets) {
        const Panneau &p = pret.panneau;
        const Mise &m = pret.mise;
        const double rayon = 0.5 * std::sqrt(m.largeurPanneau * m.largeurPanneau + m.hauteurPanneau * m.hauteurPanneau) +
                             kEpaisseurPanneau;
        const NkVec3f boite[2] = {Vers(p.x - rayon, p.y - rayon, p.z - rayon), Vers(p.x + rayon, p.y + rayon, p.z + rayon)};

        // La planche : une boîte dont la face avant est dans le plan du panneau.
        NkDrawCall3D planche;
        planche.mesh = meshes->GetCube();
        planche.transform = PoseDuPanneau(p) * NkMat4f::Translate(NkVec3f(0.f, 0.f, float(-kEpaisseurPanneau / 2.0))) *
                            NkMat4f::Scale(NkVec3f(float(m.largeurPanneau), float(m.hauteurPanneau), float(kEpaisseurPanneau)));
        planche.aabb = {boite[0], boite[1]};
        planche.castShadow = false;
        planche.tint = NkVec3f(float(p.fond.rouge), float(p.fond.vert), float(p.fond.bleu));
        planche.metallic = 0.f;
        planche.roughness = 1.0f;
        r3d->Submit(planche);

        // Le texte : un seul maillage, dans le repère du panneau.
        NkDrawCall3D texte;
        texte.mesh = pret.texte;
        texte.transform = PoseDuPanneau(p);
        texte.aabb = {boite[0], boite[1]};
        texte.castShadow = false;
        texte.tint = NkVec3f(float(p.encre.rouge), float(p.encre.vert), float(p.encre.bleu));
        texte.metallic = 0.f;
        texte.roughness = 1.0f;
        r3d->Submit(texte);
    }
}

void DecrireLesPanneaux(std::FILE *journal, const std::vector<PanneauPret> &prets) {
    for (const PanneauPret &pret : prets) {
        const Panneau &p = pret.panneau;
        const Mise &m = pret.mise;
        const Vec3 droite = TournerLacet({1.0, 0.0, 0.0}, p.lacetDeg);
        const Vec3 normale = TournerLacet({0.0, 0.0, 1.0}, p.lacetDeg);
        std::fprintf(journal,
                     "[Salle] panneau %s : centre %.6f %.6f %.6f ; droite %.6f %.6f %.6f ; haut 0 1 0 ; normale %.6f %.6f %.6f ; "
                     "cellule %.6f ; origine %.6f %.6f ; colonnes %d ; rangees %d ; relief %.6f ; fond %.4f %.4f %.4f ; "
                     "encre %.4f %.4f %.4f\n",
                     p.nom.c_str(), p.x, p.y, p.z, droite.x, droite.y, droite.z, normale.x, normale.y, normale.z, m.cellule,
                     m.origineX, m.origineY, m.colonnes, m.rangees, kReliefTexte, p.fond.rouge, p.fond.vert, p.fond.bleu,
                     p.encre.rouge, p.encre.vert, p.encre.bleu);
        for (int r = 0; r < m.rangees; ++r) {
            std::fprintf(journal, "[Salle] grille %s %03d %s\n", p.nom.c_str(), r, m.grille[size_t(r)].c_str());
        }
    }
}

}  // namespace vr51
