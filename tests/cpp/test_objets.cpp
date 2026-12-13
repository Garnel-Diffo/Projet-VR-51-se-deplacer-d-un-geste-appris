// test_objets.cpp - catalogue, disposition, visée, saisie et pose des objets (src/interaction/objets).
//
// La pièce (4 m sur 5 m sur 2,5 m) et les trois objets ci-dessous sont des NOMBRES DE TEST : une
// table, un écran posé dessus et une chaise qui n'existent pas. Les vrais objets mesurés sont dans
// donnees/piece/objets.csv. La fin du test charge la maquette (donnees/maquette) : à lancer depuis la
// racine du dépôt, comme le fait outils/lancer_les_tests.py.
#include "interaction/objets/objets.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using vr51::FicheObjet;
using vr51::Objet;
using vr51::Pose;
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

const char *kCatalogue =
    "nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele\n"
    "# objets de test\n"
    "table_1,table,1.20,0.60,0.75,#8b5a2b,donnees/piece/modeles/table_1.obj\n"
    "ecran_1,ecran,0.50,0.20,0.40,#202020,donnees/piece/modeles/ecran_1.obj\n"
    "chaise_1,chaise,0.45,0.45,0.90,#3050a0,donnees/piece/modeles/chaise_1.obj\n";

const char *kArrangement =
    "nom,x_m,y_m,z_m,lacet_deg\n"
    "table_1,2.0,0,-2.0,0\n"
    "ecran_1,2.0,0.75,-2.1,0\n"
    "chaise_1,2.0,0,-1.2,0\n";

bool CatalogueRefuse(const std::string &texte, const char *fragment) {
    std::vector<FicheObjet> f;
    std::string erreur;
    return !vr51::ParserCatalogue(texte, f, erreur) && erreur.find(fragment) != std::string::npos;
}

bool ArrangementRefuse(const std::vector<FicheObjet> &fiches, const std::string &texte, const char *fragment) {
    std::vector<Pose> p;
    std::string erreur;
    return !vr51::ParserArrangement(texte, fiches, p, erreur) && erreur.find(fragment) != std::string::npos;
}

std::string Entete() { return "nom,forme,longueur_m,largeur_m,hauteur_m,couleur,modele\n"; }

bool PosesEgales(const Pose &a, const Pose &b, double tolerance = 1e-9) {
    return Proche(a.x, b.x, tolerance) && Proche(a.y, b.y, tolerance) && Proche(a.z, b.z, tolerance) &&
           Proche(vr51::AngleNormal(a.lacetDeg - b.lacetDeg), 0.0, tolerance);
}

}  // namespace

int main() {
    vr51::Cotes cotes;
    cotes.longueur = 5.0;
    cotes.largeur = 4.0;
    cotes.hauteur = 2.5;

    // ---- Le catalogue ----
    std::vector<FicheObjet> fiches;
    std::string erreur;
    Verifie(vr51::ParserCatalogue(kCatalogue, fiches, erreur) && fiches.size() == 3, "le catalogue de test est lu");
    Verifie(fiches[0].nom == "table_1" && fiches[0].forme == "table" && Proche(fiches[0].longueur, 1.2) &&
                Proche(fiches[0].largeur, 0.6) && Proche(fiches[0].hauteur, 0.75),
            "chaque dimension va dans son champ");
    Verifie(Proche(fiches[0].rouge, 139.0 / 255) && Proche(fiches[0].vert, 90.0 / 255) &&
                Proche(fiches[0].bleu, 43.0 / 255),
            "la couleur #8b5a2b est lue canal par canal");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,0.6,0.75,#8b5a2b\n", "attendu"), "une colonne manquante est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,canape,1.2,0.6,0.75,#8b5a2b,a.obj\n", "forme"), "une forme inconnue est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,-0.6,0.75,#8b5a2b,a.obj\n", "strictement positive"),
            "une dimension négative est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,0.6,,#8b5a2b,a.obj\n", "strictement positive"),
            "une dimension vide (pas encore mesurée) est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,0.6,0.75m,#8b5a2b,a.obj\n", "point décimal"),
            "une unité collée est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,0.6,0.75,marron,a.obj\n", "couleur"), "une couleur mal écrite est refusée");
    Verifie(CatalogueRefuse(Entete() + "table_1,table,1.2,0.6,0.75,#8b5a2b,a.gltf\n", ".obj"), "un modèle qui n'est pas .obj est refusé");
    Verifie(CatalogueRefuse(Entete() + "Table 1,table,1.2,0.6,0.75,#8b5a2b,a.obj\n", "minuscules"), "un nom avec espace est refusé");
    Verifie(CatalogueRefuse(Entete() + "t,table,1,1,1,#000000,a.obj\nt,boite,1,1,1,#000000,b.obj\n", "déjà"),
            "un nom en double est refusé");
    Verifie(CatalogueRefuse(Entete(), "aucun objet"), "un catalogue vide est refusé");

    // ---- La disposition ----
    std::vector<Pose> poses;
    Verifie(vr51::ParserArrangement(kArrangement, fiches, poses, erreur) && poses.size() == 3, "la disposition de test est lue");
    Verifie(Proche(poses[1].y, 0.75) && Proche(poses[2].z, -1.2), "chaque pose va à son objet, dans l'ordre du catalogue");
    Verifie(ArrangementRefuse(fiches, "table_1,2,0,-2,0\necran_1,2,0.75,-2.1,0\n", "n'est pas placé"), "un objet oublié est refusé");
    Verifie(ArrangementRefuse(fiches, std::string(kArrangement) + "table_1,1,0,-1,0\n", "deux fois"), "un objet placé deux fois est refusé");
    Verifie(ArrangementRefuse(fiches, "lampe_1,1,0,-1,0\n", "catalogue"), "un objet hors catalogue est refusé");
    Verifie(ArrangementRefuse(fiches, "table_1,2,0,-2\n", "attendu"), "une colonne manquante est refusée");
    Verifie(ArrangementRefuse(fiches, "table_1,2,0,abc,0\n", "nombre"), "une valeur non numérique est refusée");

    std::vector<Objet> objets(3);
    for (size_t i = 0; i < 3; ++i) objets[i] = {fiches[i], poses[i]};
    Verifie(vr51::VerifierArrangement(objets, cotes, erreur), "la disposition de test est possible");
    {
        std::vector<Objet> o = objets;
        o[1].pose.y = 0.9;   // 15 cm au-dessus de la table, sans la toucher
        Verifie(!vr51::VerifierArrangement(o, cotes, erreur) && erreur.find("flotte") != std::string::npos,
                "un écran qui flotte est refusé");
        o = objets;
        o[2].pose.z = -1.9;
        Verifie(!vr51::VerifierArrangement(o, cotes, erreur) && erreur.find("traversent") != std::string::npos,
                "une chaise dans la table est refusée");
        o = objets;
        o[0].pose.x = 0.3;
        o[1].pose.x = 0.3;
        Verifie(!vr51::VerifierArrangement(o, cotes, erreur) && erreur.find("sort") != std::string::npos,
                "une table dans le mur est refusée");
    }

    // ---- Les contacts et l'axe séparateur ----
    FicheObjet cube;
    cube.longueur = 1.0;
    cube.largeur = 1.0;
    cube.hauteur = 1.0;
    Verifie(!vr51::Chevauchent(cube, {0, 0, 0, 0}, cube, {1.0, 0, 0, 0}), "deux cubes face contre face ne se traversent pas");
    Verifie(vr51::Chevauchent(cube, {0, 0, 0, 0}, cube, {0.99, 0, 0, 0}), "à 1 cm de recouvrement, ils se traversent");
    Verifie(!vr51::Chevauchent(cube, {0, 0, 0, 0}, cube, {0.2, 1.0, 0.2, 0}), "l'un sur l'autre, ils ne se traversent pas");
    // Un cube tourné de 45 degrés (un losange au sol) et un cube près de son coin : leurs boîtes
    // alignées se recouvrent, pas eux. Un test par boîtes alignées se tromperait ici.
    Verifie(!vr51::Chevauchent(cube, {0, 0, 0, 45}, cube, {0.9, 0, 0.9, 0}), "losange et cube voisins : disjoints (axe séparateur)");
    Verifie(vr51::Chevauchent(cube, {0, 0, 0, 45}, cube, {0.75, 0, 0.75, 0}), "un peu plus près : ils se traversent");

    // ---- Viser ----
    double t = 0.0;
    Verifie(vr51::Viser(objets, {2.0, 1.6, -0.5}, {0.0, -0.7, -0.7}, 6.0, t) == 2 && Proche(t, std::sqrt(0.98), 1e-9),
            "un rayon vers le dessus de la chaise la touche au centre de son dessus");
    Verifie(vr51::Viser(objets, {0.5, 1.6, -2.0}, {1.0, -0.85, 0.0}, 6.0, t) == 0, "un rayon vers le bord de la table touche la table");
    Verifie(vr51::Viser(objets, {2.0, 1.6, -0.5}, {0.0, 0.5, -1.0}, 6.0, t) == -1, "un rayon vers le plafond ne touche rien");
    Verifie(vr51::Viser(objets, {2.0, 1.6, -0.5}, {0.0, -0.7, -0.7}, 0.5, t) == -1, "hors de portée, rien n'est visé");
    Verifie(vr51::Viser(objets, {2.0, 1.6, -0.5}, {0.0, -0.7, 0.7}, 6.0, t) == -1, "un objet derrière la main n'est pas visé");
    Objet losange = {cube, {0, 0, 0, 45}};
    Verifie(vr51::IntersecterRayon(losange, {-3.0, 0.5, 0.6}, {1.0, 0.0, 0.0}, t),
            "le coin d'un objet tourné est touché (il dépasse sa boîte non tournée)");
    Objet droit = {cube, {0, 0, 0, 0}};
    Verifie(!vr51::IntersecterRayon(droit, {-3.0, 0.5, 0.6}, {1.0, 0.0, 0.0}, t), "le même rayon manque l'objet non tourné");

    // ---- Les appuis ----
    int support = -2;
    Verifie(Proche(vr51::HauteurDAppui(objets, 1, objets[1].pose, {}, support), 0.75) && support == 0,
            "l'écran au-dessus de la table se pose sur la table");
    Pose dehors = objets[1].pose;
    dehors.x = 2.5;   // moitié hors de la table
    Verifie(Proche(vr51::HauteurDAppui(objets, 1, dehors, {}, support), 0.0) && support == -1,
            "l'écran qui dépasse de la table se pose au sol");

    // ---- Saisir, déplacer, poser ----
    vr51::Manipulation main;
    const Vec3 o = {2.0, 1.6, -0.5};
    Verifie(main.Saisir(objets, o, {0.0, -0.7, -0.7}) == 2 && main.Tenu() == 2 && main.Portes().empty(),
            "le clic sur la chaise la saisit, et rien n'est posé sur elle");
    // Viser 1 m plus à droite sur le plan de prise (y = 0,9) : la chaise suit d'autant.
    main.Suivre(objets, o, {1.0, -0.7, -0.7}, 0.0, cotes);
    Verifie(PosesEgales(objets[2].pose, {3.0, 0.0, -1.2, 0.0}) && main.PoseValide(), "la chaise suit la visée, au sol");
    vr51::Relache r = main.Relacher(objets);
    Verifie(r.objet == 2 && !r.ramene && r.support == -1 && main.Tenu() == -1, "relâchée à une place permise : posée au sol");
    Verifie(PosesEgales(objets[2].pose, {3.0, 0.0, -1.2, 0.0}), "et elle reste où on l'a posée");

    // Une place interdite (à moitié dans la table) : relâchée là, la chaise revient.
    const Vec3 o2 = {3.0, 1.6, -0.5};
    Verifie(main.Saisir(objets, o2, {0.0, -0.7, -0.7}) == 2, "la chaise se ressaisit");
    main.Suivre(objets, o2, {-0.4, -0.7, -1.5}, 0.0, cotes);   // le point visé passe en (2,6 ; -2,0)
    Verifie(!main.PoseValide(), "à moitié dans la table : place interdite");
    r = main.Relacher(objets);
    Verifie(r.ramene && PosesEgales(objets[2].pose, {3.0, 0.0, -1.2, 0.0}), "relâchée là, elle revient à sa dernière place permise");

    // Le mur : on vise très loin à droite, la chaise s'arrête contre le mur.
    main.Saisir(objets, o2, {0.0, -0.7, -0.7});
    main.Suivre(objets, o2, {50.0, -0.7, -0.7}, 0.0, cotes);
    Verifie(Proche(objets[2].pose.x, 4.0 - 0.225, 1e-9) && main.PoseValide(), "la chaise s'arrête contre le mur, sans y entrer");
    // En visant au-dessus de l'horizon, le point est à la portée de la main, pas à l'infini.
    main.Suivre(objets, o2, {0.0, 0.3, -1.0}, 0.0, cotes);
    Verifie(Proche(objets[2].pose.z, -cotes.longueur + 0.225, 1e-9), "visée vers le haut : poussée jusqu'à la portée, ici le mur du fond");
    main.Suivre(objets, o2, {0.0, -0.7, -0.7}, 0.0, cotes);
    main.Relacher(objets);

    // L'écran : de la table au sol, puis du sol sur la table.
    const Vec3 o3 = {2.0, 1.6, -1.4};   // au-dessus du centre de l'écran (2,0 ; -2,1), dessus à 1,15 m
    Verifie(main.Saisir(objets, o3, {0.0, -0.45, -0.7}) == 1, "l'écran se saisit par son dessus");
    main.Suivre(objets, o3, {1.5, -0.45, -2.2}, 0.0, cotes);
    r = main.Relacher(objets);
    Verifie(!r.ramene && r.support == -1 && Proche(objets[1].pose.y, 0.0), "posé hors de la table, l'écran descend au sol");
    const Vec3 o4 = {3.5, 1.6, -3.0};
    const Vec3 ecranAuSol = {objets[1].pose.x, 0.4, objets[1].pose.z};
    Verifie(main.Saisir(objets, o4, ecranAuSol - o4) == 1, "l'écran au sol se ressaisit");
    const Vec3 versLaTable = Vec3{1.8, 0.4, -2.0} - o4;   // le point de prise ira au-dessus de la table
    main.Suivre(objets, o4, versLaTable, 0.0, cotes);
    r = main.Relacher(objets);
    Verifie(!r.ramene && r.support == 0 && Proche(objets[1].pose.y, 0.75), "posé au-dessus de la table, l'écran monte sur la table");

    // La table et ce qu'elle porte : l'écran suit la table, et tourne avec elle.
    const Pose ecranAvant = objets[1].pose;
    const Vec3 o5 = {1.5, 1.6, -0.9};
    const Vec3 coinDeTable = {1.5, 0.75, -1.8};   // dessus de la table, loin de l'écran
    Verifie(main.Saisir(objets, o5, coinDeTable - o5) == 0 && main.Portes().size() == 1 && main.Portes()[0] == 1,
            "saisir la table emporte l'écran posé dessus");
    main.Suivre(objets, o5, Vec3{1.5, 0.75, -2.8} - o5, 0.0, cotes);   // un mètre vers le fond
    Verifie(Proche(objets[0].pose.z, -3.0, 1e-9) && Proche(objets[1].pose.z, ecranAvant.z - 1.0, 1e-9) &&
                Proche(objets[1].pose.y, 0.75),
            "l'écran avance d'un mètre avec la table, toujours dessus");
    main.Suivre(objets, o5, Vec3{1.5, 0.75, -2.8} - o5, 90.0, cotes);   // un quart de tour
    Verifie(Proche(objets[0].pose.lacetDeg, 90.0) && Proche(objets[1].pose.lacetDeg, 90.0) && main.PoseValide(),
            "la table tourne d'un quart de tour, l'écran aussi");
    Verifie(vr51::EmpreinteContenue(objets[1].fiche, objets[1].pose, objets[0]), "après le quart de tour, l'écran est toujours sur la table");
    r = main.Relacher(objets);
    Verifie(!r.ramene && r.portes.size() == 1 && vr51::VerifierArrangement(objets, cotes, erreur),
            "relâchées, la table et l'écran forment une disposition possible");

    // Rien ne se pose sur une chaise ni sur un écran : le haut de leur boîte n'est pas un dessus.
    {
        Objet chaise;
        chaise.fiche = {"chaise_t", "chaise", 0.60, 0.60, 0.90, 0.0, 0.0, 0.0, "a.obj"};
        chaise.pose = {1.0, 0.0, -1.0, 0.0};
        Objet petit;
        petit.fiche = {"petit_t", "boite", 0.20, 0.20, 0.20, 0.0, 0.0, 0.0, "b.obj"};
        petit.pose = {1.0, 0.90, -1.0, 0.0};
        const std::vector<Objet> pile = {chaise, petit};
        int porteur = -2;
        Verifie(!vr51::PeutPorter(chaise.fiche) && vr51::PeutPorter(petit.fiche), "une chaise ne porte rien, une boîte oui");
        Verifie(Proche(vr51::HauteurDAppui(pile, 1, petit.pose, {}, porteur), 0.0) && porteur == -1,
                "au-dessus d'une chaise, l'appui reste le sol");
        Verifie(!vr51::VerifierArrangement(pile, cotes, erreur) && erreur.find("flotte") != std::string::npos,
                "une boîte à la hauteur du dossier d'une chaise est refusée : elle flotte");
    }

    // Les formes de la salle relevée : un bureau porte son ordinateur, un fauteuil ne porte rien.
    {
        std::vector<FicheObjet> formes;
        Verifie(vr51::ParserCatalogue(Entete() + "b,bureau,0.65,0.65,0.76,#000000,a.obj\n"
                                                 "o,ordinateur,0.48,0.30,0.47,#000000,b.obj\n"
                                                 "f,fauteuil,0.56,0.56,0.95,#000000,c.obj\n",
                                      formes, erreur) && formes.size() == 3,
                "les formes bureau, ordinateur et fauteuil sont lues");
        Verifie(vr51::PeutPorter(formes[0]) && !vr51::PeutPorter(formes[1]) && !vr51::PeutPorter(formes[2]),
                "un bureau porte, un ordinateur et un fauteuil ne portent rien");
        const std::vector<Objet> poste = {{formes[0], {2.0, 0.0, -2.0, 0.0}}, {formes[1], {2.0, 0.76, -1.9, 0.0}}};
        Verifie(vr51::VerifierArrangement(poste, cotes, erreur), "un ordinateur posé sur son bureau est une disposition possible");
    }

    // La salle relevée d'après des photos (estimations) : le programme doit pouvoir la charger.
    {
        vr51::Cotes salle;
        std::vector<FicheObjet> catalogue;
        std::vector<Pose> poses;
        std::vector<vr51::ElementMural> murs;
        std::string texte;
        Verifie(vr51::LireCotes("donnees/releve_photos/cotes.csv", salle, erreur), "releve photo : les cotes se lisent");
        Verifie(vr51::LireTexte("donnees/releve_photos/murs.csv", texte, erreur) &&
                    vr51::ParserMurs(texte, salle, murs, erreur) && !murs.empty(),
                "releve photo : la porte, les fenêtres et le tableau tiennent sur les murs");
        Verifie(vr51::LireTexte("donnees/releve_photos/objets.csv", texte, erreur) &&
                    vr51::ParserCatalogue(texte, catalogue, erreur) && catalogue.size() >= 5,
                "releve photo : au moins cinq objets au catalogue");
        Verifie(vr51::LireTexte("donnees/releve_photos/arrangement.csv", texte, erreur) &&
                    vr51::ParserArrangement(texte, catalogue, poses, erreur),
                "releve photo : chaque objet a sa place");
        std::vector<Objet> relevee;
        for (size_t i = 0; i < catalogue.size() && i < poses.size(); ++i) relevee.push_back({catalogue[i], poses[i]});
        const bool possible = vr51::VerifierArrangement(relevee, salle, erreur);
        if (!possible) std::printf("   %s\n", erreur.c_str());
        Verifie(possible, "releve photo : disposition possible (rien dans un mur, en l'air ou dans un autre)");
    }

    // La maquette du dépôt (valeurs estimées) : le programme doit pouvoir la charger telle quelle.
    {
        vr51::Cotes salle;
        std::vector<FicheObjet> catalogue;
        std::vector<Pose> poses;
        std::vector<vr51::ElementMural> murs;
        std::string texte;
        Verifie(vr51::LireCotes("donnees/maquette/cotes.csv", salle, erreur), "maquette : les cotes se lisent");
        Verifie(vr51::LireTexte("donnees/maquette/murs.csv", texte, erreur) &&
                    vr51::ParserMurs(texte, salle, murs, erreur) && !murs.empty(),
                "maquette : la porte, les fenêtres et le tableau tiennent sur les murs");
        Verifie(vr51::LireTexte("donnees/maquette/objets.csv", texte, erreur) &&
                    vr51::ParserCatalogue(texte, catalogue, erreur) && catalogue.size() >= 5,
                "maquette : au moins cinq objets au catalogue");
        Verifie(vr51::LireTexte("donnees/maquette/arrangement.csv", texte, erreur) &&
                    vr51::ParserArrangement(texte, catalogue, poses, erreur),
                "maquette : chaque objet a sa place");
        std::vector<Objet> maquette;
        for (size_t i = 0; i < catalogue.size() && i < poses.size(); ++i) maquette.push_back({catalogue[i], poses[i]});
        const bool possible = vr51::VerifierArrangement(maquette, salle, erreur);
        if (!possible) std::printf("   %s\n", erreur.c_str());
        Verifie(possible, "maquette : disposition possible (rien dans un mur, en l'air ou dans un autre)");
    }

    std::printf("%d controles, %d echec(s)\n", controles, echecs);
    return echecs == 0 ? 0 : 1;
}
