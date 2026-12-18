#!/bin/bash
# construire.sh - compile le programme de la salle (src/piece/salle.cpp) contre le kit du moteur.
#
# Le kit n'est pas dans ce dépôt (il n'est pas redistribuable) : chaque membre l'installe depuis la
# page « Nkentseu Kits » du site du cours et donne ses dossiers par des variables :
#   KIT     dossier du kit R3D, celui qui contient include/ et lib/            (obligatoire)
#   NKXR    dossier src/ du module NKXR (dépôt public du moteur,
#           Kernel/Runtime/NKXR/src)                                           (obligatoire)
#   EXT     dossier qui contient openxr/ et vulkan/ (en-têtes lus par NKXR)    (obligatoire)
#   SORTIE  l'exécutable produit                                               (défaut : build/salle.exe)
#   CFG     Release ou Debug : les bibliothèques du kit à lier                 (défaut : Release)
#   PY      l'interpréteur Python qui a le module ziglang                      (défaut : python)
#   SDK     les bibliothèques x64 du kit de développement Windows 10
#           (défaut : C:/Program Files (x86)/Windows Kits/10/Lib/10.0.26100.0/um/x64)
#
# Compilateur : le clang de zig (python -m pip install ziglang), C++17, cible x86_64-windows-gnu.
# Les bibliothèques du kit et la libc++ de zig définissent toutes deux std::bad_function_call : si
# l'édition de liens échoue sur ce seul symbole, on la relance avec /FORCE:MULTIPLE (relink.py).
#
# Exemple (Git Bash, depuis la racine du dépôt) :
#   KIT=C:/kits/R3D NKXR=C:/nkentseu/Kernel/Runtime/NKXR/src EXT=C:/nkxr-ext bash outils/construire.sh
# Puis lancer depuis le dossier qui contient Resources/ (les nuanceurs du kit), voir README.md.
set -u
RACINE="$(cd "$(dirname "$0")/.." && pwd)"
: "${KIT:?donner KIT, le dossier du kit R3D}"
: "${NKXR:?donner NKXR, le dossier src du module NKXR}"
: "${EXT:?donner EXT, le dossier des en-tetes OpenXR et Vulkan}"
CFG=${CFG:-Release}
PY=${PY:-python}
SORTIE=${SORTIE:-$RACINE/build/salle.exe}
mkdir -p "$(dirname "$SORTIE")"
if [ "$CFG" = "Release" ]; then OPT="-O2 -DNDEBUG"; else OPT="-O0 -g"; fi

SOURCES=("$RACINE/src/piece/salle.cpp" "$RACINE/src/piece/cotes.cpp"
         "$RACINE/src/interaction/deplacement/deplacement.cpp" "$RACINE/src/interaction/objets/objets.cpp"
         "$RACINE/src/interface/police.cpp" "$RACINE/src/interface/panneau.cpp"
         "$RACINE/src/interface/panneau_moteur.cpp" "$RACINE/src/interface/son.cpp"
         "$RACINE/src/interface/son_moteur.cpp"
         "$NKXR/NKXR/NkXrSession.cpp" "$NKXR/NKXR/NkXrConfigEnv.cpp"
         "$NKXR/NKXR/Backend/NkXrSimulatorBackend.cpp" "$NKXR/NKXR/Backend/NkXrOpenXRBackend.cpp")
MODULES="NKRenderer NKAudio NKRHI NKMedia NKWindow NKImage NKSerialization NKEvent NKSL NKAnima NKStream \
NKReflection NKFont NKTime NKFileSystem NKLogger NKMath NKThreading NKContainers NKMemory NKCore NKSPIRVCross \
NKGLSlang NKGlad NKPlatform"
LIBS=()
for m in $MODULES; do LIBS+=("$KIT/lib/$CFG-Windows/$m.lib"); done
SDK=${SDK:-"C:/Program Files (x86)/Windows Kits/10/Lib/10.0.26100.0/um/x64"}
SYSTEME=()
for l in winmm user32 gdi32 opengl32 dwmapi shell32 comdlg32 mf mfplat mfreadwrite mfuuid uuid ole32 dinput8 \
         dxguid d3d11 d3d12 dxgi d3dcompiler avrt; do SYSTEME+=("$SDK/$l.lib"); done
SYSTEME+=("$KIT/lib/$CFG-Windows/vulkan-1.lib")

JOURNAL="$SORTIE.journal"
# shellcheck disable=SC2086
ZIG_VERBOSE_LINK=1 "$PY" -m ziglang c++ -std=c++17 $OPT -target x86_64-windows-gnu \
    -I"$KIT/include" -I"$RACINE/src" -I"$NKXR" -I"$EXT" -Wall -Wno-nullability-completeness \
    "${SOURCES[@]}" "${LIBS[@]}" "${SYSTEME[@]}" -static -o "$SORTIE" > "$JOURNAL" 2>&1
CODE=$?
if [ $CODE -ne 0 ] && grep -q "duplicate symbol: std::__1::bad_function_call" "$JOURNAL"; then
    "$PY" "$RACINE/outils/relink.py" "$JOURNAL" "$PY" && CODE=0 || CODE=1
fi
grep -E "error:" "$JOURNAL" | grep -v "duplicate symbol" | head -20
echo "construire.sh : code $CODE ($SORTIE)"
exit $CODE
