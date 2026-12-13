// =============================================================================
// Rendu.h : de la scene (faces) a des polygones 2D tries, pour UN oeil.
// Independant du moteur : l'application donne la pose/le champ de vision de chaque
// oeil (NkXrView) et dessine les polygones avec NkRender2D::FillTriangle.
// Algorithme : rejet des faces dos a l'oeil, coupe au plan proche, projection
// (meme formule que l'exemple MonProjetVR), coupe au panneau, tri du plus loin au
// plus proche (algorithme du peintre ; les grandes faces sont deja decoupees).
// =============================================================================
#pragma once
#include "piece/Geometrie.h"

namespace vr21 {

struct Vue {
    V3 position{0, 0, 0};
    float qx = 0, qy = 0, qz = 0, qw = 1;          // orientation de l'oeil (monde)
    float gauche = -0.8f, droite = 0.8f, haut = 0.8f, bas = -0.8f; // angles (rad), convention OpenXR
};

struct Panneau { float x, y, l, h; };

constexpr int kMaxPolys = 12000;

struct Poly2D {
    float x[16], y[16];
    int n = 0;
    Couleur couleur{1, 1, 1};
    bool avecContour = false;
    Couleur contour{0, 0, 0};
};

class Rendu {
public:
    Rendu();
    ~Rendu();
    // Rend la liste triee (arriere -> avant) ; retourne le nombre de polygones.
    int Preparer(const Scene& scene, const Vue& vue, const Panneau& p) { return Preparer(scene, nullptr, vue, p); }
    // Deux scenes fusionnees dans le meme tri : la piece (fixe) et le mobilier (qui bouge).
    int Preparer(const Scene& scene, const Scene* extra, const Vue& vue, const Panneau& p);
    const Poly2D* Polygones() const { return polys_; }
private:
    Poly2D* polys_;
    float* cles_;
    int* ordre_;
};

} // namespace vr21
