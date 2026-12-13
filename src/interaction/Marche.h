// =============================================================================
// Marche.h : se deplacer PARTOUT dans l'appartement sans traverser les murs.
// L'espace libre est l'union de rectangles (pieces + embrasures des portes + balcon).
// Un deplacement qui sortirait de l'espace libre "glisse" le long du mur.
// Le simulateur NKXR fournit le deplacement brut (ZQSD + souris) ; ce module le corrige.
// =============================================================================
#pragma once
namespace vr21 {

class Mobilier;

class Marche {
public:
    static constexpr float kRayon = 0.20f; // corps du visiteur (rayon, m)
    // Position libre ? (centre du cercle de rayon kRayon, coordonnees PLAN)
    static bool Libre(float X, float N, const Mobilier* meubles = nullptr);
    // Applique (dX,dN) a (X,N) en glissant contre les obstacles.
    static void Deplacer(float& X, float& N, float dX, float dN, const Mobilier* meubles = nullptr);
};

} // namespace vr21
