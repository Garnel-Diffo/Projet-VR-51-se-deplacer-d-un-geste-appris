// salle.cpp - le programme de la pièce : la salle aux cotes, ses objets, la tête et les deux yeux dans
// le simulateur NKXR, le déplacement et la saisie des objets.
//
// Tout ce qui décrit la pièce vient de fichiers, jamais du code. Ils sont dans le dépôt (--depot, par
// défaut le dossier courant), dans le dossier de la pièce (--piece, par défaut donnees/piece, les
// cotes mesurées ; donnees/maquette contient des valeurs estimées, pour essayer sans les mesures) :
//   cotes.csv        les cotes de la salle (docs/PIECE.md)
//   murs.csv         facultatif : la porte, les fenêtres, le tableau
//   objets.csv       le catalogue des objets (src/interaction/objets)
//   arrangement.csv  où chaque objet est posé
//   modeles/*.obj    leurs modèles, chargés par le chargeur OBJ du moteur
//
// Usage (lancer depuis le dossier qui contient Resources/, le dossier des nuanceurs du kit) :
//   salle jouer [--depot D] [--piece DOSSIER] [--ipd M] [--yeux M] [--fenetre L H] [--depuis X,Z,LACET]
//       la fenêtre du simulateur, les deux yeux côte à côte. Souris : regarder. Flèches haut et
//       bas : avancer et reculer ; gauche et droite : tourner de 30 degrés. Clic droit tenu : saisir
//       l'objet visé et le déplacer ; J et L : le faire pivoter ; relâcher : le poser. Échap : quitter.
//       [--trames N --capture P] : s'arrête seul après N images et enregistre la dernière.
//   salle capturer <image.png> [--depot D] [--depuis X,Z,LACET] [--tangage DEG] [--ipd M] [--yeux M]
//       une image sans fenêtre : l'œil gauche et l'œil droit côte à côte.
//   salle releve <fichier.txt> [--depot D] [--depuis ...] [--cadence N] [--trames N] [--echelle N]
//                [--un-oeil] [--sans-fusion]
//       le temps d'image : une ligne par trame (gpu, cpu en microsecondes), le résumé sur stderr.
//       --cadence 0 : sans cadence imposée (les images s'enchaînent). --un-oeil : l'œil gauche seulement.
//   salle cout <fichier.txt> [--depot D] [--piece P] [--cadence N] [--bloc N] [--tours N] [--echelle N]
//       le coût de la stéréo (décision D12) : six conditions mesurées en alternance dans le même processus,
//       par blocs de --bloc trames, --tours fois (l'ordre est inversé un tour sur deux) : deux yeux ou un
//       œil, scène entière ou rien de dessiné, géométrie fixe fusionnée ou non (décision D13). Une ligne par
//       trame dans le fichier, le résumé et les rapports sur stderr.
//   salle scenario <journal.txt> [--depot D] [--sortie arrangement.csv] [--avant P] [--apres P]
//                  [--seuls nom1,nom2]   (ne saisir que ces objets)
//       le déroulé scripté du jalon S2 : chaque objet est saisi, déplacé et posé, puis on avance, on
//       recule et on tourne ; tout est écrit dans le journal, avec la vérification finale.
//   salle souris [--depot D]
//       la vérification de la décision D1 : la fenêtre du simulateur s'ouvre, le programme écoute
//       les déplacements bruts de la souris comme le fera la manette virtuelle, s'envoie lui-même
//       40 petits déplacements connus (seulement si sa fenêtre est au premier plan), puis compare
//       ce qui a été envoyé, ce que l'application a reçu et ce que la tête du simulateur a tourné.
//   salle son <journal.txt> [--depot D] [--piece DOSSIER] [--source NOM] [--hrtf | --hrtf-tete]
//       le son placé, sans fenêtre ni haut-parleur : le moteur audio du kit rend le mélange dans un tampon,
//       le programme déplace l'auditeur autour de la source de sons.csv et compare les niveaux gauche et
//       droit qu'il mesure à ceux que prévoit le modèle de src/interface/son.hpp. Il mesure aussi le retard
//       de l'oreille droite sur la gauche, et compare devant et derrière. --hrtf : avec le filtre de tête
//       (HRTF) synthétique du moteur, tel quel ; --hrtf-tete : le même, avec les sources placées dans le repère
//       de la tête, parce que le moteur ignore l'orientation de l'auditeur (décision D15). Les deux options
//       existent aussi pour `jouer`.
//   --sans-objets : la salle vide (le programme du jalon S1, sans panneaux).
//   --sans-panneaux : les objets, mais pas les panneaux de texte (panneaux.csv).
//   --sans-son : pas de son placé (sons.csv) pendant `jouer`.
//   --sans-fusion : dessiner la salle fixe boîte par boîte, comme avant la décision D13 (par défaut, les
//       boîtes fixes de même teinte sont fusionnées en un seul maillage, bâti une fois au chargement).
//   Réglages du moteur, pour les modes sans fenêtre (releve, cout, capturer ; décision D14) : --qualite 0..5
//       (le préréglage de qualité du moteur), --sans-ombres, --sans-effets (particules et animation),
//       --forward (éclairage direct simple), --ibl N (éclairage ambiant en millièmes, 800 par défaut),
//       --sans-hdr (image intermédiaire en 8 bits), --echelle N (taille de l'image rendue en millièmes de la
//       taille recommandée). Aucun n'est actif par défaut ; ils servent à chercher ce qui coûte de la GPU.
//
// Le rendu reprend la démarche du programme de mesure du chapitre 12 du cours (session, chaînes
// d'images, minutage GPU avec Flush après la fermeture du minuteur).

#define NOMINMAX
#include "NKXR/NKXR.h"

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkEventDispatcher.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkWindowEvent.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Mesh/NkOBJLoader.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKImage/Core/NkImage.h"

#include "NKMath/NkAngle.h"
#include "NKMath/NkMat.h"

#include "interaction/deplacement/deplacement.hpp"
#include "interaction/objets/objets.hpp"
#include "interface/panneau_moteur.hpp"
#include "interface/son_moteur.hpp"
#include "piece/boites.hpp"
#include "piece/cotes.hpp"
#include "piece/fichier.hpp"
#include "piece/salle_fixe.hpp"

#include <d3d11.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR51 Salle"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

const int kEchauffement = 8;           // trames rendues avant de relever (compilation des nuanceurs)
const double kPivotDegParSeconde = 90.0;   // J et L font pivoter l'objet tenu à cette vitesse

const char *const kPieceMesuree = "donnees/piece";   // les cotes prises au mètre ruban

struct Reglages {
    std::string depot = ".";
    std::string piece = kPieceMesuree;   // le dossier de la pièce, relatif au dépôt (--piece)
    bool sansObjets = false;
    bool sansPanneaux = false;
    bool sansSon = false;
    bool sansFusion = false;   // D13 : la salle fixe boîte par boîte, comme avant
    vr51::SonPlace::FiltreDeTete hrtf = vr51::SonPlace::FiltreDeTete::Aucun;   // --hrtf, --hrtf-tete (décision D15)
    bool unOeil = false;       // releve : l'œil gauche seulement (le coût d'un œil)
    // Réglages du moteur (décision D14). Par défaut : ceux du préréglage `ForGame` du kit, moins ce que le
    // programme n'emploie pas (rendu 2D, texte, surimpression, post-traitement).
    int qualite = -1;          // --qualite 0..5 : NkRenderQuality (mobile, bas, moyen, haut, ultra, cinéma)
    bool sansOmbres = false;   // --sans-ombres : pas de sous-système d'ombres (aucun objet n'en projette)
    bool sansEffets = false;   // --sans-effets : ni particules ni animation (le programme n'en emploie pas)
    bool forwardSimple = false;   // --forward : éclairage direct simple, sans découpage en amas de lumières
    int ibl = 800;             // --ibl N : force de l'éclairage ambiant du moteur, en millièmes (800 = le réglage d'avant)
    bool sansHdr = false;      // --sans-hdr : image intermédiaire en 8 bits au lieu de 16 bits flottants
    bool sansReception = false;   // --sans-reception : les surfaces ne reçoivent pas d'ombres (aucune n'en projette)
    int bloc = 12;             // cout : trames relevées par bloc (une condition)
    int tours = 5;             // cout : nombre de passages sur l'ensemble des conditions
    std::string source;        // son : la source mesurée (la première de sons.csv par défaut)
    float ipd = 0.063f;        // écart interpupillaire demandé, en mètres
    float yeux = 1.60f;        // hauteur des yeux, en mètres
    float tangage = -20.f;     // inclinaison du regard des captures, en degrés (négatif : vers le bas)
    bool aUnDepart = false;    // --depuis donné
    double departX = 0.0, departZ = 0.0, departLacet = 0.0;
    int echelle = 1000;        // millièmes de la taille d'image recommandée par le système
    int cadence = 4;           // images par seconde imposées (releve)
    int trames = 60;           // trames relevées (releve), ou durée de jouer (0 = sans fin)
    uint32 fenetreL = 960;
    uint32 fenetreH = 540;
    std::string capture;       // jouer : image enregistrée à la fin
    std::string sortie;        // scenario : la disposition finale
    std::string avant, apres;  // scenario : les captures
    std::string seuls;         // scenario : les seuls objets à saisir, noms séparés par des virgules
};

double MaintenantUs() {
    using namespace std::chrono;
    return double(duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count()) / 1e3;
}

void AttendJusque(double echeanceUs) {
    for (;;) {
        const double reste = echeanceUs - MaintenantUs();
        if (reste <= 0.0) return;
        if (reste > 2000.0) Sleep(1);
    }
}

vr51::Vec3 V(const NkVec3f &v) { return {double(v.x), double(v.y), double(v.z)}; }
NkVec3f F(const vr51::Vec3 &v) { return NkVec3f(float(v.x), float(v.y), float(v.z)); }

std::string Chemin(const Reglages &g, const std::string &relatif) { return g.depot + "/" + relatif; }

// ================================================================================================
// LA PIÈCE : cotes, catalogue, disposition, tout lu dans les fichiers et vérifié.
// ================================================================================================

struct Piece {
    vr51::Cotes cotes;
    std::vector<vr51::ElementMural> murs;   // porte, fenêtres, tableau (murs.csv, facultatif)
    std::vector<vr51::Objet> objets;
    std::vector<vr51::Panneau> panneaux;   // panneaux.csv, facultatif
    std::vector<vr51::Source> sons;        // sons.csv, facultatif
};

bool ChargeLaPiece(const Reglages &g, Piece &p) {
    std::string erreur;
    const std::string dossier = g.piece + "/";
    std::fprintf(stderr, "[Salle] dossier de la piece : %s\n", g.piece.c_str());
    if (!vr51::LireCotes(Chemin(g, dossier + "cotes.csv"), p.cotes, erreur)) {
        std::fprintf(stderr, "[Salle] cotes inutilisables : %s\n", erreur.c_str());
        if (g.piece == kPieceMesuree) {
            std::fprintf(stderr, "[Salle] sans les mesures, la maquette aux valeurs estimees : --piece donnees/maquette\n");
        }
        return false;
    }
    std::fprintf(stderr, "[Salle] cotes : longueur %.3f, largeur %.3f, hauteur %.3f m\n", p.cotes.longueur,
                 p.cotes.largeur, p.cotes.hauteur);
    std::string texteMurs;
    p.murs.clear();
    if (vr51::LireTout(Chemin(g, dossier + "murs.csv"), texteMurs)) {
        if (!vr51::ParserMurs(texteMurs, p.cotes, p.murs, erreur)) {
            std::fprintf(stderr, "[Salle] elements muraux inutilisables : %s\n", erreur.c_str());
            return false;
        }
        std::fprintf(stderr, "[Salle] %zu elements sur les murs\n", p.murs.size());
    }
    p.panneaux.clear();
    p.sons.clear();
    bool trouve = false;
    if (!g.sansObjets && !g.sansPanneaux) {
        if (!vr51::LirePanneaux(Chemin(g, dossier + "panneaux.csv"), p.cotes, p.panneaux, trouve, erreur)) {
            std::fprintf(stderr, "[Salle] panneaux inutilisables : %s\n", erreur.c_str());
            return false;
        }
        if (trouve) std::fprintf(stderr, "[Salle] %zu panneaux de texte\n", p.panneaux.size());
        for (const vr51::Panneau &pn : p.panneaux) {
            vr51::Mise mise;
            vr51::MettreEnPage(pn, mise, erreur);
            const std::string cache = vr51::ElementMuralTraverse(pn, mise, p.cotes, p.murs);
            if (!cache.empty()) {
                std::fprintf(stderr, "[Salle] le panneau « %s » traverse l'element mural « %s » : l'avancer dans panneaux.csv\n",
                             pn.nom.c_str(), cache.c_str());
                return false;
            }
        }
    }
    if (!g.sansSon) {
        if (!vr51::LireSons(Chemin(g, dossier + "sons.csv"), p.cotes, p.sons, trouve, erreur)) {
            std::fprintf(stderr, "[Salle] sons inutilisables : %s\n", erreur.c_str());
            return false;
        }
        if (trouve) std::fprintf(stderr, "[Salle] %zu sources de son\n", p.sons.size());
    }
    if (g.sansObjets) return true;
    std::string texte;
    std::vector<vr51::FicheObjet> fiches;
    std::vector<vr51::Pose> poses;
    if (!vr51::LireTexte(Chemin(g, dossier + "objets.csv"), texte, erreur) ||
        !vr51::ParserCatalogue(texte, fiches, erreur)) {
        std::fprintf(stderr, "[Salle] catalogue des objets inutilisable : %s\n", erreur.c_str());
        return false;
    }
    if (!vr51::LireTexte(Chemin(g, dossier + "arrangement.csv"), texte, erreur) ||
        !vr51::ParserArrangement(texte, fiches, poses, erreur)) {
        std::fprintf(stderr, "[Salle] disposition inutilisable : %s\n", erreur.c_str());
        return false;
    }
    p.objets.clear();
    for (size_t i = 0; i < fiches.size(); ++i) p.objets.push_back({fiches[i], poses[i]});
    if (!vr51::VerifierArrangement(p.objets, p.cotes, erreur)) {
        std::fprintf(stderr, "[Salle] disposition impossible : %s\n", erreur.c_str());
        return false;
    }
    std::fprintf(stderr, "[Salle] %zu objets dans le catalogue, disposition vérifiée\n", p.objets.size());
    for (const vr51::Panneau &pn : p.panneaux) {
        vr51::Mise mise;
        vr51::MettreEnPage(pn, mise, erreur);
        const std::string traverse = vr51::ObjetTraverse(pn, mise, p.objets);
        if (!traverse.empty()) {
            std::fprintf(stderr, "[Salle] le panneau « %s » traverse l'objet « %s » : le déplacer dans panneaux.csv\n",
                         pn.nom.c_str(), traverse.c_str());
            return false;
        }
    }
    return true;
}

// Le moteur et le module tournent-ils dans le même sens ? (lacet positif = vers la gauche)
bool MemeConventionDeLacet() {
    const NkVec3f a = NkMat4f::RotationY(math::NkAngle::FromDeg(30.f)).TransformPoint(NkVec3f(1.f, 0.f, 0.f));
    const vr51::Vec3 b = vr51::TournerLacet({1.0, 0.0, 0.0}, 30.0);
    return std::fabs(double(a.x) - b.x) < 1e-4 && std::fabs(double(a.z) - b.z) < 1e-4;
}

// ================================================================================================
// LA SESSION : le simulateur du module NKXR.
// ================================================================================================

struct Actions {
    NkXrActionHandle deplacer = NK_XR_ACTION_INVALID;   // flèches
    NkXrActionHandle pivoter = NK_XR_ACTION_INVALID;    // J et L (le stick droit d'une manette)
    NkXrActionHandle saisir = NK_XR_ACTION_INVALID;     // clic droit (la poignée d'une manette)
    NkXrActionHandle viser = NK_XR_ACTION_INVALID;      // la pose de visée de la main droite
};

NkXrSession *OuvreLaSession(const Reglages &g, NkWindow *fenetre, Actions *actions) {
    NkXrSessionDesc desc;
    desc.backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    desc.window = fenetre;
    desc.ipdMeters = g.ipd;
    desc.simulator.eyeHeightMeters = g.yeux;
    if (fenetre == nullptr) {
        // Sans fenêtre : la tête est posée au centre du STAGE, et c'est le CORPS qui la place dans la
        // pièce (le même chemin que pendant le jeu).
        desc.simulator.poseFixed = true;
        desc.simulator.yawDegrees = 0.f;
        desc.simulator.pitchDegrees = g.tangage;
        desc.simulator.position = NkVec3f(0.f, g.yeux, 0.f);
    } else {
        // ZQSD feraient marcher la tête dans le STAGE (la marche réelle dans la zone de jeu) : on les
        // coupe, pour que le seul déplacement soit celui qu'on étudie, aux flèches (décision D5).
        desc.simulator.moveSpeed = 0.f;
    }
    NkXrSession *session = NkXrSession::Create(desc);
    if (session == nullptr) return nullptr;
    if (actions != nullptr) {
        NkXrActionSet jeu;
        actions->deplacer = jeu.CreateAction({"deplacer", NkXrActionType::NK_XR_ACTION_VEC2, NkXrActionUsage::NK_XR_USAGE_MOVE});
        actions->pivoter = jeu.CreateAction({"pivoter", NkXrActionType::NK_XR_ACTION_VEC2, NkXrActionUsage::NK_XR_USAGE_MOVE_RIGHT});
        actions->saisir = jeu.CreateAction({"saisir", NkXrActionType::NK_XR_ACTION_BOOL, NkXrActionUsage::NK_XR_USAGE_GRAB});
        actions->viser = jeu.CreateAction({"viser", NkXrActionType::NK_XR_ACTION_POSE, NkXrActionUsage::NK_XR_USAGE_AIM_POSE});
        if (!session->AttachActionSet(jeu)) {
            NkXrSession::Destroy(session);
            return nullptr;
        }
    }
    const NkXrTime limite = NkXrSession::Now() + 2000000000;
    NkXrEvent evenement;
    while (NkXrSession::Now() < limite) {
        while (session->PollEvent(evenement)) {
        }
        if (session->GetState() == NkXrSessionState::NK_XR_STATE_READY) {
            if (session->Begin()) {
                while (session->PollEvent(evenement)) {
                }
                return session;
            }
            break;
        }
    }
    NkXrSession::Destroy(session);
    return nullptr;
}

bool CreeLesChaines(NkXrSession &session, uint32 largeur, uint32 hauteur, NkXrSwapchain *chaines[2]) {
    for (int oeil = 0; oeil < 2; ++oeil) {
        NkXrSwapchainDesc sd;
        sd.width = largeur;
        sd.height = hauteur;
        sd.imageCount = 1;
        sd.eye = static_cast<NkXrEye>(oeil);
        sd.name = oeil == 0 ? "gauche" : "droit";
        chaines[oeil] = session.CreateSwapchain(sd);
        if (chaines[oeil] == nullptr) return false;
    }
    return true;
}

// ================================================================================================
// LE RENDU : DirectX 11, une cible par œil, les requêtes de minutage, les modèles des objets.
// ================================================================================================

struct Rendu {
    NkIDevice *device = nullptr;
    NkRenderer *base = nullptr;    // possède les cibles ; dessine dans la fenêtre s'il y en a une
    NkRenderer *scene = nullptr;   // la scène 3D, dessinée dans la cible de chaque œil
    NkOffscreenTarget *cibles[2] = {nullptr, nullptr};
    NkICommandBuffer *commandes[2] = {nullptr, nullptr};   // un tampon par œil, voir RendLesYeux
    std::vector<NkMeshHandle> modeles;   // un par objet du catalogue
    std::vector<vr51::PanneauPret> panneaux;   // le texte de chaque panneau, un maillage chacun
    // D13 : la salle fixe (murs, joints, éléments muraux, mètre virtuel), un maillage par teinte, bâti une
    // fois au chargement : quelques appels de dessin au lieu de plusieurs centaines par œil.
    struct Fixe {
        NkMeshHandle mesh;
        NkVec3f teinte;
        NkAABB aabb;
        size_t boites = 0;
    };
    std::vector<Fixe> fixes;
    bool fusion = true;            // dessiner `fixes` ; sinon, la salle boîte par boîte (--sans-fusion)
    int yeuxRendus = 2;            // 1 : l'œil gauche seulement, pour mesurer le coût d'un œil
    bool rien = false;             // ne rien soumettre à la scène : le coût fixe d'une image (cout)
    float ibl = 0.8f;              // force de l'éclairage ambiant du moteur (SetIBLStrength)
    double usSoumission = 0.0;     // CPU de la dernière image : soumettre les objets au moteur (microsecondes)
    double usGraphe = 0.0;         // CPU de la dernière image : le graphe de rendu enregistre ses commandes
    uint32 largeur = 0;            // d'un œil
    uint32 hauteur = 0;
    bool fenetre = false;
    static const int kAnneau = 3;
    ID3D11DeviceContext *ctx = nullptr;
    ID3D11Query *disjoint[kAnneau] = {};
    ID3D11Query *debut[kAnneau] = {};
    ID3D11Query *fin[kAnneau] = {};
    bool minuteurOk = false;
};

bool OuvreLeRendu(Rendu &r, const Reglages &g, NkWindow *fenetre, uint32 largeurOeil, uint32 hauteur) {
    r.largeur = largeurOeil;
    r.hauteur = hauteur;
    r.fenetre = fenetre != nullptr;
    NkDeviceInitInfo init{};
    init.api = NkGraphicsApi::NK_GFX_API_DX11;   // les nuanceurs DirectX 12 ne compilent pas ici
    init.width = r.fenetre ? 2 * largeurOeil : largeurOeil;
    init.height = hauteur;
    if (r.fenetre) init.surface = fenetre->GetSurfaceDesc();
    r.device = NkDeviceFactory::CreateForApi(init.api, init);
    if (r.device == nullptr) return false;
    r.base = NkRenderer::Create(r.device, NkRendererConfig::For2D(init.api, init.width, init.height));
    if (r.base == nullptr || !r.base->Initialize()) return false;
    for (int oeil = 0; oeil < 2; ++oeil) {
        NkOffscreenDesc od;
        od.width = largeurOeil;
        od.height = hauteur;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        od.name = oeil == 0 ? "OeilGauche" : "OeilDroit";
        r.cibles[oeil] = r.base->CreateOffscreen(od);
        if (r.cibles[oeil] == nullptr) return false;
        r.commandes[oeil] = r.device->CreateCommandBuffer(NkCommandBufferType::NK_GRAPHICS);
        if (r.commandes[oeil] == nullptr || !r.commandes[oeil]->IsValid()) return false;
    }

    NkRendererConfig cfg = NkRendererConfig::ForGame(init.api, largeurOeil, hauteur);
    if (g.qualite >= 0) {
        cfg.quality = static_cast<NkRenderQuality>(g.qualite);
        cfg.ApplyQuality();
    }
    if (g.forwardSimple) cfg.pipeline = NkPipelineMode::NK_FORWARD;
    if (g.sansHdr) cfg.hdr = false;
    if (g.sansOmbres) cfg.Disable(NK_SS_SHADOW);
    if (g.sansEffets) {
        cfg.Disable(NK_SS_VFX);
        cfg.Disable(NK_SS_ANIMATION);
    }
    cfg.Disable(NK_SS_RENDER2D);
    cfg.Disable(NK_SS_TEXT);
    cfg.Disable(NK_SS_OVERLAY);
    // Ni bloom ni occlusion ambiante : en VR, NKXR les coupe par défaut (NK_XR_SSAO et NK_XR_BLOOM à
    // 0), parce que l'occlusion fait des taches qui scintillent quand la tête bouge ; et ils coûtent
    // cher sur nos cartes graphiques intégrées.
    cfg.Disable(NK_SS_POST_PROCESS);
    cfg.Enable(NK_SS_OFFSCREEN);
    r.scene = NkRenderer::Create(r.device, cfg);
    if (r.scene == nullptr || !r.scene->Initialize()) return false;

    ID3D11Device *d3d = static_cast<ID3D11Device *>(r.device->GetNativeDevice());
    r.ctx = static_cast<ID3D11DeviceContext *>(r.device->GetNativeCommandQueue());
    if (d3d == nullptr || r.ctx == nullptr) return true;   // rendu possible, minutage absent
    r.minuteurOk = true;
    for (int i = 0; i < Rendu::kAnneau; ++i) {
        D3D11_QUERY_DESC qd{};
        qd.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
        r.minuteurOk = r.minuteurOk && SUCCEEDED(d3d->CreateQuery(&qd, &r.disjoint[i]));
        qd.Query = D3D11_QUERY_TIMESTAMP;
        r.minuteurOk = r.minuteurOk && SUCCEEDED(d3d->CreateQuery(&qd, &r.debut[i]));
        r.minuteurOk = r.minuteurOk && SUCCEEDED(d3d->CreateQuery(&qd, &r.fin[i]));
    }
    return true;
}

void FermeLeRendu(Rendu &r) {
    for (int i = 0; i < Rendu::kAnneau; ++i) {
        if (r.disjoint[i] != nullptr) r.disjoint[i]->Release();
        if (r.debut[i] != nullptr) r.debut[i]->Release();
        if (r.fin[i] != nullptr) r.fin[i]->Release();
    }
    if (r.scene != nullptr) NkRenderer::Destroy(r.scene);
    for (int oeil = 0; oeil < 2; ++oeil) {
        if (r.device != nullptr && r.commandes[oeil] != nullptr) r.device->DestroyCommandBuffer(r.commandes[oeil]);
    }
    if (r.base != nullptr) NkRenderer::Destroy(r.base);
    if (r.device != nullptr) NkDeviceFactory::Destroy(r.device);
}

// Charge le modèle .obj de chaque objet par le moteur, et vérifie qu'il a les dimensions du catalogue
// (à 2 cm près, la limite du cadre), posé sur sa base et centré.
bool ChargeLesModeles(Rendu &r, const Reglages &g, const Piece &p) {
    NkMeshSystem *meshes = r.scene->GetMeshSystem();
    r.modeles.clear();
    for (const vr51::Objet &o : p.objets) {
        const std::string chemin = Chemin(g, o.fiche.modele);
        NkGLTFMeshData donnees;
        if (!LoadOBJ(NkString(chemin.c_str()), donnees) || !donnees.IsValid()) {
            std::fprintf(stderr, "[Salle] modèle illisible : %s (outils/modeler_objets.py le fabrique)\n", chemin.c_str());
            return false;
        }
        const NkAABB &b = donnees.bounds;
        const double dl = double(b.max.x - b.min.x) - o.fiche.longueur;
        const double dh = double(b.max.y - b.min.y) - o.fiche.hauteur;
        const double dw = double(b.max.z - b.min.z) - o.fiche.largeur;
        const double base = double(b.min.y);
        const double cx = double(b.max.x + b.min.x) / 2;
        const double cz = double(b.max.z + b.min.z) / 2;
        const double pire = std::max({std::fabs(dl), std::fabs(dh), std::fabs(dw), std::fabs(base), std::fabs(cx), std::fabs(cz)});
        if (pire > 0.02) {
            std::fprintf(stderr, "[Salle] %s : le modèle s'écarte de %.3f m des dimensions du catalogue (limite 0,02)\n",
                         o.fiche.nom.c_str(), pire);
            return false;
        }
        NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), donnees.vertices.Data(),
                                           uint32(donnees.vertices.Size()), donnees.indices.Data(),
                                           uint32(donnees.indices.Size()));
        md.bounds = donnees.bounds;
        md.debugName = NkString(o.fiche.nom.c_str());
        const NkMeshHandle h = meshes->Create(md);
        if (!h.IsValid()) {
            std::fprintf(stderr, "[Salle] %s : le moteur refuse le maillage\n", o.fiche.nom.c_str());
            return false;
        }
        r.modeles.push_back(h);
        std::fprintf(stderr, "[Salle] modèle chargé : %s (%zu triangles), écart au catalogue %.4f m\n", chemin.c_str(),
                     size_t(donnees.indices.Size() / 3), pire);
    }
    return true;
}

void OuvreMinuteur(Rendu &r, int trame) {
    if (!r.minuteurOk) return;
    const int i = trame % Rendu::kAnneau;
    r.ctx->Begin(r.disjoint[i]);
    r.ctx->End(r.debut[i]);
}

void FermeMinuteur(Rendu &r, int trame) {
    if (!r.minuteurOk) return;
    const int i = trame % Rendu::kAnneau;
    r.ctx->End(r.fin[i]);
    r.ctx->End(r.disjoint[i]);
    // Sans Flush, le pilote garde ces requêtes dans son tampon jusqu'à la trame suivante et le
    // temps mesuré inclurait l'attente entre deux trames.
    r.ctx->Flush();
}

// Le temps GPU (microsecondes) d'une trame fermée ; -1 si la mesure est inutilisable.
double LitLeTempsGpu(Rendu &r, int trame) {
    if (!r.minuteurOk) return -1.0;
    const int i = trame % Rendu::kAnneau;
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
    UINT64 a = 0;
    UINT64 b = 0;
    while (r.ctx->GetData(r.disjoint[i], &dj, sizeof(dj), 0) != S_OK) Sleep(0);
    while (r.ctx->GetData(r.debut[i], &a, sizeof(a), 0) != S_OK) Sleep(0);
    while (r.ctx->GetData(r.fin[i], &b, sizeof(b), 0) != S_OK) Sleep(0);
    if (dj.Disjoint || dj.Frequency == 0 || b < a) return -1.0;
    return 1e6 * double(b - a) / double(dj.Frequency);
}

// ================================================================================================
// LA SCÈNE : la salle, le mètre virtuel, les objets, et le rayon de la main.
// ================================================================================================

struct Oeil {
    vr51::Vec3 position;
    vr51::Vec3 avant;
    vr51::Vec3 haut;
    NkXrFov fov;
};

// La vue d'un œil, du STAGE vers la pièce, par le corps.
Oeil OeilDansLaPiece(const NkXrView &vue, const vr51::Corps &corps) {
    Oeil o;
    o.position = vr51::VersLaPiece(corps, V(vue.position));
    o.avant = vr51::DirectionVersLaPiece(corps, V(NkXrForward(vue.orientation)));
    o.haut = vr51::DirectionVersLaPiece(corps, V(NkXrUp(vue.orientation)));
    o.fov = vue.fov;
    return o;
}

// Faux : les surfaces dessinées ne reçoivent pas d'ombres (--sans-reception, décision D14).
bool g_recoitDesOmbres = true;

struct EtatMain {
    bool rayon = false;           // dessiner le rayon
    vr51::Vec3 origine;
    vr51::Vec3 bout;              // le point visé, ou 2 m devant
    bool surUnObjet = false;
    int tenu = -1;
    bool tenuValide = true;
    std::vector<int> portes;
};

void Boite(NkRender3D *r3d, NkMeshSystem *meshes, const NkMat4f &pose, const NkVec3f &centre, float rayon,
           const NkVec3f &teinte) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = pose;
    dc.aabb = {{centre.x - rayon, centre.y - rayon, centre.z - rayon}, {centre.x + rayon, centre.y + rayon, centre.z + rayon}};
    dc.castShadow = false;
    dc.receiveShadow = g_recoitDesOmbres;
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = 0.9f;
    r3d->Submit(dc);
}

void BoiteAlignee(NkRender3D *r3d, NkMeshSystem *meshes, double cx, double cy, double cz, double tx, double ty,
                  double tz, const NkVec3f &teinte) {
    const NkVec3f centre = NkVec3f(float(cx), float(cy), float(cz));
    Boite(r3d, meshes, NkMat4f::Translate(centre) * NkMat4f::Scale(NkVec3f(float(tx), float(ty), float(tz))), centre,
          float(std::max(tx, std::max(ty, tz))), teinte);
}

// Avant la décision D13 : la salle fixe boîte par boîte, un appel de dessin chacune, pour chaque œil. La liste des
// boîtes est celle de piece/salle_fixe.hpp, la même que pour la fusion.
void DessineLaSalle(NkRender3D *r3d, NkMeshSystem *meshes, const vr51::Cotes &c,
                    const std::vector<vr51::ElementMural> &elements) {
    vr51::ListerLaSalleFixe(c, elements, [&](double cx, double cy, double cz, double tx, double ty, double tz,
                                             const vr51::Teinte &t) {
        BoiteAlignee(r3d, meshes, cx, cy, cz, tx, ty, tz, NkVec3f(t.r, t.g, t.b));
    });
}

// Les sommets de boîtes (piece/boites.hpp, sans le moteur) dans le format de sommet du moteur.
std::vector<NkVertex3D> VersLeMoteur(const std::vector<vr51::SommetDeBoite> &sommets) {
    std::vector<NkVertex3D> v;
    v.reserve(sommets.size());
    for (const vr51::SommetDeBoite &b : sommets) {
        NkVertex3D s;
        s.pos = NkVec3f(b.x, b.y, b.z);
        s.normal = NkVec3f(b.nx, b.ny, b.nz);
        s.tangent = NkVec3f(b.tx, b.ty, b.tz);
        s.uv = NkVec2f(b.u, b.v);
        s.uv2 = NkVec2f(0.f, 0.f);
        s.color = 0xFFFFFFFFu;
        v.push_back(s);
    }
    return v;
}

// Décision D13 : les boîtes fixes de même teinte, fusionnées (piece/salle_fixe.hpp) en un seul maillage chacune,
// une fois, au chargement. La teinte reste celle de l'appel de dessin ; la matière est celle des boîtes.
bool PrepareLaSalleFixe(Rendu &r, const Piece &p, std::string &erreur) {
    const std::vector<vr51::GroupeFixe> groupes = vr51::FusionnerLaSalleFixe(p.cotes, p.murs);
    r.fixes.clear();
    size_t boites = 0, triangles = 0;
    for (const vr51::GroupeFixe &g : groupes) {
        const std::vector<NkVertex3D> sommets = VersLeMoteur(g.sommets);
        NkAABB aabb;
        aabb.min = NkVec3f(g.min[0], g.min[1], g.min[2]);
        aabb.max = NkVec3f(g.max[0], g.max[1], g.max[2]);
        NkMeshDesc md = NkMeshDesc::Simple(renderer::NkVertexLayout::Default3D(), sommets.data(), uint32(sommets.size()),
                                           g.indices.data(), uint32(g.indices.size()));
        md.bounds = aabb;
        md.debugName = NkString("salle fixe");
        Rendu::Fixe f;
        f.mesh = r.scene->GetMeshSystem()->Create(md);
        if (!f.mesh.IsValid()) {
            erreur = "le moteur refuse le maillage fusionné de la salle fixe";
            return false;
        }
        f.teinte = NkVec3f(g.teinte.r, g.teinte.g, g.teinte.b);
        f.aabb = aabb;
        f.boites = g.boites;
        r.fixes.push_back(f);
        boites += g.boites;
        triangles += g.indices.size() / 3;
    }
    std::fprintf(stderr, "[Salle] salle fixe fusionnee : %zu boites en %zu maillages (une teinte chacun), %zu triangles\n",
                 boites, r.fixes.size(), triangles);
    erreur.clear();
    return true;
}

void DessineLaSalleFixe(NkRender3D *r3d, const Rendu &r) {
    for (const Rendu::Fixe &f : r.fixes) {
        NkDrawCall3D dc;
        dc.mesh = f.mesh;
        dc.transform = NkMat4f::Identity();
        dc.aabb = f.aabb;
        dc.castShadow = false;
        dc.receiveShadow = g_recoitDesOmbres;
        dc.tint = f.teinte;
        dc.metallic = 0.f;
        dc.roughness = 0.9f;   // celle de `Boite`
        r3d->Submit(dc);
    }
}

void DessineLesObjets(NkRender3D *r3d, const Rendu &r, const Piece &p, const EtatMain &main) {
    for (size_t i = 0; i < p.objets.size() && i < r.modeles.size(); ++i) {
        const vr51::Objet &o = p.objets[i];
        const bool bouge = int(i) == main.tenu ||
                           std::find(main.portes.begin(), main.portes.end(), int(i)) != main.portes.end();
        NkVec3f teinte(float(o.fiche.rouge), float(o.fiche.vert), float(o.fiche.bleu));
        if (bouge) {
            // Tenu : éclairci s'il peut être posé là, rouge sinon.
            teinte = main.tenuValide ? NkVec3f(0.55f + 0.45f * teinte.x, 0.55f + 0.45f * teinte.y, 0.35f + 0.45f * teinte.z)
                                     : NkVec3f(0.95f, 0.20f, 0.20f);
        }
        const double leve = bouge ? vr51::Manipulation::kLevage : 0.0;
        const NkVec3f base(float(o.pose.x), float(o.pose.y + leve), float(o.pose.z));
        NkDrawCall3D dc;
        dc.mesh = r.modeles[i];
        dc.transform = NkMat4f::Translate(base) * NkMat4f::RotationY(math::NkAngle::FromDeg(float(o.pose.lacetDeg)));
        const float rayon = float(std::max(o.fiche.longueur, std::max(o.fiche.largeur, o.fiche.hauteur)));
        const NkVec3f c(base.x, base.y + float(o.fiche.hauteur / 2), base.z);
        dc.aabb = {{c.x - rayon, c.y - rayon, c.z - rayon}, {c.x + rayon, c.y + rayon, c.z + rayon}};
        dc.castShadow = false;
        dc.receiveShadow = g_recoitDesOmbres;
        dc.tint = teinte;
        dc.metallic = 0.f;
        dc.roughness = 0.8f;
        r3d->Submit(dc);
    }
}

void DessineLeRayon(NkRender3D *r3d, NkMeshSystem *meshes, const EtatMain &main) {
    if (!main.rayon) return;
    const vr51::Vec3 d = main.bout - main.origine;
    const double longueur = vr51::Longueur(d);
    if (longueur < 1e-3) return;
    const vr51::Vec3 milieu = main.origine + d * 0.5;
    const double lacet = vr51::LacetDe(d);
    const double tangage = vr51::Degres(std::asin(std::max(-1.0, std::min(1.0, d.y / longueur))));
    const NkMat4f pose = NkMat4f::Translate(F(milieu)) * NkMat4f::RotationY(math::NkAngle::FromDeg(float(lacet))) *
                         NkMat4f::RotationX(math::NkAngle::FromDeg(float(tangage))) *
                         NkMat4f::Scale(NkVec3f(0.006f, 0.006f, float(longueur)));
    const NkVec3f teinte = main.surUnObjet || main.tenu >= 0 ? NkVec3f(0.2f, 0.95f, 0.3f) : NkVec3f(0.95f, 0.95f, 0.95f);
    Boite(r3d, meshes, pose, F(milieu), float(longueur), teinte);
    BoiteAlignee(r3d, meshes, main.bout.x, main.bout.y, main.bout.z, 0.025, 0.025, 0.025, teinte);
}

void DessineLaScene(NkRenderer *renderer, NkICommandBuffer *cmd, const Oeil &oeil, Rendu &r, const Piece &p,
                    const EtatMain &main) {
    NkRender3D *r3d = renderer->GetRender3D();
    NkMeshSystem *meshes = renderer->GetMeshSystem();
    renderer->FlushGraphRebuilds();
    r3d->ResetFrame();
    if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

    NkCamera3DData cd;
    cd.position = F(oeil.position);
    cd.target = F(oeil.position + oeil.avant);
    cd.up = F(oeil.haut);
    cd.fovY = (oeil.fov.angleUp - oeil.fov.angleDown) * 180.f / math::NK_PI_F;
    cd.aspect = (std::tan(oeil.fov.angleRight) - std::tan(oeil.fov.angleLeft)) /
                (std::tan(oeil.fov.angleUp) - std::tan(oeil.fov.angleDown));
    cd.nearPlane = 0.05f;
    cd.farPlane = 100.f;

    NkSceneContext sctx;
    sctx.camera = NkCamera3D(cd);
    sctx.time = 0.f;
    r3d->SetIBLStrength(r.ibl);
    NkLightDesc haut;
    haut.type = NkLightType::NK_DIRECTIONAL;
    haut.direction = {-0.3f, -1.f, -0.4f};
    haut.color = {1.f, 0.97f, 0.92f};
    haut.intensity = 2.0f;
    haut.castShadow = false;
    sctx.lights.PushBack(haut);
    NkLightDesc bas;
    bas.type = NkLightType::NK_DIRECTIONAL;
    bas.direction = {0.4f, -0.5f, 0.6f};
    bas.color = {0.9f, 0.93f, 1.f};
    bas.intensity = 1.2f;
    bas.castShadow = false;
    sctx.lights.PushBack(bas);

    const double a = MaintenantUs();
    r3d->BeginScene(sctx);
    if (!r.rien) {
        if (r.fusion) DessineLaSalleFixe(r3d, r);
        else DessineLaSalle(r3d, meshes, p.cotes, p.murs);
        DessineLesObjets(r3d, r, p, main);
        vr51::DessinerLesPanneaux(r3d, meshes, r.panneaux);
        DessineLeRayon(r3d, meshes, main);
    }
    const double b = MaintenantUs();
    if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);
    r.usSoumission += b - a;
    r.usGraphe += MaintenantUs() - b;
}

// Les deux yeux dans leurs cibles, puis (avec une fenêtre) côte à côte à l'écran.
//
// Chaque œil a son propre tampon de commandes, soumis avant de dessiner l'œil suivant. Sous DX11, le
// tampon de commandes du moteur est un contexte différé, rejoué seulement à la soumission, alors que
// le moteur écrit tout de suite la caméra et la matrice de chaque objet, dans les mêmes tampons pour
// les deux yeux. Avec un seul tampon pour les deux yeux (notre première version), l'œil gauche était
// donc dessiné avec la caméra et les matrices de l'œil droit, dans son propre ordre de tri : plus de
// relief, et un objet dessiné avec la matrice d'un autre quand l'ordre de tri différait (l'armoire
// devenait un cube d'un mètre). La capture de contrôle est dans MESURES.md.
bool RendLesYeux(Rendu &r, const Oeil yeux[2], const Piece &p, const EtatMain &main, uint8 *pixels[2]) {
    if (!r.base->BeginFrame()) return false;
    r.usSoumission = 0.0;
    r.usGraphe = 0.0;
    for (int e = 0; e < r.yeuxRendus; ++e) {
        NkICommandBuffer *cmd = r.commandes[e];
        cmd->Reset();
        if (!cmd->Begin()) {
            r.base->Present();
            r.base->EndFrame();
            return false;
        }
        r.scene->SetFinalColorTarget(r.base->GetTextures()->GetRHIHandle(r.cibles[e]->GetColorResult()));
        DessineLaScene(r.scene, cmd, yeux[e], r, p, main);
        cmd->End();
        r.device->Submit(&cmd, 1);
    }
    if (r.fenetre) {
        if (auto *r2d = r.base->GetRender2D()) {
            for (int e = 0; e < 2; ++e) {
                r2d->DrawImage(r.cibles[e]->GetColorResult(),
                               {float(e) * float(r.largeur), 0.f, float(r.largeur), float(r.hauteur)});
            }
        }
    }
    r.base->Present();
    r.base->EndFrame();
    bool lu = true;
    for (int e = 0; e < 2 && pixels != nullptr; ++e) {
        if (pixels[e] != nullptr) lu = r.cibles[e]->ReadbackPixels(pixels[e]) && lu;
    }
    return lu;
}

bool Ecrire(const char *chemin, const Rendu &r, const uint8 *gauche, const uint8 *droit) {
    const uint32 l = r.largeur;
    const uint32 h = r.hauteur;
    NkImage image;
    const math::NkColor fond(20, 20, 28, 255);
    if (!image.Create(2 * l, h, fond, 4)) return false;
    for (uint32 y = 0; y < h; ++y) {
        uint8 *rangee = image.RowPtr(static_cast<int32>(y));
        const uint32 octets = 4 * l;
        std::memcpy(rangee, gauche + y * octets, octets);
        std::memcpy(rangee + octets, droit + y * octets, octets);
        for (uint32 x = 0; x < 2 * l; ++x) rangee[4 * x + 3] = 255;
        std::memset(rangee + octets - 4, 255, 8);   // le trait entre les deux yeux
    }
    return image.SavePNG(chemin);
}

// ================================================================================================
// LA TRAME : attendre, commencer, localiser les yeux, rendre, soumettre, finir.
// ================================================================================================

struct Ouvert {
    NkXrSession *session = nullptr;
    Rendu rendu;
    NkXrSwapchain *chaines[2] = {nullptr, nullptr};
    Actions actions;
};

bool Ouvre(Ouvert &o, const Reglages &g, const Piece &p, NkWindow *fenetre, bool exigerMinuteur) {
    if (!MemeConventionDeLacet()) {
        std::fprintf(stderr, "[Salle] le moteur ne tourne pas les lacets dans le sens du module : arrêt\n");
        return false;
    }
    o.session = OuvreLaSession(g, fenetre, fenetre != nullptr ? &o.actions : nullptr);
    if (o.session == nullptr) {
        std::fprintf(stderr, "[Salle] aucune session\n");
        return false;
    }
    const NkXrSystemInfo info = o.session->GetSystemInfo();
    const uint32 echelle = fenetre != nullptr ? 1000u : uint32(g.echelle);
    const uint32 largeur = info.views[0].recommendedWidth * echelle / 1000u;
    const uint32 hauteur = info.views[0].recommendedHeight * echelle / 1000u;
    if (largeur == 0 || hauteur == 0 || !OuvreLeRendu(o.rendu, g, fenetre, largeur, hauteur) ||
        !CreeLesChaines(*o.session, largeur, hauteur, o.chaines) || (exigerMinuteur && !o.rendu.minuteurOk)) {
        std::fprintf(stderr, "[Salle] aucun rendu%s disponible\n", exigerMinuteur ? " ou aucun minutage GPU" : "");
        return false;
    }
    if (!ChargeLesModeles(o.rendu, g, p)) return false;
    o.rendu.fusion = !g.sansFusion;
    o.rendu.ibl = float(g.ibl) / 1000.f;
    g_recoitDesOmbres = !g.sansReception;
    o.rendu.yeuxRendus = g.unOeil ? 1 : 2;
    {
        std::string erreur;
        if (!PrepareLaSalleFixe(o.rendu, p, erreur)) {
            std::fprintf(stderr, "[Salle] %s\n", erreur.c_str());
            return false;
        }
        if (!vr51::PreparerLesPanneaux(o.rendu.scene->GetMeshSystem(), p.panneaux, o.rendu.panneaux, erreur)) {
            std::fprintf(stderr, "[Salle] %s\n", erreur.c_str());
            return false;
        }
    }
    std::fprintf(stderr, "[Salle] %u x %u par oeil, ipd demande %.4f m\n", largeur, hauteur, double(g.ipd));
    return true;
}

void Ferme(Ouvert &o) {
    if (o.session == nullptr) return;
    o.session->RequestExit();
    NkXrEvent evenement;
    while (o.session->PollEvent(evenement)) {
    }
    o.session->End();
    for (int oeil = 0; oeil < 2; ++oeil) {
        if (o.chaines[oeil] != nullptr) o.session->DestroySwapchain(o.chaines[oeil]);
    }
    FermeLeRendu(o.rendu);
    NkXrSession::Destroy(o.session);
    o.session = nullptr;
}

// Ce que la trame a localisé : les deux yeux dans le STAGE (pour le déplacement) et dans la pièce.
struct Vues {
    bool ok = false;
    NkXrView stage[2];
    NkXrTime instant = 0;
};

// Une trame complète : `avantDeRendre` met la pièce à jour (déplacement, saisie) avec les vues de la
// trame, puis les deux yeux sont rendus et la couche est soumise.
template <typename Fn>
bool UneTrame(Ouvert &o, const vr51::Corps &corps, const Piece &p, const EtatMain &main, int numero, uint8 *pixels[2],
              float *ecartYeux, bool minuter, Fn avantDeRendre) {
    NkXrFrameState fs;
    if (!o.session->WaitFrame(fs) || !o.session->BeginFrame()) return false;
    const NkXrSpace sol(NkXrSpaceType::NK_XR_SPACE_STAGE);
    Vues v;
    v.instant = fs.predictedDisplayTime;
    v.ok = fs.shouldRender && o.session->LocateViews(sol, fs.predictedDisplayTime, v.stage);
    bool dessinee = v.ok;
    NkXrLayerProjection couche;
    couche.space = NkXrSpaceType::NK_XR_SPACE_STAGE;
    if (dessinee) {
        avantDeRendre(v);
        if (ecartYeux != nullptr) {
            const NkVec3f d = v.stage[0].position - v.stage[1].position;
            *ecartYeux = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        }
        Oeil yeux[2] = {OeilDansLaPiece(v.stage[0], corps), OeilDansLaPiece(v.stage[1], corps)};
        uint32 index[2] = {0, 0};
        for (int e = 0; e < 2; ++e) dessinee = o.chaines[e]->AcquireImage(index[e]) && dessinee;
        if (minuter) OuvreMinuteur(o.rendu, numero);
        dessinee = dessinee && RendLesYeux(o.rendu, yeux, p, main, pixels);
        if (minuter) FermeMinuteur(o.rendu, numero);
        for (int e = 0; e < 2; ++e) {
            o.chaines[e]->ReleaseImage();
            // La couche dit d'où l'image a été vue : la pose du STAGE, celle que le système connaît.
            couche.views[e].pose.position = v.stage[e].position;
            couche.views[e].pose.orientation = v.stage[e].orientation;
            couche.views[e].fov = v.stage[e].fov;
            couche.views[e].swapchain = o.chaines[e];
            couche.views[e].imageIndex = o.chaines[e]->GetLastReleasedIndex();
        }
    }
    NkXrFrameEndInfo fin;
    fin.displayTime = fs.predictedDisplayTime;
    fin.projection = dessinee ? &couche : nullptr;
    o.session->EndFrame(fin);
    return dessinee;
}

double Percentile(std::vector<double> v, double p) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const double rang = p * double(v.size() - 1);
    const size_t a = size_t(std::floor(rang));
    const size_t b = std::min(a + 1, v.size() - 1);
    return v[a] + (rang - double(a)) * (v[b] - v[a]);
}

// La tête dans le STAGE : le milieu des deux yeux.
vr51::Vec3 TeteStage(const Vues &v) {
    return (V(v.stage[0].position) + V(v.stage[1].position)) * 0.5;
}

vr51::Corps CorpsDeDepart(const Reglages &g, const vr51::Cotes &c) {
    const vr51::Vec3 tete = {0.0, double(g.yeux), 0.0};
    if (g.aUnDepart) return vr51::PoserLaTete(tete, g.departX, g.departZ, g.departLacet);
    // Par défaut : au milieu de la largeur, près du mur arrière (là où l'on entre), vers l'avant (-z).
    return vr51::PoserLaTete(tete, c.largeur / 2, -std::min(0.6, c.longueur / 4), 0.0);
}

// ================================================================================================
// LES MODES
// ================================================================================================

int Capturer(const char *chemin, const Reglages &g, const Piece &p) {
    Ouvert o;
    if (!Ouvre(o, g, p, nullptr, false)) return 1;
    const vr51::Corps corps = CorpsDeDepart(g, p.cotes);
    std::vector<uint8> pg(size_t(o.rendu.largeur) * o.rendu.hauteur * 4);
    std::vector<uint8> pd(size_t(o.rendu.largeur) * o.rendu.hauteur * 4);
    uint8 *pixels[2] = {pg.data(), pd.data()};
    const EtatMain main;
    auto rien = [](const Vues &) {};
    bool ecrite = false;
    for (int t = 0; t < kEchauffement; ++t) {
        if (!UneTrame(o, corps, p, main, t, nullptr, nullptr, false, rien)) break;
    }
    float ecart = 0.f;
    Oeil yeux[2];
    auto noteLesYeux = [&](const Vues &v) {
        yeux[0] = OeilDansLaPiece(v.stage[0], corps);
        yeux[1] = OeilDansLaPiece(v.stage[1], corps);
    };
    if (UneTrame(o, corps, p, main, kEchauffement, pixels, &ecart, false, noteLesYeux)) {
        ecrite = Ecrire(chemin, o.rendu, pixels[0], pixels[1]);
        std::fprintf(stderr, "[Salle] ecart des yeux lu dans les vues : %.5f m (demande %.5f m)\n", double(ecart), double(g.ipd));
        // La caméra de chaque œil, telle que le rendu l'a reçue, pour refaire la projection hors du
        // programme et la comparer à l'image (outils/mesurer_relief.py lit ces deux lignes).
        for (int e = 0; e < 2; ++e) {
            const Oeil &y = yeux[e];
            std::fprintf(stderr,
                         "[Salle] camera %s : position %.6f %.6f %.6f ; avant %.6f %.6f %.6f ; haut %.6f %.6f %.6f ; "
                         "champ %.6f %.6f %.6f %.6f\n",
                         e == 0 ? "gauche" : "droite", y.position.x, y.position.y, y.position.z, y.avant.x, y.avant.y,
                         y.avant.z, y.haut.x, y.haut.y, y.haut.z, vr51::Degres(double(y.fov.angleLeft)),
                         vr51::Degres(double(y.fov.angleRight)), vr51::Degres(double(y.fov.angleUp)),
                         vr51::Degres(double(y.fov.angleDown)));
        }
        // Les panneaux : de quoi relire le texte dans la capture (outils/mesurer_panneau.py), et ce que la
        // distance permet de lire d'après le calcul de src/interface/panneau.hpp (œil gauche).
        vr51::DecrireLesPanneaux(stderr, o.rendu.panneaux);
        const Oeil &y = yeux[0];
        const double focale = double(o.rendu.largeur) / double(std::tan(y.fov.angleRight) - std::tan(y.fov.angleLeft));
        for (const vr51::PanneauPret &pr : o.rendu.panneaux) {
            const vr51::Vec3 centre{pr.panneau.x, pr.panneau.y, pr.panneau.z};
            const double profondeur = vr51::Produit(centre - y.position, y.avant);
            if (profondeur <= 0.0) {
                std::fprintf(stderr, "[Salle] lisibilite %s : derriere la camera\n", pr.panneau.nom.c_str());
                continue;
            }
            std::fprintf(stderr,
                         "[Salle] lisibilite %s : profondeur %.3f m, focale %.2f pixels, cellule %.3f pixels (critere %.1f), "
                         "portee %.2f m, lettre minimale a cette profondeur %.3f m (lettre du panneau %.3f m)\n",
                         pr.panneau.nom.c_str(), profondeur, focale, vr51::TaillePixels(pr.mise.cellule, profondeur, focale),
                         vr51::kCellulePixelsMin, vr51::ProfondeurMaxLisible(pr.mise.cellule, focale),
                         vr51::HauteurLettreMinimale(profondeur, focale), pr.panneau.hauteurLettre);
        }
    }
    std::fprintf(stderr, "[Salle] capture %s : %s\n", chemin, ecrite ? "ecrite" : "ECHEC");
    Ferme(o);
    return ecrite ? 0 : 1;
}

int Relever(const char *fichier, const Reglages &g, const Piece &p) {
    Ouvert o;
    if (!Ouvre(o, g, p, nullptr, true)) return 1;
    const vr51::Corps corps = CorpsDeDepart(g, p.cotes);
    const EtatMain main;
    auto rien = [](const Vues &) {};
    const double periodeUs = g.cadence > 0 ? 1e6 / double(g.cadence) : 0.0;
    if (g.cadence > 0) std::fprintf(stderr, "[Salle] cadence imposee %d images/s, %d trames\n", g.cadence, g.trames);
    else std::fprintf(stderr, "[Salle] sans cadence imposee (images enchainees), %d trames\n", g.trames);
    std::fprintf(stderr, "[Salle] %d oeil(s) rendu(s), salle fixe %s\n", o.rendu.yeuxRendus,
                 o.rendu.fusion ? "fusionnee (D13)" : "boite par boite");
    struct Ligne {
        int trame;
        double gpuUs, cpuUs;
    };
    std::vector<Ligne> lignes;
    std::vector<double> ecarts;
    double depart = MaintenantUs() + 200000.0;
    int creneau = 0;
    int precedente = -1;
    int numeroPrecedent = -1;
    bool bien = true;
    for (int t = 0; t < kEchauffement + g.trames && bien; ++t) {
        if (t == kEchauffement) {
            depart = MaintenantUs() + periodeUs;
            creneau = 0;
        }
        AttendJusque(depart + double(creneau++) * periodeUs);
        if (precedente >= 0) {
            lignes[size_t(precedente)].gpuUs = LitLeTempsGpu(o.rendu, numeroPrecedent);
            bien = lignes[size_t(precedente)].gpuUs >= 0.0;
            precedente = -1;
        }
        float ecart = 0.f;
        const double a = MaintenantUs();
        const bool ok = UneTrame(o, corps, p, main, t, nullptr, &ecart, true, rien);
        const double b = MaintenantUs();
        if (!ok) {
            bien = false;
            break;
        }
        if (t >= kEchauffement) {
            lignes.push_back({t - kEchauffement + 1, 0.0, b - a});
            ecarts.push_back(double(ecart));
            precedente = int(lignes.size()) - 1;
            numeroPrecedent = t;
        }
    }
    if (precedente >= 0 && bien) {
        lignes[size_t(precedente)].gpuUs = LitLeTempsGpu(o.rendu, numeroPrecedent);
        bien = lignes[size_t(precedente)].gpuUs >= 0.0;
    }
    if (bien) {
        std::FILE *f = vr51::Ouvrir(fichier, "wb");   // "wb" : fins de ligne LF
        if (f == nullptr) {
            bien = false;
        } else {
            for (const Ligne &l : lignes) {
                std::fprintf(f, "trame : %d, gpu : %lld, cpu : %lld\n", l.trame, std::llround(l.gpuUs), std::llround(l.cpuUs));
            }
            std::fclose(f);
        }
    }
    if (bien) {
        std::vector<double> gpu, cpu;
        for (const Ligne &l : lignes) {
            gpu.push_back(l.gpuUs);
            cpu.push_back(l.cpuUs);
        }
        std::fprintf(stderr, "[Salle] %zu trames relevees dans %s\n", lignes.size(), fichier);
        std::fprintf(stderr, "[Salle] GPU : mediane %.3f ms, p95 %.3f ms\n", Percentile(gpu, 0.5) / 1000.0, Percentile(gpu, 0.95) / 1000.0);
        std::fprintf(stderr, "[Salle] CPU : mediane %.3f ms, p95 %.3f ms\n", Percentile(cpu, 0.5) / 1000.0, Percentile(cpu, 0.95) / 1000.0);
        std::fprintf(stderr, "[Salle] ecart des yeux lu dans les vues : %.5f m (demande %.5f m)\n", Percentile(ecarts, 0.5), double(g.ipd));
    } else {
        std::fprintf(stderr, "[Salle] ECHEC (mesure GPU invalide ou fichier non ecrit), recommencer\n");
    }
    Ferme(o);
    return bien ? 0 : 1;
}

// ------------------------------------------------------------------------------------------------
// Le coût de la stéréo (décision D12). Les conditions sont mesurées en alternance dans le même processus :
// la fréquence de la carte graphique intégrée dérive d'un passage à l'autre (jusqu'à 1,7 fois en S2), mais
// pas d'un bloc de douze trames à son voisin. L'ordre est inversé un tour sur deux pour que la dérive ne
// favorise pas toujours la même condition.
// ------------------------------------------------------------------------------------------------

struct Condition {
    const char *nom;
    int yeux;      // 1 ou 2 yeux dessinés
    bool rien;     // rien de soumis au moteur : ce que coûte une image vide
    bool fusion;   // salle fixe fusionnée (D13) ou boîte par boîte
};

struct Mesure {
    double gpu, cpu, soumission, graphe;   // microsecondes
};

// Une condition, une suite de trames : les premières (échauffement) ne sont pas gardées, le moteur refait ses
// caches quand la condition change. Faux si une trame échoue ou si une mesure GPU est inutilisable.
bool UnBloc(Ouvert &o, const vr51::Corps &corps, const Piece &p, const EtatMain &main, int echauffement, int trames,
            double periodeUs, int &numero, std::vector<Mesure> &mesures) {
    auto rien = [](const Vues &) {};
    const double depart = MaintenantUs() + periodeUs;
    for (int i = 0; i < echauffement + trames; ++i) {
        AttendJusque(depart + double(i) * periodeUs);
        const double a = MaintenantUs();
        const bool ok = UneTrame(o, corps, p, main, numero, nullptr, nullptr, true, rien);
        const double b = MaintenantUs();
        if (!ok) return false;
        const double gpu = LitLeTempsGpu(o.rendu, numero);
        ++numero;
        if (gpu < 0.0) return false;
        if (i >= echauffement) mesures.push_back({gpu, b - a, o.rendu.usSoumission, o.rendu.usGraphe});
    }
    return true;
}

std::vector<double> Colonne(const std::vector<Mesure> &m, double Mesure::*champ) {
    std::vector<double> v;
    v.reserve(m.size());
    for (const Mesure &x : m) v.push_back(x.*champ);
    return v;
}

int Cout(const char *fichier, const Reglages &g, const Piece &p) {
    Ouvert o;
    if (!Ouvre(o, g, p, nullptr, true)) return 1;
    const vr51::Corps corps = CorpsDeDepart(g, p.cotes);
    const EtatMain main;
    const Condition conditions[] = {{"stereo", 2, false, false},        {"mono", 1, false, false},
                                    {"stereo-vide", 2, true, false},    {"mono-vide", 1, true, false},
                                    {"stereo-fusion", 2, false, true},  {"mono-fusion", 1, false, true}};
    const int n = int(sizeof conditions / sizeof conditions[0]);
    const int echauffementBloc = 3;
    const double periodeUs = g.cadence > 0 ? 1e6 / double(g.cadence) : 0.0;
    std::fprintf(stderr, "[Salle] cout : %d conditions, %d tours, blocs de %d trames (+%d d'echauffement), %s\n", n, g.tours,
                 g.bloc, echauffementBloc, g.cadence > 0 ? "cadence imposee" : "images enchainees");
    if (g.cadence > 0) std::fprintf(stderr, "[Salle] cadence imposee %d images/s\n", g.cadence);

    // mesures[condition][tour]
    std::vector<std::vector<std::vector<Mesure>>> mesures(size_t(n), std::vector<std::vector<Mesure>>(size_t(g.tours)));
    int numero = 0;
    bool bien = true;
    {
        std::vector<Mesure> jetees;   // l'échauffement général : compilation des nuanceurs, caches
        o.rendu.yeuxRendus = 2;
        o.rendu.rien = false;
        o.rendu.fusion = false;
        bien = UnBloc(o, corps, p, main, kEchauffement, 0, periodeUs, numero, jetees);
    }
    for (int tour = 0; tour < g.tours && bien; ++tour) {
        for (int k = 0; k < n && bien; ++k) {
            const int c = (tour % 2 == 0) ? k : n - 1 - k;
            o.rendu.yeuxRendus = conditions[c].yeux;
            o.rendu.rien = conditions[c].rien;
            o.rendu.fusion = conditions[c].fusion;
            bien = UnBloc(o, corps, p, main, echauffementBloc, g.bloc, periodeUs, numero, mesures[size_t(c)][size_t(tour)]);
        }
        if (bien) std::fprintf(stderr, "[Salle] tour %d sur %d fait\n", tour + 1, g.tours);
    }
    if (bien) {
        std::FILE *f = vr51::Ouvrir(fichier, "wb");   // "wb" : fins de ligne LF
        if (f == nullptr) {
            bien = false;
        } else {
            for (int c = 0; c < n; ++c) {
                for (int tour = 0; tour < g.tours; ++tour) {
                    int trame = 0;
                    for (const Mesure &m : mesures[size_t(c)][size_t(tour)]) {
                        std::fprintf(f, "condition : %s, tour : %d, trame : %d, gpu : %lld, cpu : %lld, soumission : %lld, graphe : %lld\n",
                                     conditions[c].nom, tour + 1, ++trame, std::llround(m.gpu), std::llround(m.cpu),
                                     std::llround(m.soumission), std::llround(m.graphe));
                    }
                }
            }
            std::fclose(f);
        }
    }
    if (bien) {
        std::fprintf(stderr, "[Salle] resultats dans %s\n", fichier);
        std::vector<double> gpuMed(static_cast<size_t>(n));
        std::vector<double> cpuMed(static_cast<size_t>(n));
        for (int c = 0; c < n; ++c) {
            std::vector<Mesure> tout;
            for (const std::vector<Mesure> &t : mesures[size_t(c)]) tout.insert(tout.end(), t.begin(), t.end());
            const std::vector<double> gpu = Colonne(tout, &Mesure::gpu), cpu = Colonne(tout, &Mesure::cpu);
            gpuMed[size_t(c)] = Percentile(gpu, 0.5);
            cpuMed[size_t(c)] = Percentile(cpu, 0.5);
            std::fprintf(stderr, "[Salle] %-13s %zu trames : GPU mediane %7.3f ms (p95 %7.3f) ; CPU mediane %7.3f ms (p95 %7.3f) ; "
                         "soumission %6.3f ms ; graphe %6.3f ms ; GPU par tour :",
                         conditions[c].nom, tout.size(), gpuMed[size_t(c)] / 1000.0, Percentile(gpu, 0.95) / 1000.0,
                         cpuMed[size_t(c)] / 1000.0, Percentile(cpu, 0.95) / 1000.0,
                         Percentile(Colonne(tout, &Mesure::soumission), 0.5) / 1000.0,
                         Percentile(Colonne(tout, &Mesure::graphe), 0.5) / 1000.0);
            for (const std::vector<Mesure> &t : mesures[size_t(c)]) {
                std::fprintf(stderr, " %.2f", Percentile(Colonne(t, &Mesure::gpu), 0.5) / 1000.0);
            }
            std::fprintf(stderr, "\n");
        }
        // Les rapports, avec le nombre de tours où ils vont dans le même sens (comparaison deux à deux, au
        // sein d'un même tour : le bruit entre tours ne compte pas).
        auto tourParTour = [&](int a, int b, const char *nom, const char *unite) {
            int dansLeSens = 0;
            std::vector<double> rapports;
            for (int tour = 0; tour < g.tours; ++tour) {
                const double x = Percentile(Colonne(mesures[size_t(a)][size_t(tour)], &Mesure::gpu), 0.5);
                const double y = Percentile(Colonne(mesures[size_t(b)][size_t(tour)], &Mesure::gpu), 0.5);
                if (x > y) ++dansLeSens;
                if (y > 0.0) rapports.push_back(x / y);
            }
            std::fprintf(stderr, "[Salle] rapport %s : GPU %.3f ms contre %.3f ms, soit %.2f fois (+%.3f ms) ; "
                         "tour par tour : %s plus lent dans %d tours sur %d, rapport de %.2f a %.2f %s\n",
                         nom, gpuMed[size_t(a)] / 1000.0, gpuMed[size_t(b)] / 1000.0, gpuMed[size_t(a)] / gpuMed[size_t(b)],
                         (gpuMed[size_t(a)] - gpuMed[size_t(b)]) / 1000.0, conditions[a].nom, dansLeSens, g.tours,
                         rapports.empty() ? 0.0 : *std::min_element(rapports.begin(), rapports.end()),
                         rapports.empty() ? 0.0 : *std::max_element(rapports.begin(), rapports.end()), unite);
        };
        tourParTour(0, 1, "stereo / mono, scene entiere, salle boite par boite", "fois");
        tourParTour(2, 3, "stereo / mono, rien de dessine", "fois");
        tourParTour(4, 5, "stereo / mono, salle fusionnee", "fois");
        tourParTour(0, 2, "scene entiere / image vide, en stereo, boite par boite", "fois");
        tourParTour(4, 2, "scene entiere / image vide, en stereo, fusionnee", "fois");
        tourParTour(0, 4, "boite par boite / fusionnee, en stereo", "fois");
        tourParTour(1, 5, "boite par boite / fusionnee, en mono", "fois");
        std::fprintf(stderr, "[Salle] CPU stereo : %.3f ms boite par boite, %.3f ms fusionnee ; mono : %.3f ms contre %.3f ms\n",
                     cpuMed[0] / 1000.0, cpuMed[4] / 1000.0, cpuMed[1] / 1000.0, cpuMed[5] / 1000.0);
    } else {
        std::fprintf(stderr, "[Salle] ECHEC (trame refusee, mesure GPU invalide ou fichier non ecrit), recommencer\n");
    }
    Ferme(o);
    return bien ? 0 : 1;
}

std::string NomDe(const Piece &p, int i) { return i < 0 ? std::string("le sol") : p.objets[size_t(i)].fiche.nom; }

void DitLeRelache(const Piece &p, const vr51::Relache &r, std::FILE *journal) {
    if (r.objet < 0) return;
    const vr51::Pose &q = p.objets[size_t(r.objet)].pose;
    char ligne[400];
    std::snprintf(ligne, sizeof(ligne), "%s %s en (x %.3f, z %.3f), lacet %.1f deg, sur %s%s\n",
                  r.ramene ? "ramene (place interdite) :" : "pose :", p.objets[size_t(r.objet)].fiche.nom.c_str(), q.x, q.z,
                  q.lacetDeg, NomDe(p, r.support).c_str(), r.portes.empty() ? "" : " (avec ce qu'il porte)");
    std::fprintf(stderr, "[Salle] %s", ligne);
    if (journal != nullptr) std::fputs(ligne, journal);
}

int Jouer(const Reglages &g, Piece &p) {
    NkWindowConfig cfg;
    const std::string titre = "VR-51 : " + g.piece + " (souris, fleches, clic droit, J/L, Echap)";
    cfg.title = titre.c_str();
    cfg.width = g.fenetreL;
    cfg.height = g.fenetreH;
    cfg.centered = true;
    cfg.resizable = false;
    cfg.vsync = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        std::fprintf(stderr, "[Salle] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }
    Ouvert o;
    if (!Ouvre(o, g, p, &fenetre, false)) {
        Ferme(o);
        return 1;
    }
    vr51::Corps corps = CorpsDeDepart(g, p.cotes);
    const vr51::ReglagesDeplacement reglages;
    vr51::Manipulation manipulation;
    EtatMain main;
    bool saisirAvant = false;
    int sensAvant = 0;
    double avantUs = MaintenantUs();
    std::vector<double> durees;
    std::vector<uint8> pg, pd;
    bool enMarche = true;
    int trame = 0;
    // Le son placé : une voix en boucle par source de sons.csv, dont l'auditeur suit la tête à chaque image.
    vr51::SonPlace son;
    if (!p.sons.empty()) {
        std::string erreurSon;
        if (son.Ouvrir(false, erreurSon, g.hrtf) && son.Demarrer(p.sons, erreurSon)) {
            std::fprintf(stderr, "[Salle] son : %zu source(s), pilote %s, %d Hz\n", p.sons.size(), son.NomDuPilote(),
                         son.FrequenceEchantillonnage());
        } else {
            std::fprintf(stderr, "[Salle] son : %s (la salle se joue sans son)\n", erreurSon.c_str());
            son.Fermer();
        }
    }
    std::fprintf(stderr, "[Salle] souris : regarder ; fleches : avancer, reculer, tourner de 30 degres ; clic droit tenu :\n"
                         "        saisir et deplacer ; J et L : pivoter l'objet tenu ; Echap ou fermer la fenetre : quitter\n");
    while (enMarche && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) enMarche = false;
        }
        if (NkInput.IsKeyDown(NkKey::NK_ESCAPE)) enMarche = false;
        NkXrEvent xe;
        while (o.session->PollEvent(xe)) {
            if (xe.type == NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                (xe.state == NkXrSessionState::NK_XR_STATE_STOPPING || xe.state == NkXrSessionState::NK_XR_STATE_EXITING)) {
                enMarche = false;
            }
        }
        if (!enMarche) break;

        const double maintenant = MaintenantUs();
        const double dt = std::min(0.1, (maintenant - avantUs) / 1e6);
        avantUs = maintenant;
        const bool derniere = g.trames > 0 && trame + 1 >= g.trames && !g.capture.empty();
        if (derniere) {
            pg.resize(size_t(o.rendu.largeur) * o.rendu.hauteur * 4);
            pd.resize(pg.size());
        }
        uint8 *pixels[2] = {derniere ? pg.data() : nullptr, derniere ? pd.data() : nullptr};

        auto miseAJour = [&](const Vues &v) {
            o.session->SyncActions();
            NkXrActionStateVec2 deplacer;
            NkXrActionStateVec2 pivoter;
            NkXrActionStateBool saisir;
            o.session->GetActionStateVec2(o.actions.deplacer, deplacer);
            o.session->GetActionStateVec2(o.actions.pivoter, pivoter);
            o.session->GetActionStateBool(o.actions.saisir, saisir);

            // Le déplacement : flèches haut et bas en continu, un pas de rotation par appui à gauche
            // ou à droite (pas de répétition en restant appuyé).
            const vr51::Vec3 tete = TeteStage(v);
            const vr51::Vec3 regard = vr51::DirectionVersLaPiece(corps, V(NkXrForward(v.stage[0].orientation)));
            corps = vr51::Avancer(corps, tete, regard, double(deplacer.current.y), dt, p.cotes, reglages);
            const int sens = deplacer.current.x <= -0.5f ? +1 : (deplacer.current.x >= 0.5f ? -1 : 0);
            if (sens != 0 && sens != sensAvant) {
                corps = vr51::Tourner(corps, tete, sens, reglages);
                std::fprintf(stderr, "[Salle] tourne de %+.0f degres\n", sens * reglages.pasRotationDeg);
            }
            sensAvant = sens;

            // L'auditeur : la tête, dans la pièce, avec son regard (après le déplacement de cette image).
            if (son.EstOuvert()) {
                son.PlacerAuditeur(vr51::VersLaPiece(corps, tete),
                                   vr51::DirectionVersLaPiece(corps, V(NkXrForward(v.stage[0].orientation))),
                                   vr51::DirectionVersLaPiece(corps, V(NkXrUp(v.stage[0].orientation))));
            }

            // La main : sa pose de visée, du STAGE vers la pièce.
            NkXrPose visee;
            main.rayon = o.session->LocateActionPose(o.actions.viser, NkXrSpace(NkXrSpaceType::NK_XR_SPACE_STAGE), v.instant, visee);
            if (main.rayon) {
                main.origine = vr51::VersLaPiece(corps, V(visee.position));
                const vr51::Vec3 d = vr51::DirectionVersLaPiece(corps, V(NkXrForward(visee.orientation)));
                if (saisir.current && !saisirAvant) {
                    const int pris = manipulation.Saisir(p.objets, main.origine, d);
                    if (pris >= 0) {
                        std::string avec;
                        for (int k : manipulation.Portes()) avec += " " + p.objets[size_t(k)].fiche.nom;
                        std::fprintf(stderr, "[Salle] saisi : %s%s%s\n", p.objets[size_t(pris)].fiche.nom.c_str(),
                                     avec.empty() ? "" : ", avec", avec.c_str());
                    }
                }
                if (manipulation.Tenu() >= 0) {
                    const double pivot = -double(pivoter.current.x) * kPivotDegParSeconde * dt;   // L : vers la droite
                    manipulation.Suivre(p.objets, main.origine, d, pivot, p.cotes);
                }
                if (!saisir.current && saisirAvant) DitLeRelache(p, manipulation.Relacher(p.objets), nullptr);
                double t = 0.0;
                const int vise = vr51::Viser(p.objets, main.origine, d, vr51::Manipulation::kPortee, t);
                main.surUnObjet = vise >= 0;
                main.bout = main.origine + d * (vise >= 0 ? t : 2.0);
            } else if (!saisir.current && saisirAvant) {
                DitLeRelache(p, manipulation.Relacher(p.objets), nullptr);
            }
            saisirAvant = saisir.current;
            main.tenu = manipulation.Tenu();
            main.tenuValide = manipulation.PoseValide();
            main.portes = manipulation.Portes();
        };
        const double a = MaintenantUs();
        UneTrame(o, corps, p, main, trame, pixels, nullptr, false, miseAJour);
        durees.push_back((MaintenantUs() - a) / 1000.0);
        if (durees.size() == 120) {
            std::fprintf(stderr, "[Salle] temps d'une trame (CPU, rendu compris) sur les 120 dernieres : mediane %.1f ms, p95 %.1f ms\n",
                         Percentile(durees, 0.5), Percentile(durees, 0.95));
            durees.clear();
        }
        if (derniere) {
            const bool ok = Ecrire(g.capture.c_str(), o.rendu, pg.data(), pd.data());
            std::fprintf(stderr, "[Salle] capture %s : %s\n", g.capture.c_str(), ok ? "ecrite" : "ECHEC");
        }
        ++trame;
        if (g.trames > 0 && trame >= g.trames) enMarche = false;
    }
    if (manipulation.Tenu() >= 0) DitLeRelache(p, manipulation.Relacher(p.objets), nullptr);
    son.Fermer();
    std::fprintf(stderr, "[Salle] fin apres %d trames\n", trame);
    Ferme(o);
    return 0;
}

// ------------------------------------------------------------------------------------------------
// La vérification de la décision D1. La manette virtuelle lira les déplacements bruts de la souris,
// que le simulateur lit déjà pour tourner la tête (NkXrSimulatorBackend.cpp s'abonne à
// NkMouseRawEvent). Les deux lecteurs reçoivent-ils les mêmes déplacements ? Le programme s'envoie
// des déplacements connus par SendInput, seulement tant que sa propre fenêtre est au premier plan
// (sinon ils iraient à une autre application), puis compare les trois nombres.
// ------------------------------------------------------------------------------------------------

const double kSensibiliteSimulateurRad = 0.0025;   // kMouseSensitivityRad de NkXrSimulatorBackend.cpp

bool NotreFenetreEstDevant() {
    const HWND devant = GetForegroundWindow();
    DWORD processus = 0;
    if (devant != nullptr) GetWindowThreadProcessId(devant, &processus);
    return devant != nullptr && processus == GetCurrentProcessId();
}

void EnvoieUnDeplacement(LONG dx, LONG dy) {
    INPUT entree{};
    entree.type = INPUT_MOUSE;
    entree.mi.dx = dx;
    entree.mi.dy = dy;
    entree.mi.dwFlags = MOUSEEVENTF_MOVE;   // relatif : le pilote de souris le voit comme un vrai mouvement
    SendInput(1, &entree, sizeof(INPUT));
}

struct Regard {
    double lacetDeg = 0.0;
    double tangageDeg = 0.0;
};

Regard RegardDansLeStage(const Vues &v) {
    const vr51::Vec3 d = V(NkXrForward(v.stage[0].orientation));
    Regard r;
    r.lacetDeg = vr51::LacetDe(d);
    r.tangageDeg = vr51::Degres(std::asin(std::max(-1.0, std::min(1.0, d.y / std::max(1e-12, vr51::Longueur(d))))));
    return r;
}

int VerifierLaSouris(const Reglages &g, const Piece &p) {
    NkWindowConfig cfg;
    cfg.title = "VR-51 : verification de la souris brute (D1), ne pas toucher la souris";
    cfg.width = g.fenetreL;
    cfg.height = g.fenetreH;
    cfg.centered = true;
    cfg.resizable = false;
    cfg.vsync = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        std::fprintf(stderr, "[Salle] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }
    Ouvert o;
    if (!Ouvre(o, g, p, &fenetre, false)) {
        Ferme(o);
        return 1;
    }
    const vr51::Corps corps = CorpsDeDepart(g, p.cotes);
    const EtatMain main;

    // Le lecteur de l'application : exactement ce que fera la manette virtuelle.
    bool compter = false;
    long recuX = 0, recuY = 0;
    int evenementsRecus = 0;
    auto garde = NkEvents().AddEventCallbackGuard<NkMouseRawEvent>([&](NkMouseRawEvent *e) {
        if (!compter) return;
        recuX += e->GetDeltaX();
        recuY += e->GetDeltaY();
        ++evenementsRecus;
    });

    const int kEnvois = 40;
    const LONG kDx = 6, kDy = 2;   // 240 et 80 comptes en tout : environ 34 et 11 degrés de tête attendus
    const int kAttente = 10;       // trames avant et après les envois (une trame suffit à tout livrer)
    POINT curseur{};
    const bool curseurLu = GetCursorPos(&curseur) != 0;
    int trameFocus = -1, envoyes = 0, trame = 0;
    bool perdu = false, enMarche = true;
    Regard debut, fin, courant;
    // Large : sur la machine A, une trame en fenêtre prend environ 120 ms, parfois bien plus.
    const double limiteUs = MaintenantUs() + 120e6;
    while (enMarche && fenetre.IsOpen() && MaintenantUs() < limiteUs) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) enMarche = false;
        }
        NkXrEvent xe;
        while (o.session->PollEvent(xe)) {
        }
        if (!enMarche) break;
        // Le simulateur n'applique la souris qu'avec le focus (le contrat des entrées d'OpenXR).
        const bool focus = o.session->GetState() == NkXrSessionState::NK_XR_STATE_FOCUSED;
        if (focus && trameFocus < 0) trameFocus = trame;
        bool vu = false;
        UneTrame(o, corps, p, main, trame, nullptr, nullptr, false, [&](const Vues &v) {
            courant = RegardDansLeStage(v);
            vu = true;
        });
        const int depuis = trameFocus < 0 ? -1 : trame - trameFocus;
        if (vu && depuis == kAttente) {
            if (!NotreFenetreEstDevant()) {
                perdu = true;
                break;
            }
            debut = courant;
            compter = true;
        }
        if (compter && envoyes < kEnvois && depuis > kAttente) {
            if (!NotreFenetreEstDevant()) {
                perdu = true;
                break;
            }
            EnvoieUnDeplacement(kDx, kDy);
            ++envoyes;
        }
        if (vu && envoyes == kEnvois && depuis >= kAttente + kEnvois + kAttente) {
            fin = courant;
            break;
        }
        ++trame;
    }
    compter = false;
    if (curseurLu) SetCursorPos(curseur.x, curseur.y);   // le curseur revient où il était

    int code = 0;
    if (perdu || envoyes < kEnvois) {
        std::fprintf(stderr, "[Salle] NON VERIFIE : %s (%d envois sur %d). Relancer sans toucher a la souris ni changer de fenetre.\n",
                     perdu ? "la fenetre n'etait pas au premier plan" : (trameFocus < 0 ? "la session n'a jamais eu le focus" : "temps depasse"),
                     envoyes, kEnvois);
        code = 2;
    } else {
        const long envoyeX = long(kEnvois) * kDx, envoyeY = long(kEnvois) * kDy;
        const double tourneLacet = vr51::AngleNormal(fin.lacetDeg - debut.lacetDeg);
        const double tourneTangage = fin.tangageDeg - debut.tangageDeg;
        // Ce que la tête aurait dû tourner si le simulateur a reçu ce que l'application a reçu.
        const double attenduLacet = -vr51::Degres(double(recuX) * kSensibiliteSimulateurRad);
        const double attenduTangage = -vr51::Degres(double(recuY) * kSensibiliteSimulateurRad);
        std::fprintf(stderr, "[Salle] envoye par SendInput : %ld, %ld comptes en %d deplacements\n", envoyeX, envoyeY, kEnvois);
        std::fprintf(stderr, "[Salle] recu par l'application (NkMouseRawEvent) : %ld, %ld comptes en %d evenements\n", recuX,
                     recuY, evenementsRecus);
        std::fprintf(stderr, "[Salle] tete du simulateur : lacet %+.3f deg, tangage %+.3f deg\n", tourneLacet, tourneTangage);
        std::fprintf(stderr, "[Salle] attendu d'apres ce que l'application a recu (0,0025 rad par compte) : lacet %+.3f deg, tangage %+.3f deg\n",
                     attenduLacet, attenduTangage);
        const bool memeRecu = recuX == envoyeX && recuY == envoyeY;
        const bool memeTete = std::fabs(tourneLacet - attenduLacet) < 0.1 && std::fabs(tourneTangage - attenduTangage) < 0.1;
        std::fprintf(stderr, "[Salle] l'application a recu ce qui a ete envoye : %s\n", memeRecu ? "oui" : "NON");
        std::fprintf(stderr, "[Salle] le simulateur a tourne la tete d'autant (a 0,1 deg pres) : %s\n", memeTete ? "oui" : "NON");
        if (memeRecu && memeTete) {
            std::fprintf(stderr, "[Salle] D1 : l'application lit la souris brute en meme temps que le simulateur ; la tete tourne aussi pendant le trace\n");
        } else {
            code = 1;
        }
    }
    Ferme(o);
    return code;
}

// ------------------------------------------------------------------------------------------------
// Le scénario : la même pièce, la même saisie et le même déplacement que le jeu ; seule la main est
// pilotée par le programme au lieu de la souris (son rayon part d'au-dessus de l'objet).
// ------------------------------------------------------------------------------------------------

void Journal(std::FILE *f, const char *format, ...) __attribute__((format(printf, 2, 3)));
void Journal(std::FILE *f, const char *format, ...) {
    char ligne[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(ligne, sizeof(ligne), format, args);
    va_end(args);
    std::fputs(ligne, f);
    std::fputs(ligne, stderr);
}

// Un point du dessus de l'objet `i` qu'un rayon venu d'en haut touche en premier (pas un objet posé
// dessus) ; rend false s'il n'y en a pas.
bool PointDePrise(const Piece &p, int i, const vr51::Vec3 &main, vr51::Vec3 &point) {
    const vr51::Objet &o = p.objets[size_t(i)];
    for (int a = 0; a <= 4; ++a) {
        for (int b = 0; b <= 4; ++b) {
            // Fractions de la longueur et de la largeur : 0, -0,2, +0,2, -0,4, +0,4.
            const double u = (a % 2 == 0 ? 1 : -1) * ((a + 1) / 2) * 0.2;
            const double w = (b % 2 == 0 ? 1 : -1) * ((b + 1) / 2) * 0.2;
            const vr51::Vec3 local = vr51::TournerLacet({u * o.fiche.longueur, 0.0, w * o.fiche.largeur}, o.pose.lacetDeg);
            const vr51::Vec3 cible = {o.pose.x + local.x, o.pose.y + o.fiche.hauteur, o.pose.z + local.z};
            double t = 0.0;
            if (vr51::Viser(p.objets, main, cible - main, vr51::Manipulation::kPortee, t) == i) {
                point = cible;
                return true;
            }
        }
    }
    return false;
}

int Scenario(const char *cheminJournal, const Reglages &g, Piece &p) {
    std::FILE *f = vr51::Ouvrir(cheminJournal, "wb");
    if (f == nullptr) {
        std::fprintf(stderr, "[Salle] journal impossible a ecrire : %s\n", cheminJournal);
        return 1;
    }
    Ouvert o;
    const bool rendu = !g.avant.empty() || !g.apres.empty();
    if (rendu && !Ouvre(o, g, p, nullptr, false)) {
        std::fclose(f);
        return 1;
    }
    Journal(f, "# Scenario du jalon S2 : saisir, deplacer et poser chaque objet, puis se deplacer.\n");
    Journal(f, "# La main est pilotee par le programme (dans le mode jouer, c'est la souris) ;\n");
    Journal(f, "# la saisie, la pose et le deplacement sont le code du jeu (src/interaction).\n");
    Journal(f, "donnees : %s\n", g.piece.c_str());
    Journal(f, "piece : longueur %.3f, largeur %.3f, hauteur %.3f m ; %zu objets\n", p.cotes.longueur, p.cotes.largeur,
            p.cotes.hauteur, p.objets.size());
    for (const vr51::Objet &ob : p.objets) {
        Journal(f, "objet : %s (%s), %.3f x %.3f x %.3f m, en (x %.3f, y %.3f, z %.3f), lacet %.1f deg\n", ob.fiche.nom.c_str(),
                ob.fiche.forme.c_str(), ob.fiche.longueur, ob.fiche.largeur, ob.fiche.hauteur, ob.pose.x, ob.pose.y, ob.pose.z,
                ob.pose.lacetDeg);
    }
    const vr51::Corps corpsVue = CorpsDeDepart(g, p.cotes);
    auto capture = [&](const std::string &chemin) {
        if (chemin.empty()) return;
        std::vector<uint8> pg(size_t(o.rendu.largeur) * o.rendu.hauteur * 4);
        std::vector<uint8> pd(pg.size());
        uint8 *pixels[2] = {pg.data(), pd.data()};
        const EtatMain rien;
        auto aucune = [](const Vues &) {};
        bool ok = false;
        for (int t = 0; t <= kEchauffement && !ok; ++t) {
            const bool derniere = t == kEchauffement;
            ok = UneTrame(o, corpsVue, p, rien, t, derniere ? pixels : nullptr, nullptr, false, aucune) && derniere;
        }
        ok = ok && Ecrire(chemin.c_str(), o.rendu, pg.data(), pd.data());
        Journal(f, "capture : %s %s\n", chemin.c_str(), ok ? "ecrite" : "ECHEC");
    };
    capture(g.avant);

    // ---- Chaque objet : saisi, déplacé de 60 cm (ou 30) vers une place libre, posé. ----
    int poses = 0;
    vr51::Manipulation main;
    const double directions[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7071, 0.7071}, {-0.7071, 0.7071}, {0.7071, -0.7071}, {-0.7071, -0.7071}};
    int demandes = 0;
    const std::string choisis = "," + g.seuls + ",";
    for (int i = 0; i < int(p.objets.size()); ++i) {
        const vr51::Objet avant = p.objets[size_t(i)];
        // --seuls : dans une salle pleine, on ne saisit que les objets cités ; les autres restent des obstacles.
        if (!g.seuls.empty() && choisis.find("," + avant.fiche.nom + ",") == std::string::npos) continue;
        ++demandes;
        // La main au-dessus et en avant de l'objet, côté +z (là où l'on se tient en regardant vers -z).
        const vr51::Vec3 mainPos = {avant.pose.x, avant.pose.y + avant.fiche.hauteur + 0.85, avant.pose.z + 0.6};
        vr51::Vec3 prise;
        if (!PointDePrise(p, i, mainPos, prise)) {
            Journal(f, "objet %s : aucun point de son dessus n'est visible d'au-dessus, saute\n", avant.fiche.nom.c_str());
            continue;
        }
        // Une destination libre : on essaie sur une copie de la pièce, comme on regarde avant de poser.
        bool trouve = false;
        double dx = 0.0, dz = 0.0;
        for (double pas : {0.6, 0.3}) {
            for (const auto &dir : directions) {
                std::vector<vr51::Objet> essai = p.objets;
                vr51::Manipulation m;
                if (m.Saisir(essai, mainPos, prise - mainPos) != i) continue;
                const vr51::Vec3 cible = {prise.x + dir[0] * pas, prise.y, prise.z + dir[1] * pas};
                m.Suivre(essai, mainPos, cible - mainPos, 0.0, p.cotes);
                const vr51::Relache r = m.Relacher(essai);
                const double bougeX = essai[size_t(i)].pose.x - avant.pose.x;
                const double bougeZ = essai[size_t(i)].pose.z - avant.pose.z;
                if (!r.ramene && std::fabs(bougeX - dir[0] * pas) < 1e-6 && std::fabs(bougeZ - dir[1] * pas) < 1e-6) {
                    trouve = true;
                    dx = dir[0] * pas;
                    dz = dir[1] * pas;
                    break;
                }
            }
            if (trouve) break;
        }
        if (!trouve) {
            Journal(f, "objet %s : aucune place libre a 30 ou 60 cm, laisse en place\n", avant.fiche.nom.c_str());
            continue;
        }
        // Pour de bon, en 36 trames (une demi-seconde à 72 images par seconde).
        const int saisi = main.Saisir(p.objets, mainPos, prise - mainPos);
        Journal(f, "saisi : %s (rayon vers x %.3f, y %.3f, z %.3f)%s\n", p.objets[size_t(saisi)].fiche.nom.c_str(), prise.x,
                prise.y, prise.z, main.Portes().empty() ? "" : ", avec ce qui est pose dessus");
        for (int k = 1; k <= 36; ++k) {
            const double s = double(k) / 36.0;
            const vr51::Vec3 cible = {prise.x + dx * s, prise.y, prise.z + dz * s};
            main.Suivre(p.objets, mainPos, cible - mainPos, 0.0, p.cotes);
        }
        const vr51::Relache r = main.Relacher(p.objets);
        DitLeRelache(p, r, f);
        const vr51::Pose &q = p.objets[size_t(i)].pose;
        Journal(f, "  deplacement mesure : %.3f m (demande %.3f m)\n", std::hypot(q.x - avant.pose.x, q.z - avant.pose.z),
                std::hypot(dx, dz));
        if (!r.ramene) ++poses;
    }
    std::string erreur;
    const bool possible = vr51::VerifierArrangement(p.objets, p.cotes, erreur);
    Journal(f, "objets saisis, deplaces et poses : %d sur %d ; disposition finale %s%s\n", poses, demandes,
            possible ? "possible" : "IMPOSSIBLE : ", possible ? "" : erreur.c_str());

    // ---- Le déplacement aux flèches, à 72 images par seconde. ----
    const vr51::ReglagesDeplacement reglages;
    const vr51::Vec3 tete = {0.0, double(g.yeux), 0.0};
    const vr51::Vec3 devant = {0.0, 0.0, -1.0};
    vr51::Corps corps = vr51::PoserLaTete(tete, p.cotes.largeur / 2, -p.cotes.longueur / 2, 0.0);
    auto ou = [&](const char *quoi) {
        const vr51::Vec3 t = vr51::VersLaPiece(corps, tete);
        Journal(f, "%s : tete en (x %.3f, z %.3f), lacet %.1f deg\n", quoi, t.x, t.z, corps.lacetDeg);
    };
    auto marche = [&](double avance, double secondes) {
        for (int k = 0; k < int(std::lround(secondes * 72)); ++k) {
            corps = vr51::Avancer(corps, tete, vr51::DirectionVersLaPiece(corps, devant), avance, 1.0 / 72, p.cotes, reglages);
        }
    };
    ou("depart (milieu de la piece)");
    marche(1.0, 1.0);
    ou("fleche haut 1 s");
    marche(-1.0, 0.5);
    ou("fleche bas 0,5 s");
    corps = vr51::Tourner(corps, tete, +1, reglages);
    ou("fleche gauche (un appui)");
    corps = vr51::Tourner(corps, tete, -1, reglages);
    corps = vr51::Tourner(corps, tete, -1, reglages);
    ou("fleche droite (deux appuis)");
    corps = vr51::Tourner(corps, tete, +1, reglages);
    marche(1.0, 20.0);
    ou("fleche haut 20 s, vers le mur avant");
    Journal(f, "  le mur avant est a z = %.3f : la tete s'arrete a %.2f m de lui\n", -p.cotes.longueur, reglages.marge);

    capture(g.apres);
    if (!g.sortie.empty()) {
        std::FILE *s = vr51::Ouvrir(g.sortie, "wb");
        if (s != nullptr) {
            std::fprintf(s, "nom,x_m,y_m,z_m,lacet_deg\n# disposition laissee par le scenario du jalon S2\n");
            for (const vr51::Objet &ob : p.objets) {
                std::fprintf(s, "%s,%.3f,%.3f,%.3f,%.1f\n", ob.fiche.nom.c_str(), ob.pose.x, ob.pose.y, ob.pose.z, ob.pose.lacetDeg);
            }
            std::fclose(s);
            Journal(f, "disposition finale ecrite : %s\n", g.sortie.c_str());
        }
    }
    std::fclose(f);
    if (rendu) Ferme(o);
    return (possible && demandes > 0 && poses == demandes) ? 0 : 1;
}

// ------------------------------------------------------------------------------------------------
// Le son placé, mesuré sans haut-parleur. Le moteur audio du kit rend le mélange d'une source dans un
// tampon (sortie nulle, RenderToBuffer) ; le programme déplace l'auditeur autour d'elle et compare, pour
// chaque position, les niveaux gauche et droit mesurés à ceux que prévoit le modèle (son.hpp).
// Le modèle est écrit à part, avant la mesure : un écart est un constat sur l'un des deux, pas un réglage.
// ------------------------------------------------------------------------------------------------

struct PoseSon {
    const char *famille;
    vr51::Vec3 position;
    double lacetDeg;
};

int Son(const char *chemin, const Reglages &g, const Piece &p) {
    if (p.sons.empty()) {
        std::fprintf(stderr, "[Salle] aucun son dans cette piece : sons.csv est absent de %s\n", g.piece.c_str());
        return 2;
    }
    const vr51::Source *choisie = &p.sons[0];
    if (!g.source.empty()) {
        choisie = nullptr;
        for (const vr51::Source &s : p.sons) {
            if (s.nom == g.source) choisie = &s;
        }
        if (choisie == nullptr) {
            std::fprintf(stderr, "[Salle] la source « %s » n'est pas dans sons.csv\n", g.source.c_str());
            return 2;
        }
    }
    const vr51::Source src = *choisie;
    std::FILE *f = vr51::Ouvrir(chemin, "wb");
    if (f == nullptr) {
        std::fprintf(stderr, "[Salle] journal illisible : %s\n", chemin);
        return 1;
    }
    vr51::SonPlace son;
    std::string erreur;
    if (!son.Ouvrir(true, erreur, g.hrtf) || !son.Demarrer({src}, erreur)) {
        std::fprintf(stderr, "[Salle] son : %s\n", erreur.c_str());
        std::fclose(f);
        return 1;
    }
    Journal(f, "moteur audio : pilote %s, %d Hz, rendu hors ligne\n", son.NomDuPilote(), son.FrequenceEchantillonnage());
    Journal(f, "filtre de tete (HRTF) : %s\n",
            son.Filtre() == vr51::SonPlace::FiltreDeTete::Aucun
                ? "non"
                : (son.Filtre() == vr51::SonPlace::FiltreDeTete::Moteur
                       ? "oui, jeu synthetique du moteur (tete spherique, 128 echantillons, 36 azimuts, 9 elevations), tel quel"
                       : "oui, meme jeu, avec les sources placees dans le repere de la tete (D15)"));
    Journal(f, "source %s en (x %.3f, y %.3f, z %.3f) : ton %.1f Hz, rythme %.1f par seconde, volume %.2f, distances %.2f a %.2f m\n",
            src.nom.c_str(), src.x, src.y, src.z, src.frequence, src.rythme, src.volume, src.distanceMin, src.distanceMax);

    // Les positions de l'auditeur, toutes à la hauteur des yeux. Famille 1 : face à la source, de plus en
    // plus loin (jusqu'au-delà de la distance maximale). Famille 2 : à 2 m, le regard tourné de tous les
    // côtés. Famille 3 : à 2 m, en tournant autour de la source sans changer de regard.
    const double yeux = double(g.yeux);
    const vr51::Vec3 pied{src.x, yeux, src.z};
    std::vector<PoseSon> poses;
    const double distances[] = {0.5, 1.0, 2.0, 3.0, 4.0, 6.0, 8.0, 12.0};
    for (double d : distances) poses.push_back({"distance", pied + vr51::Vec3{0.0, 0.0, d}, 0.0});
    poses.push_back({"distance", pied + vr51::Vec3{0.0, 0.0, src.distanceMax + 1.0}, 0.0});
    const double lacets[] = {-150.0, -120.0, -90.0, -45.0, 0.0, 45.0, 90.0, 120.0, 150.0};
    for (double l : lacets) poses.push_back({"regard", pied + vr51::Vec3{0.0, 0.0, 2.0}, l});
    const double tours[] = {-135.0, -90.0, -45.0, 45.0, 90.0, 135.0};
    for (double t : tours) {
        poses.push_back({"autour", pied + vr51::Vec3{2.0 * std::sin(vr51::Radians(t)), 0.0, 2.0 * std::cos(vr51::Radians(t))}, 0.0});
    }

    // La référence : face à la source, à 2 m. Le niveau absolu du moteur dépend de choses que le modèle ne
    // connaît pas (le volume de la voix, l'amplitude du ton) : on le ramène à ce niveau-là.
    double rg = 0.0, rd = 0.0;
    std::vector<double> fenetres;
    son.PlacerAuditeur(pied + vr51::Vec3{0.0, 0.0, 2.0}, {0.0, 0.0, -1.0}, {0.0, 1.0, 0.0});
    if (!son.Mesurer(rg, rd, &fenetres)) {
        Journal(f, "ECHEC : le moteur n'a rien rendu\n");
        son.Fermer();
        std::fclose(f);
        return 1;
    }
    const vr51::Niveaux refAttendu = vr51::NiveauxAttendus(pied + vr51::Vec3{0.0, 0.0, 2.0}, 0.0, src);
    const double echelle = std::sqrt(rg * rg + rd * rd) / vr51::NiveauGlobal(refAttendu);
    double fmin = 1e30, fmax = 0.0;
    for (double w : fenetres) {
        fmin = std::min(fmin, w);
        fmax = std::max(fmax, w);
    }
    Journal(f, "reference (a 2 m, face a la source) : gauche %.5f, droite %.5f ; echelle moteur/modele %.5f\n", rg, rd, echelle);
    Journal(f, "pulsation : sur %zu fenetres de 50 ms, niveau de %.5f a %.5f (%s)\n", fenetres.size(), fmin, fmax,
            src.rythme > 0.0 ? (fmax > 0.0 && fmin < 0.5 * fmax ? "le son pulse" : "LE SON NE PULSE PAS") : "son continu");
    // Deux mesures de la même position : la répétabilité de la mesure elle-même.
    double rg2 = 0.0, rd2 = 0.0;
    son.Mesurer(rg2, rd2);
    Journal(f, "repetabilite : deuxieme mesure de la reference, gauche %.5f, droite %.5f (ecart %.3f %%)\n", rg2, rd2,
            100.0 * std::fabs(std::sqrt(rg2 * rg2 + rd2 * rd2) - std::sqrt(rg * rg + rd * rd)) / std::sqrt(rg * rg + rd * rd));

    Journal(f, "%-9s %7s %8s  %9s %9s  %9s %9s  %8s %8s  %8s %6s\n", "famille", "dist m", "azim deg", "att. G", "att. D", "mes. G",
            "mes. D", "niveau %", "angle deg", "retard", "corr");
    struct Resultat {
        double mg, md;
        int retard;
        double correlation;
    };
    std::vector<Resultat> resultats;
    double pireNiveau = 0.0, pireAngle = 0.0;
    int silencesOk = 0, silences = 0;
    int cotesJustes = 0, cotes = 0;
    double dernierNiveau = 1e30;   // le niveau de la distance précédente (famille « distance »)
    bool decroit = true;
    for (const PoseSon &q : poses) {
        const vr51::Vec3 avant{-std::sin(vr51::Radians(q.lacetDeg)), 0.0, -std::cos(vr51::Radians(q.lacetDeg))};
        son.PlacerAuditeur(q.position, avant, {0.0, 1.0, 0.0});
        double mg = 0.0, md = 0.0, correlation = 0.0;
        int retard = 0;
        if (!son.Mesurer(mg, md, nullptr, &retard, &correlation)) continue;
        resultats.push_back({mg, md, retard, correlation});
        const vr51::Niveaux att = vr51::NiveauxAttendus(q.position, q.lacetDeg, src);
        const double ag = att.gauche * echelle, ad = att.droite * echelle;
        const double distance = vr51::Longueur(vr51::Vec3{src.x, src.y, src.z} - q.position);
        const double azimut = vr51::Azimut(q.position, q.lacetDeg, {src.x, src.y, src.z});
        const double glob = std::sqrt(mg * mg + md * md), globAtt = std::sqrt(ag * ag + ad * ad);
        char niveau[24] = "-", angle[24] = "-";
        if (globAtt > 0.0) {
            const double e = 100.0 * (glob / globAtt - 1.0);
            std::snprintf(niveau, sizeof niveau, "%+.1f", e);
            pireNiveau = std::max(pireNiveau, std::fabs(e));
            const double a = vr51::Degres(std::atan2(md, mg)) - vr51::Degres(std::atan2(ad, ag));
            std::snprintf(angle, sizeof angle, "%+.1f", a);
            pireAngle = std::max(pireAngle, std::fabs(a));
        } else {
            ++silences;
            if (glob < 0.002 * echelle) ++silencesOk;
        }
        // Le côté : quand le modèle met le son plus d'un côté que de l'autre, le moteur le met-il du même côté ?
        if (globAtt > 0.0 && std::fabs(ad - ag) > 0.05 * globAtt) {
            ++cotes;
            if ((md - mg) * (ad - ag) > 0.0) ++cotesJustes;
        }
        // La distance : le niveau ne doit jamais remonter quand on s'éloigne (famille « distance »).
        if (std::strcmp(q.famille, "distance") == 0) {
            if (glob > dernierNiveau * 1.001) decroit = false;
            dernierNiveau = glob;
        }
        Journal(f, "%-9s %7.2f %8.1f  %9.5f %9.5f  %9.5f %9.5f  %8s %8s  %8d %6.3f\n", q.famille, distance, azimut, ag, ad, mg, md,
                niveau, angle, retard, correlation);
    }
    Journal(f, "cote juste : %d positions sur %d ; niveau qui ne remonte jamais quand on s'eloigne : %s ; "
               "silence au-dela de la distance maximale : %d sur %d\n",
            cotesJustes, cotes, decroit ? "oui" : "NON", silencesOk, silences);
    Journal(f, "pire ecart de niveau %.1f %% ; pire ecart d'angle gauche/droite %.1f degres\n", pireNiveau, pireAngle);
    // Devant et derrière : à 2 m, quatre positions symétriques deux à deux par rapport à la ligne des oreilles
    // (la source à 45 degrés devant et à 135 degrés derrière, du même côté). Les six dernières poses sont les
    // « autour » de tours[] = -135, -90, -45, 45, 90, 135 ; le regard reste vers l'avant (-z). L'azimut de la
    // source vu de l'auditeur est l'opposé du tour : le tour de 45 met la source à -45 (devant à gauche), celui
    // de 135 à -135 (derrière à gauche) ; le tour de -135 la met à +135 et celui de -45 à +45 (à droite).
    if (resultats.size() >= 6 && poses.size() >= 6 && std::strcmp(poses[poses.size() - 1].famille, "autour") == 0) {
        const size_t n0 = resultats.size() - 6;
        const struct {
            const char *nom;
            size_t devant, derriere;
        } paires[2] = {{"source a gauche (azimuts -45 et -135)", n0 + 3, n0 + 5}, {"source a droite (azimuts 45 et 135)", n0 + 2, n0 + 0}};
        for (const auto &pr : paires) {
            const Resultat &a = resultats[pr.devant], &b = resultats[pr.derriere];
            const double ga = std::sqrt(a.mg * a.mg + a.md * a.md), gb = std::sqrt(b.mg * b.mg + b.md * b.md);
            Journal(f, "devant/derriere, %s : niveaux G %.5f D %.5f contre G %.5f D %.5f (global %+.2f %%) ; retard %d contre %d echantillons\n",
                    pr.nom, a.mg, a.md, b.mg, b.md, ga > 0.0 ? 100.0 * (gb / ga - 1.0) : 0.0, a.retard, b.retard);
        }
    }
    son.Fermer();
    std::fclose(f);
    return 0;
}

bool LireDepart(const std::string &texte, Reglages &g) {
    double x = 0, z = 0, l = 0;
    if (std::sscanf(texte.c_str(), "%lf,%lf,%lf", &x, &z, &l) != 3) return false;
    g.aUnDepart = true;
    g.departX = x;
    g.departZ = z;
    g.departLacet = l;
    return true;
}

}  // namespace

int nkmain(const NkEntryState &state) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    timeBeginPeriod(1);

    std::vector<std::string> args;
    for (nk_size i = 0; i < state.args.Size(); ++i) args.push_back(state.args[i].CStr());
    // args[0] est le programme ; args[1] le mode ; args[2] le fichier (sauf pour jouer).
    const std::string mode = args.size() > 1 ? args[1] : "";
    const bool sansFichier = mode == "jouer" || mode == "souris";
    const size_t premier = sansFichier ? 2 : 3;
    Reglages g;
    bool bon = !mode.empty() && (sansFichier || args.size() > 2);
    for (size_t i = premier; i < args.size() && bon; ++i) {
        const std::string &a = args[i];
        const bool suite = i + 1 < args.size();
        if (a == "--depot" && suite) g.depot = args[++i];
        else if (a == "--piece" && suite) g.piece = args[++i];
        else if (a == "--sans-objets") g.sansObjets = true;
        else if (a == "--sans-panneaux") g.sansPanneaux = true;
        else if (a == "--sans-son") g.sansSon = true;
        else if (a == "--sans-fusion") g.sansFusion = true;
        else if (a == "--un-oeil") g.unOeil = true;
        else if (a == "--hrtf") g.hrtf = vr51::SonPlace::FiltreDeTete::Moteur;
        else if (a == "--hrtf-tete") g.hrtf = vr51::SonPlace::FiltreDeTete::Tete;
        else if (a == "--qualite" && suite) g.qualite = std::atoi(args[++i].c_str());
        else if (a == "--sans-ombres") g.sansOmbres = true;
        else if (a == "--sans-effets") g.sansEffets = true;
        else if (a == "--forward") g.forwardSimple = true;
        else if (a == "--ibl" && suite) g.ibl = std::atoi(args[++i].c_str());
        else if (a == "--sans-hdr") g.sansHdr = true;
        else if (a == "--sans-reception") g.sansReception = true;
        else if (a == "--bloc" && suite) g.bloc = std::atoi(args[++i].c_str());
        else if (a == "--tours" && suite) g.tours = std::atoi(args[++i].c_str());
        else if (a == "--source" && suite) g.source = args[++i];
        else if (a == "--ipd" && suite) g.ipd = float(std::atof(args[++i].c_str()));
        else if (a == "--yeux" && suite) g.yeux = float(std::atof(args[++i].c_str()));
        else if (a == "--tangage" && suite) g.tangage = float(std::atof(args[++i].c_str()));
        else if (a == "--depuis" && suite) bon = LireDepart(args[++i], g);
        else if (a == "--echelle" && suite) g.echelle = std::atoi(args[++i].c_str());
        else if (a == "--cadence" && suite) g.cadence = std::atoi(args[++i].c_str());
        else if (a == "--trames" && suite) g.trames = std::atoi(args[++i].c_str());
        else if (a == "--fenetre" && i + 2 < args.size()) {
            g.fenetreL = uint32(std::atoi(args[++i].c_str()));
            g.fenetreH = uint32(std::atoi(args[++i].c_str()));
        } else if (a == "--capture" && suite) g.capture = args[++i];
        else if (a == "--sortie" && suite) g.sortie = args[++i];
        else if (a == "--seuls" && suite) g.seuls = args[++i];
        else if (a == "--avant" && suite) g.avant = args[++i];
        else if (a == "--apres" && suite) g.apres = args[++i];
        else bon = false;
    }
    if (mode == "jouer" && !std::any_of(args.begin(), args.end(), [](const std::string &s) { return s == "--trames"; })) {
        g.trames = 0;   // sans fin
    }
    if (!bon || g.echelle < 100 || g.echelle > 2000 || g.cadence < 0 || g.trames < 0 || g.ipd <= 0.f || g.ipd > 0.2f ||
        g.fenetreL < 320 || g.fenetreH < 240 || g.bloc < 1 || g.tours < 1 || g.qualite > 5 || g.ibl < 0 || g.ibl > 4000 || (g.hrtf != vr51::SonPlace::FiltreDeTete::Aucun && mode != "son" && mode != "jouer") || (g.unOeil && mode != "releve")) {
        std::fprintf(stderr, "usage : voir l'en-tete de src/piece/salle.cpp (modes : jouer, souris, capturer, releve, cout, scenario, son)\n");
        return 2;
    }
    Piece p;
    if (!ChargeLaPiece(g, p)) return 2;
    if (mode == "jouer") return Jouer(g, p);
    if (mode == "souris") return VerifierLaSouris(g, p);
    if (mode == "capturer") return Capturer(args[2].c_str(), g, p);
    if (mode == "releve") return Relever(args[2].c_str(), g, p);
    if (mode == "cout") return Cout(args[2].c_str(), g, p);
    if (mode == "son") return Son(args[2].c_str(), g, p);
    if (mode == "scenario") {
        if (g.sansObjets) {
            std::fprintf(stderr, "[Salle] le scenario a besoin des objets\n");
            return 2;
        }
        return Scenario(args[2].c_str(), g, p);
    }
    std::fprintf(stderr, "usage : voir l'en-tete de src/piece/salle.cpp (modes : jouer, souris, capturer, releve, cout, scenario, son)\n");
    return 2;
}
