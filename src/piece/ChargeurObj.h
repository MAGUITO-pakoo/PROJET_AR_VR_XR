// Chargeur Wavefront OBJ/MTL minimal : sommets (v), faces de 3 a 4 sommets (f), matieres (usemtl + Kd du .mtl).
// Repere du fichier : x est, y haut, z sud. Repere de sortie = PLAN (X est, N nord, H haut) : X=x, N=-z, H=y.
#pragma once
#include "piece/Geometrie.h"

namespace vr21 {

constexpr int kMaxFacesObj = 128;

struct FaceObj { V3 p[4]; int n = 0; Couleur c{0.7f, 0.7f, 0.7f}; };

struct Maillage {
    FaceObj f[kMaxFacesObj];
    int nf = 0;
    float xmin = 0, xmax = 0, nmin = 0, nmax = 0, hmax = 0; // etendue en repere plan, autour de l'origine
};

// Retourne true si le fichier a ete lu et contient au moins une face.
bool ChargerObj(const char* chemin, Maillage& m);

} // namespace vr21
