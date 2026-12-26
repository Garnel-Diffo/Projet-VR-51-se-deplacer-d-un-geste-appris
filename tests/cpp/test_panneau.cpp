// test_panneau.cpp - la police, la mise en page, le fichier panneaux.csv et le calcul de lisibilité.
//
// Les pièces et les textes utilisés ici sont des NOMBRES ET DES MOTS DE TEST (une pièce de 4 m sur
// 5 m sur 2,5 m qui n'existe pas), choisis pour que l'on voie une confusion d'axes. Les vrais
// panneaux sont dans donnees/<pièce>/panneaux.csv.
#include "interface/panneau.hpp"
#include "interface/police.hpp"
#include "interaction/objets/objets.hpp"
#include "piece/cotes.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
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

// Un panneau de test : cellule de 1 cm (lettre de 7 cm), largeur choisie pour n lettres par ligne.
Panneau Test(const char *texte, int lettresParLigne, Alignement a = Alignement::Gauche) {
    Panneau p;
    p.nom = "test";
    p.hauteurLettre = 0.07;
    p.largeur = (double(lettresParLigne) * kPasCaractere - 1 + 2 * kMarge) * 0.01;
    p.alignement = a;
    p.texte = texte;
    return p;
}

bool Refuse(const std::string &ligne, const char *fragment) {
    std::vector<Panneau> p;
    std::string erreur;
    const bool lu = ParserPanneaux(ligne, Piece(), p, erreur);
    if (lu || erreur.find(fragment) == std::string::npos) {
        std::printf("   (erreur reçue : « %s »)\n", erreur.c_str());
        return false;
    }
    return true;
}

}  // namespace

int main() {
    // --- UTF-8 -----------------------------------------------------------------------------
    std::vector<char32_t> pts;
    Verifie(DecoderUtf8("Aé€", pts) && pts.size() == 3 && pts[1] == 0xE9 && pts[2] == 0x20AC,
            "l'UTF-8 de 1, 2 et 3 octets est décodé");
    Verifie(!DecoderUtf8("\xC3", pts), "une séquence tronquée est refusée");
    Verifie(!DecoderUtf8("\x80", pts), "un octet de continuation isolé est refusé");
    Verifie(!DecoderUtf8("\xC0\x80", pts), "une écriture surlongue est refusée");
    Verifie(EnUtf8(0xE9) == "é" && EnUtf8(0x2192) == "→", "l'écriture en UTF-8 est l'inverse du décodage");

    // --- Capitales -------------------------------------------------------------------------
    Verifie(EnCapitale(U'a') == U'A' && EnCapitale(U'é') == U'É' && EnCapitale(U'ç') == U'Ç' &&
                EnCapitale(U'œ') == U'Œ' && EnCapitale(U'’') == U'\'' && EnCapitale(U'5') == U'5',
            "les minuscules, accentuées ou non, passent en capitales");

    // --- La police -------------------------------------------------------------------------
    const std::u32string connus = U"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:;!?'\"-+=/()<>_°%←→↑↓ÀÂÄÉÈÊËÎÏÔÖÙÛÜÇ";
    bool tousTrouves = true;
    for (char32_t c : connus) {
        Glyphe g;
        tousTrouves = tousTrouves && GlypheDe(c, g);
    }
    Verifie(tousTrouves, "chaque caractère annoncé a son glyphe");
    Glyphe g;
    Verifie(!GlypheDe(U'€', g) && !GlypheDe(U'@', g) && !GlypheDe(U'a', g),
            "un caractère inconnu, et une minuscule non passée en capitale, n'ont pas de glyphe");
    // Deux caractères différents ne doivent jamais se dessiner pareil : on lirait l'un pour l'autre.
    std::set<std::string> vus;
    bool distincts = true;
    for (char32_t c : connus) {
        Glyphe h;
        GlypheDe(c, h);
        std::string cle;
        for (uint8_t r : h.corps) cle += char(r);
        cle += '|';
        cle += char(h.accent[0]);
        cle += char(h.accent[1]);
        cle += char(h.dessous);
        distincts = distincts && vus.insert(cle).second;
    }
    Verifie(distincts, "aucun couple de caractères n'a le même dessin");
    bool allumes = true;
    for (char32_t c : connus) {
        Glyphe h;
        GlypheDe(c, h);
        int total = 0;
        for (uint8_t r : h.corps) total += (r != 0);
        allumes = allumes && total > 0 && (h.corps[0] | h.corps[1] | h.corps[2] | h.corps[3] | h.corps[4] | h.corps[5] |
                                           h.corps[6]) < 32;
    }
    Verifie(allumes, "chaque glyphe a des cellules allumées, dans ses 5 colonnes");
    Glyphe e, eAigu;
    GlypheDe(U'E', e);
    GlypheDe(U'É', eAigu);
    bool memeCorps = true;
    for (int i = 0; i < kCorps; ++i) memeCorps = memeCorps && e.corps[i] == eAigu.corps[i];
    Verifie(memeCorps && !e.accentue() && eAigu.accentue(), "É est un E avec un accent au-dessus, sans autre changement");
    Glyphe c1, c2;
    GlypheDe(U'C', c1);
    GlypheDe(U'Ç', c2);
    Verifie(c1.dessous == 0 && c2.dessous != 0 && !c2.accentue(), "la cédille est sous la base, pas au-dessus");

    // --- Mise en page ----------------------------------------------------------------------
    Mise m;
    std::string erreur;
    Verifie(MettreEnPage(Test("I", 5), m, erreur) && m.colonnes == 5 && m.rangees == 8,
            "une lettre sans accent : 5 colonnes, 7 lignes de corps et 1 de dessous");
    Verifie(m.grille[0] == ".###." && m.grille[3] == "..#.." && m.grille[6] == ".###." && m.grille[7] == ".....",
            "la grille du « I » est celle de la police");
    Verifie(Proche(m.cellule, 0.01) && Proche(m.hauteurPanneau, (8 + 2 * kMarge) * 0.01),
            "la cellule est la hauteur de lettre sur 7 ; le panneau ajoute la marge en haut et en bas");

    Verifie(MettreEnPage(Test("ABC DEF GHI", 3), m, erreur) && m.lignes.size() == 3 && m.lignes[0] == "ABC" &&
                m.lignes[1] == "DEF" && m.lignes[2] == "GHI",
            "le retour à la ligne se fait aux espaces");
    Verifie(MettreEnPage(Test("AB CD EF", 5), m, erreur) && m.lignes.size() == 2 && m.lignes[0] == "AB CD" &&
                m.lignes[1] == "EF",
            "une ligne est remplie tant que ça tient");
    Verifie(MettreEnPage(Test("ab|cd", 5), m, erreur) && m.lignes.size() == 2 && m.lignes[0] == "AB" && m.lignes[1] == "CD",
            "« | » est un saut de ligne voulu, et le texte passe en capitales");
    Verifie(MettreEnPage(Test("A||B", 5), m, erreur) && m.lignes.size() == 3 && m.lignes[1].empty(),
            "« || » laisse une ligne vide");
    Verifie(!MettreEnPage(Test("ABCDEFG", 5), m, erreur) && erreur.find("ABCDEFG") != std::string::npos,
            "un mot plus long qu'une ligne est refusé, et nommé");
    Verifie(!MettreEnPage(Test("prix 5 €", 5), m, erreur) && erreur.find("€") != std::string::npos,
            "un caractère hors de la police est refusé, et nommé");
    Verifie(!MettreEnPage(Test("", 5), m, erreur), "un texte vide est refusé");
    {
        Panneau etroit = Test("A", 5);
        etroit.largeur = 0.05;
        Verifie(!MettreEnPage(etroit, m, erreur), "un panneau trop étroit pour une lettre est refusé");
    }
    Verifie(MettreEnPage(Test("É", 5), m, erreur) && m.rangees == 3 + 8,
            "une ligne accentuée prend 3 cellules de plus au-dessus");
    Verifie(m.grille[0] == "...#." && m.grille[1] == "..#.." && m.grille[2] == "....." && m.grille[3] == "#####",
            "l'accent aigu est à deux cellules, une cellule vide, puis la capitale");
    Verifie(MettreEnPage(Test("A|É", 5), m, erreur) && m.rangees == (0 + 9) + (3 + 9) - 1,
            "seule la ligne qui a un accent réserve la place de l'accent");
    Verifie(MettreEnPage(Test("Œ", 5), m, erreur) && m.lignes[0] == "OE", "œ s'écrit avec deux glyphes");
    Verifie(MettreEnPage(Test("A|I", 5, Alignement::Centre), m, erreur) && m.colonnes == 5 &&
                m.grille[9 + 3] == "..#..",
            "avec deux lettres de même largeur, le centrage ne décale rien");
    Verifie(MettreEnPage(Test("AB|I", 5, Alignement::Centre), m, erreur) && m.colonnes == 11 &&
                m.grille[9 + 3].substr(0, 3) == "..." && m.grille[9 + 3][5] == '#',
            "une ligne plus courte est centrée sous la plus longue (décalage de (11 - 5) / 2 = 3 cellules)");

    // --- Les rectangles --------------------------------------------------------------------
    Verifie(MettreEnPage(Test("I", 5), m, erreur), "mise en page du I pour les rectangles");
    std::vector<Rect> rects = Carres(m);
    Verifie(rects.size() == 3, "le « I » fait 3 rectangles : la barre du haut, le fût, la barre du bas");
    {
        // Le fût : colonne 2, rangées 1 à 5, donc 1 cellule de large et 5 de haut.
        bool fut = false;
        for (const Rect &r : rects) {
            if (Proche(r.x1 - r.x0, 0.01) && Proche(r.y1 - r.y0, 0.05)) fut = true;
        }
        Verifie(fut, "les cellules d'une même colonne qui se suivent sont réunies en un rectangle");
    }
    {
        Mise grande;
        Verifie(MettreEnPage(Test("TRACE UN TRAIT : AVANCER", 12), grande, erreur), "mise en page d'une phrase");
        int allumees = 0;
        for (const std::string &l : grande.grille) {
            for (char c : l) allumees += (c == '#');
        }
        double aire = 0.0;
        const std::vector<Rect> rr = Carres(grande);
        for (const Rect &r : rr) aire += (r.x1 - r.x0) * (r.y1 - r.y0);
        Verifie(Proche(aire, double(allumees) * grande.cellule * grande.cellule, 1e-9),
                "l'aire des rectangles est celle des cellules allumées (rien de perdu, rien en trop)");
        bool disjoints = true;
        for (size_t i = 0; i < rr.size(); ++i) {
            for (size_t j = i + 1; j < rr.size(); ++j) {
                const double ox = std::min(rr[i].x1, rr[j].x1) - std::max(rr[i].x0, rr[j].x0);
                const double oy = std::min(rr[i].y1, rr[j].y1) - std::max(rr[i].y0, rr[j].y0);
                if (ox > 1e-12 && oy > 1e-12) disjoints = false;
            }
        }
        Verifie(disjoints, "deux rectangles ne se recouvrent jamais");
        bool dedans = true;
        for (const Rect &r : rr) {
            dedans = dedans && r.x0 >= -grande.largeurPanneau / 2 - 1e-9 && r.x1 <= grande.largeurPanneau / 2 + 1e-9 &&
                     r.y0 >= -grande.hauteurPanneau / 2 - 1e-9 && r.y1 <= grande.hauteurPanneau / 2 + 1e-9;
        }
        Verifie(dedans, "tout le texte tient dans le panneau");
        Verifie(rr.size() < size_t(allumees) / 2, "la fusion réduit beaucoup le nombre de rectangles");
    }

    // --- Le fichier panneaux.csv -----------------------------------------------------------
    const std::string bon =
        "nom,x_m,y_m,z_m,lacet_deg,largeur_m,hauteur_lettre_m,alignement,fond,encre,texte\n"
        "# panneau de test\n"
        "consigne,2.0,1.5,-4.98,0,1.8,0.07,centre,#101820,#f5f5f5,Trace un trait, vers l'avant|pour avancer\n";
    std::vector<Panneau> liste;
    Verifie(ParserPanneaux(bon, Piece(), liste, erreur) && liste.size() == 1, "un fichier correct est lu");
    if (liste.size() == 1) {
        Verifie(liste[0].texte == "Trace un trait, vers l'avant|pour avancer",
                "le texte garde ses virgules : c'est le reste de la ligne");
        Verifie(liste[0].alignement == Alignement::Centre && Proche(liste[0].fond.rouge, 16.0 / 255.0) &&
                    Proche(liste[0].encre.vert, 245.0 / 255.0),
                "l'alignement et les couleurs sont lus");
        Mise mm;
        MettreEnPage(liste[0], mm, erreur);
        Verifie(mm.lignes.size() == 2 && mm.lignes[0] == "TRACE UN TRAIT, VERS L'AVANT",
                "le panneau du fichier est mis en page");
    }
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff\n", "attendu"), "une ligne trop courte est refusée");
    Verifie(Refuse("a,1,un,-1,0,1.8,0.07,gauche,#000000,#ffffff,TEXTE\n", "y_m"),
            "un nombre illisible est refusé, et son champ nommé");
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,droite,#000000,#ffffff,TEXTE\n", "alignement"), "un alignement inconnu est refusé");
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,gauche,000000,#ffffff,TEXTE\n", "#rrggbb"), "une couleur sans # est refusée");
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,prix 5 @\n", "@"), "un caractère hors police est refusé");
    Verifie(Refuse("Mon panneau,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,TEXTE\n", "lettres minuscules"),
            "un nom avec une majuscule ou un espace est refusé");
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,TEXTE\na,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,TEXTE\n",
                   "deux fois"),
            "un nom en double est refusé");
    Verifie(Refuse("a,1,1,-1,0,0,0.07,gauche,#000000,#ffffff,TEXTE\n", "strictement positives"),
            "une largeur nulle est refusée");
    Verifie(Refuse("a,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,TEXTE\nb,1,1,-1,0,1.8,0.07,gauche,#000000,#ffffff,@\n",
                   "ligne 2"),
            "l'erreur cite la ligne");
    // Le panneau est dans la pièce, avec son épaisseur, et regarde du bon côté.
    Verifie(ParserPanneaux("f,2,1.2,-4.98,0,1,0.07,gauche,#000000,#ffffff,A\n", Piece(), liste, erreur),
            "lacet 0 contre le mur du fond (z = -5) : la planche est derrière, le texte devant");
    Verifie(Refuse("f,2,1.2,-5.001,0,1,0.07,gauche,#000000,#ffffff,A\n", "sort de la pièce"),
            "une planche qui traverse le mur du fond est refusée");
    Verifie(Refuse("f,2,1.2,-4.98,180,1,0.07,gauche,#000000,#ffffff,A\n", "regarde vers un mur"),
            "avec le lacet 180 le texte regarde le mur du fond (il serait caché) : refusé");
    Verifie(ParserPanneaux("d,3.98,1.2,-2,-90,1,0.07,gauche,#000000,#ffffff,A\n", Piece(), liste, erreur),
            "le mur de droite (x = 4) se lit avec le lacet -90 (on le regarde en tournant vers +x)");
    Verifie(Refuse("d,3.98,1.2,-2,90,1,0.07,gauche,#000000,#ffffff,A\n", "regarde vers un mur"),
            "le lacet +90 retourne le panneau du mur de droite vers le mur : refusé");
    Verifie(ParserPanneaux("g,0.02,1.2,-2,90,1,0.07,gauche,#000000,#ffffff,A\n", Piece(), liste, erreur),
            "le mur de gauche (x = 0) se lit avec le lacet +90");
    Verifie(Refuse("h,2,2.49,-4.98,0,1,0.07,gauche,#000000,#ffffff,A\n", "sort de la pièce"),
            "un panneau qui dépasse du plafond est refusé");
    Verifie(ParserPanneaux("", Piece(), liste, erreur) && liste.empty(), "un fichier vide donne zéro panneau");

    // --- Un panneau ne traverse pas un objet -----------------------------------------------
    {
        Objet boite;
        boite.fiche.nom = "boite_test";
        boite.fiche.longueur = 1.0;   // selon x
        boite.fiche.largeur = 1.0;    // selon z
        boite.fiche.hauteur = 1.0;
        boite.pose = {2.0, 0.0, -2.0, 0.0};
        const std::vector<Objet> objets = {boite};
        auto panneauEn = [&](double x, double y, double z) {
            Panneau p = Test("A", 5);
            p.largeur = 1.0;
            p.x = x;
            p.y = y;
            p.z = z;
            Mise mise;
            std::string e;
            MettreEnPage(p, mise, e);
            return ObjetTraverse(p, mise, objets);
        };
        Verifie(panneauEn(2.0, 0.5, -2.0) == "boite_test", "un panneau planté dans une boîte la traverse : nommée");
        Verifie(panneauEn(2.0, 1.6, -2.0).empty(), "au-dessus de la boîte, il ne la traverse pas");
        Verifie(panneauEn(3.2, 0.5, -2.0).empty(), "à côté de la boîte, il ne la traverse pas");
        Verifie(panneauEn(2.0, 0.5, -1.4).empty(), "devant la boîte (à 10 cm de sa face), il ne la traverse pas");
        Verifie(panneauEn(2.0, 0.5, -1.51) == "boite_test", "à 1 cm dans la face de la boîte, il la traverse");
        Verifie(panneauEn(2.0, 1.04, -2.0) == "boite_test",
                "un panneau dont le bas descend dans le dessus de la boîte la traverse");
    }

    // --- Un panneau n'est pas caché par un élément mural ------------------------------------
    {
        // Le deuxième élément du fichier (rang 1) est dessiné en saillie de 2 cm + 0,5 mm contre le mur du fond.
        std::vector<ElementMural> elements(2);
        elements[0].nom = "fenetre";
        elements[0].mur = "gauche";
        elements[0].centre = 1.0;
        elements[0].bas = 1.0;
        elements[0].largeur = 1.0;
        elements[0].hauteur = 1.0;
        elements[1].nom = "tableau";
        elements[1].mur = "avant";
        elements[1].centre = 2.0;
        elements[1].bas = 1.0;
        elements[1].largeur = 2.0;
        elements[1].hauteur = 1.0;
        auto panneauEn = [&](double x, double y, double z) {
            Panneau p = Test("A", 5);
            p.largeur = 1.0;
            p.x = x;
            p.y = y;
            p.z = z;
            Mise mise;
            std::string e;
            MettreEnPage(p, mise, e);
            return ElementMuralTraverse(p, mise, Piece(), elements);
        };
        // La face du tableau est à z = -5 + 0,0205 = -4,9795 ; l'arrière du panneau est 2 cm derrière sa face.
        Verifie(panneauEn(2.0, 1.5, -4.99) == "tableau", "un panneau planté dans le tableau le traverse : nommé");
        Verifie(panneauEn(2.0, 1.5, -5.0) == "tableau", "un panneau contre le mur, derrière le tableau, le traverse");
        Verifie(panneauEn(2.0, 1.5, -4.95).empty(), "à 5 cm du mur (arrière à 3 cm), le tableau de 2,05 cm ne le gêne pas");
        Verifie(panneauEn(2.0, 1.5, -5.0 + 0.0205 + 0.02).empty(),
                "l'arrière du panneau qui touche la face du tableau ne la traverse pas");
        Verifie(panneauEn(0.5, 1.5, -4.0).empty(), "loin du mur, au même endroit en x, rien n'est traversé");
        Verifie(panneauEn(3.9, 1.5, -4.99).empty(), "à droite du tableau, le long du même mur, rien n'est traversé");
        Verifie(panneauEn(2.0, 2.6, -4.99).empty(), "au-dessus du tableau, rien n'est traversé");
        Verifie(panneauEn(0.05, 1.5, -1.0) == "fenetre", "un panneau planté dans la fenêtre du mur gauche la traverse");
    }

    // --- La lisibilité ---------------------------------------------------------------------
    const double champ = 90.0 * 3.14159265358979323846 / 180.0;
    const double f = FocalePixels(640.0, champ);
    Verifie(Proche(f, 320.0, 1e-6), "un œil de 640 pixels qui voit 90 degrés a une focale de 320 pixels");
    Verifie(Proche(TaillePixels(0.10, 5.0, f), 6.4, 1e-9), "10 cm à 5 m font 6,4 pixels");
    Verifie(Proche(TaillePixels(0.10, 2.5, f), 2.0 * TaillePixels(0.10, 5.0, f), 1e-9),
            "deux fois plus près : deux fois plus de pixels");
    const double portee = ProfondeurMaxLisible(0.03, f);
    Verifie(Proche(portee, 6.4, 1e-9), "une cellule de 3 cm est lisible jusqu'à 6,4 m (1,5 pixel)");
    Verifie(Proche(TaillePixels(0.03, portee, f), kCellulePixelsMin, 1e-9),
            "à la portée, la cellule fait exactement le critère");
    Verifie(Proche(HauteurLettreMinimale(5.65, f), 7.0 * 1.5 * 5.65 / 320.0, 1e-12) &&
                HauteurLettreMinimale(5.65, f) > 0.185 && HauteurLettreMinimale(5.65, f) < 0.186,
            "à 5,65 m il faut des capitales d'au moins 18,5 cm");

    // --- Les vrais panneaux du dépôt (positions estimées) : ils se chargent, ne traversent rien, se lisent ---
    // La tête part, par défaut, au milieu de la largeur et à min(0,6 m ; longueur / 4) du mur arrière
    // (salle.cpp, PoseDeDepart). L'image d'un œil fait 640 pixels de large et sa focale est celle que
    // salle capturer écrit dans son journal (champ de l'œil du simulateur) : 514,13 pixels.
    const double focaleOeil = 514.13;
    for (const char *piece : {"donnees/maquette", "donnees/releve_photos"}) {
        const std::string dossier = std::string(piece) + "/";
        const std::string nom = piece;
        Cotes salle;
        std::vector<ElementMural> murs;
        std::vector<FicheObjet> catalogue;
        std::vector<Pose> poses;
        std::vector<Objet> objets;
        std::vector<Panneau> panneaux;
        std::string texte;
        std::string e;
        bool trouve = false;
        const bool lues = LireCotes(dossier + "cotes.csv", salle, e) && LireTexte(dossier + "murs.csv", texte, e) &&
                          ParserMurs(texte, salle, murs, e) && LireTexte(dossier + "objets.csv", texte, e) &&
                          ParserCatalogue(texte, catalogue, e) && LireTexte(dossier + "arrangement.csv", texte, e) &&
                          ParserArrangement(texte, catalogue, poses, e);
        Verifie(lues, (nom + " : cotes, murs et objets se lisent").c_str());
        for (size_t i = 0; i < catalogue.size() && i < poses.size(); ++i) objets.push_back({catalogue[i], poses[i]});
        const bool lus = LirePanneaux(dossier + "panneaux.csv", salle, panneaux, trouve, e);
        if (!lus) std::printf("   %s\n", e.c_str());
        Verifie(lus && trouve && panneaux.size() >= 2, (nom + " : au moins deux panneaux se lisent").c_str());
        const double departX = salle.largeur / 2.0;
        const double departZ = -std::min(0.6, salle.longueur / 4.0);
        for (const Panneau &p : panneaux) {
            const std::string qui = nom + ", panneau « " + p.nom + " » : ";
            Mise mise;
            Verifie(MettreEnPage(p, mise, e), (qui + "mise en page possible").c_str());
            Verifie(ObjetTraverse(p, mise, objets).empty(), (qui + "ne traverse aucun objet").c_str());
            Verifie(ElementMuralTraverse(p, mise, salle, murs).empty(),
                    (qui + "ne traverse aucun élément mural (tableau, fenêtre...)").c_str());
            // La profondeur de lecture depuis l'entrée : la distance au plan du panneau, le long de sa normale.
            const double lacet = p.lacetDeg * 3.14159265358979323846 / 180.0;
            const double profondeur = (departX - p.x) * std::sin(lacet) + (departZ - p.z) * std::cos(lacet);
            const double pixels = profondeur > 0.0 ? TaillePixels(mise.cellule, profondeur, focaleOeil) : 0.0;
            if (pixels < kCellulePixelsMin) {
                std::printf("   depuis l'entrée : profondeur %.2f m, %.2f pixels par cellule (critère %.1f)\n", profondeur,
                            pixels, kCellulePixelsMin);
            }
            Verifie(pixels >= kCellulePixelsMin,
                    (qui + "lisible depuis l'entrée (au moins 1,5 pixel par cellule, vu de face)").c_str());
        }
    }

    std::printf("%s\n", echecs == 0 ? "TOUS LES TESTS PASSENT" : "DES TESTS ÉCHOUENT");
    return echecs == 0 ? 0 : 1;
}
