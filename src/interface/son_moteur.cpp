// son_moteur.cpp - voir son_moteur.hpp.
#include "interface/son_moteur.hpp"

#include <algorithm>
#include <cmath>

namespace vr51 {

using namespace nkentseu::audio;

namespace {

// Une seconde de ton, ou un nombre entier de pulsations : la durée contient un nombre entier de
// périodes du ton et de la pulsation, pour que la boucle ne claque pas à son raccord.
struct Forme {
    double duree = 1.0;
    float frequence = 440.f;
};

Forme FormeDe(const Source &s) {
    Forme f;
    f.duree = s.rythme > 0.0 ? std::max(1.0, std::round(s.rythme)) / s.rythme : 1.0;
    f.frequence = float(std::max(1.0, std::round(s.frequence * f.duree)) / f.duree);
    return f;
}

}  // namespace

bool SonPlace::Ouvrir(bool sortieNulle, std::string &erreur, FiltreDeTete filtre) {
    AudioEngine &ae = AudioEngine::Instance();
    if (ae.IsInitialized()) ae.Shutdown();
    AudioEngineConfig cfg;
    cfg.backend = sortieNulle ? AudioBackendType::NULL_OUTPUT : AudioBackendType::AUTO;
    // Mesure : pas de limiteur, pour lire les niveaux tels que le moteur les calcule.
    cfg.enableMasterLimiter = !sortieNulle;
    cfg.masterVolume = sortieNulle ? 1.0f : 0.6f;
    cfg.enableHrtf = filtre != FiltreDeTete::Aucun;
    if (!ae.Initialize(cfg)) {
        erreur = sortieNulle ? "le moteur audio refuse la sortie nulle" : "aucune sortie audio disponible";
        return false;
    }
    filtre_ = FiltreDeTete::Aucun;
    if (filtre != FiltreDeTete::Aucun) {
        // 128 échantillons par réponse, un azimut tous les 10 degrés, 9 élévations : les valeurs par défaut du moteur.
        if (!ae.GenerateSyntheticHrtf(128, 36, 9) || !ae.IsHrtfLoaded()) {
            erreur = "le moteur audio ne fabrique pas son jeu de filtres de tête (HRTF) synthétique";
            ae.Shutdown();
            return false;
        }
        filtre_ = filtre;
    }
    ouvert_ = true;
    erreur.clear();
    return true;
}

bool SonPlace::Demarrer(const std::vector<Source> &sources, std::string &erreur) {
    AudioEngine &ae = AudioEngine::Instance();
    voix_.clear();
    sources_ = sources;
    echantillons_.clear();
    echantillons_.reserve(sources.size());
    for (const Source &s : sources) {
        const Forme forme = FormeDe(s);
        AudioSample ton = AudioGenerator::GenerateTone(forme.frequence, float(forme.duree), WaveformType::SINE,
                                                       ae.GetSampleRate(), 0.8f);
        if (!ton.IsValid()) {
            erreur = "le moteur n'a pas pu fabriquer le ton de « " + s.nom + " »";
            return false;
        }
        if (s.rythme > 0.0) AudioGenerator::ApplyLfo(ton, float(s.rythme), 1.0f);
        echantillons_.push_back(ton);
    }
    for (size_t i = 0; i < sources.size(); ++i) {
        const Source &s = sources[i];
        VoiceParams vp;
        vp.volume = float(s.volume);
        vp.looping = true;
        vp.source3d.positional = true;
        vp.source3d.position[0] = float(s.x);
        vp.source3d.position[1] = float(s.y);
        vp.source3d.position[2] = float(s.z);
        vp.source3d.minDistance = float(s.distanceMin);
        vp.source3d.maxDistance = float(s.distanceMax);
        vp.source3d.useDoppler = false;
        vp.source3d.useHrtf = filtre_ != FiltreDeTete::Aucun;
        const AudioHandle h = ae.Play(echantillons_[i], vp);
        if (!h.IsValid()) {
            erreur = "le moteur refuse la voix de « " + s.nom + " »";
            return false;
        }
        if (filtre_ != FiltreDeTete::Aucun) ae.SetSourceHRTF(h, true);
        voix_.push_back(h);
    }
    erreur.clear();
    return true;
}

void SonPlace::PlacerAuditeur(const Vec3 &position, const Vec3 &avant, const Vec3 &haut) {
    AudioEngine &ae = AudioEngine::Instance();
    if (filtre_ != FiltreDeTete::Tete) {
        ae.SetListenerPosition(float(position.x), float(position.y), float(position.z));
        ae.SetListenerOrientation(float(avant.x), float(avant.y), float(avant.z), float(haut.x), float(haut.y),
                                  float(haut.z));
        return;
    }
    // Le repère que suppose le filtre du moteur : le regard vers -z, la droite vers +x, le haut vers +y.
    ae.SetListenerPosition(0.f, 0.f, 0.f);
    ae.SetListenerOrientation(0.f, 0.f, -1.f, 0.f, 1.f, 0.f);
    for (size_t i = 0; i < sources_.size() && i < voix_.size(); ++i) {
        const Vec3 v = DansLeRepereDeLaTete(position, avant, haut, {sources_[i].x, sources_[i].y, sources_[i].z});
        ae.SetSourcePosition(voix_[i], float(v.x), float(v.y), float(v.z));
    }
}

bool SonPlace::Mesurer(double &gauche, double &droite, std::vector<double> *fenetres, int *retard, double *correlation) {
    AudioEngine &ae = AudioEngine::Instance();
    if (!ouvert_ || echantillons_.empty()) return false;
    const int taux = ae.GetSampleRate();
    double duree = 0.0;
    for (const AudioSample &e : echantillons_) duree = std::max(duree, double(e.GetDuration()));
    for (const AudioHandle &h : voix_) ae.SetPlaybackPosition(h, 0.f);
    // Une seconde d'échauffement avant la mesure. Avec 0,1 s les niveaux étaient les mêmes à 1 % près (essai du
    // 18 décembre) : le moteur ne lisse pas les changements de position de façon sensible.
    const int echauffement = taux;
    const int trames = int(std::lround(duree * double(taux)));
    std::vector<float> tampon(size_t(2) * size_t(std::max(echauffement, trames)));
    ae.RenderToBuffer(tampon.data(), echauffement, 2);
    ae.RenderToBuffer(tampon.data(), trames, 2);
    double sg = 0.0, sd = 0.0;
    for (int i = 0; i < trames; ++i) {
        const double g = double(tampon[size_t(2 * i)]);
        const double d = double(tampon[size_t(2 * i + 1)]);
        sg += g * g;
        sd += d * d;
    }
    gauche = std::sqrt(sg / double(trames));
    droite = std::sqrt(sd / double(trames));
    if (retard != nullptr || correlation != nullptr) {
        // Le décalage k qui maximise la somme de G[i] x D[i + k] : si k est positif, la droite entend le même
        // signal plus tard, donc la source est plus proche de l'oreille gauche. Le pic est normalisé.
        int meilleur = 0;
        double pic = 0.0;
        const double norme = std::sqrt(sg * sd);
        if (norme > 1e-12) {
            const int borne = 96;
            double meilleurScore = -1e300;
            for (int k = -borne; k <= borne; ++k) {
                double somme = 0.0;
                const int debut = std::max(0, -k), fin = std::min(trames, trames - k);
                for (int i = debut; i < fin; ++i) somme += double(tampon[size_t(2 * i)]) * double(tampon[size_t(2 * (i + k) + 1)]);
                if (somme > meilleurScore) {
                    meilleurScore = somme;
                    meilleur = k;
                }
            }
            pic = meilleurScore / norme;
        }
        if (retard != nullptr) *retard = meilleur;
        if (correlation != nullptr) *correlation = pic;
    }
    if (fenetres != nullptr) {
        fenetres->clear();
        const int largeur = taux / 20;   // 50 ms
        for (int debut = 0; debut + largeur <= trames; debut += largeur) {
            double somme = 0.0;
            for (int i = debut; i < debut + largeur; ++i) {
                const double g = double(tampon[size_t(2 * i)]);
                const double d = double(tampon[size_t(2 * i + 1)]);
                somme += g * g + d * d;
            }
            fenetres->push_back(std::sqrt(somme / double(largeur)));
        }
    }
    return true;
}

void SonPlace::Fermer() {
    if (!ouvert_) return;
    AudioEngine &ae = AudioEngine::Instance();
    ae.StopAll();
    ae.Shutdown();
    voix_.clear();
    sources_.clear();
    echantillons_.clear();
    filtre_ = FiltreDeTete::Aucun;
    ouvert_ = false;
}

const char *SonPlace::NomDuPilote() const { return ouvert_ ? AudioEngine::Instance().GetBackendName() : "aucun"; }

int SonPlace::FrequenceEchantillonnage() const { return ouvert_ ? AudioEngine::Instance().GetSampleRate() : 0; }

}  // namespace vr51
