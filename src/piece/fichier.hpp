// fichier.hpp - ouvrir un fichier dont le chemin est écrit en UTF-8.
//
// Sous Windows, fopen et std::ifstream lisent le chemin dans la page de code du système : un dossier
// comme « Coder_pour_la_VR_l’XR » (apostrophe typographique) n'était pas retrouvé, et le programme
// disait « fichier introuvable » alors que le fichier était là. On passe par le chemin large.
#pragma once

#include <cstdio>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace vr51 {

#ifdef _WIN32
// Le texte UTF-8 en UTF-16, le codage des chemins de Windows ; vide si le texte n'est pas de l'UTF-8.
inline std::wstring EnLarge(const std::string &utf8) {
    if (utf8.empty()) return std::wstring();
    const int taille = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int(utf8.size()),
                                           nullptr, 0);
    if (taille <= 0) return std::wstring();
    std::wstring large(size_t(taille), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int(utf8.size()), &large[0], taille);
    return large;
}
#endif

// fopen pour un chemin en UTF-8. `mode` est celui de fopen (« rb », « wb »).
inline std::FILE *Ouvrir(const std::string &chemin, const char *mode) {
#ifdef _WIN32
    const std::wstring large = EnLarge(chemin);
    if (!large.empty()) {
        const std::wstring modeLarge(mode, mode + std::char_traits<char>::length(mode));
        return _wfopen(large.c_str(), modeLarge.c_str());
    }
#endif
    return std::fopen(chemin.c_str(), mode);
}

// Tout le contenu d'un fichier ; false s'il ne s'ouvre pas ou si la lecture échoue.
inline bool LireTout(const std::string &chemin, std::string &contenu) {
    std::FILE *f = Ouvrir(chemin, "rb");
    if (f == nullptr) return false;
    contenu.clear();
    char bloc[4096];
    size_t lus = 0;
    while ((lus = std::fread(bloc, 1, sizeof(bloc), f)) > 0) contenu.append(bloc, lus);
    const bool bien = std::ferror(f) == 0;
    std::fclose(f);
    return bien;
}

}  // namespace vr51
