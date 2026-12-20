#include "interaction/Son.h"
#include "piece/Geometrie.h"

#include "NKAudio/NkAudio.h"

#include <cstdio>

namespace vr21 {

using namespace nkentseu::audio;

struct Son::Impl {
    AudioSample rue;
    AudioSample toc;
    AudioHandle voixRue;
};

bool Son::Ouvrir(const char* dossier) {
    Fermer();
    p_ = new Impl();
    AudioEngine& moteur = AudioEngine::Instance();
    if (!moteur.IsInitialized()) {
        AudioEngineConfig cfg;
        if (!moteur.Initialize(cfg)) {
            std::printf("[VR21] audio : aucun peripherique, le son est desactive\n");
            delete p_; p_ = nullptr;
            return false;
        }
    }
    char chemin[400];
    std::snprintf(chemin, sizeof chemin, "%s/rue.wav", dossier);
    p_->rue = AudioLoader::Load(chemin);
    std::snprintf(chemin, sizeof chemin, "%s/toc.wav", dossier);
    p_->toc = AudioLoader::Load(chemin);
    if (!p_->rue.IsValid()) {
        std::printf("[VR21] audio : %s/rue.wav introuvable\n", dossier);
        Fermer();
        return false;
    }
    VoiceParams v;
    v.looping = true;
    v.volume = 1.0f;
    v.source3d.positional = true;
    v.source3d.minDistance = 1.0f;      // plein volume a moins de 1 m
    v.source3d.maxDistance = 12.0f;     // silence au-dela
    v.source3d.rolloffFactor = 1.0f;
    v.source3d.airAbsorption = true;
    PositionRue(v.source3d.position[0], v.source3d.position[1], v.source3d.position[2]);
    p_->voixRue = moteur.Play(p_->rue, v);
    actif_ = p_->voixRue.IsValid();
    std::printf("[VR21] audio : ambiance de rue %s (balcon)\n", actif_ ? "en cours" : "NON demarree");
    return actif_;
}

void Son::Oreilles(float x, float y, float z, float ax, float ay, float az, float hx, float hy, float hz) {
    if (!actif_) return;
    AudioEngine& m = AudioEngine::Instance();
    m.SetListenerPosition(x, y, z);
    m.SetListenerOrientation(ax, ay, az, hx, hy, hz);
}

void Son::Toc(float x, float y, float z) {
    if (!actif_ || p_ == nullptr || !p_->toc.IsValid()) return;
    VoiceParams v;
    v.volume = 0.9f;
    v.source3d.positional = true;
    v.source3d.minDistance = 1.0f;
    v.source3d.maxDistance = 10.0f;
    v.source3d.position[0] = x; v.source3d.position[1] = y; v.source3d.position[2] = z;
    AudioEngine::Instance().Play(p_->toc, v);
}

void Son::Fermer() {
    if (p_ != nullptr) {
        AudioEngine& m = AudioEngine::Instance();
        if (p_->voixRue.IsValid()) m.Stop(p_->voixRue);
        AudioLoader::Free(p_->rue);
        AudioLoader::Free(p_->toc);
        delete p_;
        p_ = nullptr;
        if (m.IsInitialized()) m.Shutdown();
    }
    actif_ = false;
}

} // namespace vr21
