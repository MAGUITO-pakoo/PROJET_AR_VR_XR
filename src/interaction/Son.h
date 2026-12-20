// =============================================================================
// Son.h : sons PLACES dans la piece (jalon S3), par NKAudio (AudioEngine, voix positionnelles).
//  - ambiance de rue (assets/sons/rue.wav, en boucle) : sa source est sur le balcon, devant la
//    porte-fenetre : on l'entend de plus en plus fort en s'en approchant, et elle vient de la bonne direction ;
//  - "toc" (assets/sons/toc.wav) : joue a l'endroit ou un meuble est saisi ou pose.
// Les positions sont en repere MONDE de la scene (x = X - 1,5 ; y = H ; z = -N), comme le rendu.
// Si aucun peripherique audio n'est disponible, le module se desactive et le reste fonctionne.
// =============================================================================
#pragma once
#include "piece/Geometrie.h"

namespace vr21 {

class Son {
public:
    ~Son() { Fermer(); }
    bool Ouvrir(const char* dossier);                    // charge les .wav ; true si le son est actif
    // Place les oreilles : position et orientation de la tete (monde), a chaque image.
    void Oreilles(float x, float y, float z, float avantX, float avantY, float avantZ, float hautX, float hautY, float hautZ);
    void Toc(float x, float y, float z);                 // un impact a cet endroit (monde)
    void Fermer();
    bool Actif() const { return actif_; }
    // Position monde de la source d'ambiance (balcon) : utile aux tests et au rapport.
    static void PositionRue(float& x, float& y, float& z) {
        // dans la rue, a 3 m du balcon : on ne peut jamais marcher dessus
        const V3 m = VersMonde(-4.0f, 0.50f, 1.5f);
        x = m.x; y = m.y; z = m.z;
        
    }

private:
    bool actif_ = false;
    struct Impl;
    Impl* p_ = nullptr;
};

} // namespace vr21
