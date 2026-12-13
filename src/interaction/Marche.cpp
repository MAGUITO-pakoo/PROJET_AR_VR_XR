#include "interaction/Marche.h"
#include "interaction/Mobilier.h"
#include "piece/Cotes.h"

#include <cmath>

namespace vr21 {

namespace {

struct Zone { float x0, x1, n0, n1; };

namespace K = cotes;

// pieces et embrasures (coordonnees PLAN, voir docs/PIECE.md)
const float e = K::kEpaisseurMur;
// meme formule que PieceModele.cpp : montant sud de la porte des toilettes
const float PorteToiletteN0 = -(e + K::kCuisineProfondeur + e + K::kToiletteProfondeur) + K::kToiletteProfondeur - 0.45f - K::kPorteToiletteLargeur;
const Zone kZones[] = {
    {0.f, K::kChambreLargeur, 0.f, K::kChambreProfondeur},                                   // chambre
    {0.f, K::kCuisineLargeur, -e - K::kCuisineProfondeur, -e},                               // cuisine
    {1.05f, 1.95f, -e, 0.f},                                                                 // embrasure cuisine
    {K::kCuisineLargeur + e, K::kLargeurTotale, -e - K::kCuisineProfondeur - e - K::kToiletteProfondeur, 0.f}, // couloir
    {0.f, K::kToiletteLargeur, -e - K::kCuisineProfondeur - e - K::kToiletteProfondeur, -e - K::kCuisineProfondeur - e}, // toilettes
    {K::kToiletteLargeur, K::kToiletteLargeur + e, PorteToiletteN0, PorteToiletteN0 + K::kPorteToiletteLargeur}, // embrasure toilettes
    {-1.25f, 0.f, -0.15f, 2.05f},                                                            // balcon
    {-e, 0.f, 0.05f, 0.95f},                                                                 // embrasure porte-fenetre
};
constexpr int kNb = sizeof(kZones) / sizeof(kZones[0]);

bool Dans(float X, float N) {
    for (int i = 0; i < kNb; ++i)
        if (X >= kZones[i].x0 && X <= kZones[i].x1 && N >= kZones[i].n0 && N <= kZones[i].n1) return true;
    return false;
}

} // namespace

bool Marche::Libre(float X, float N, const Mobilier* meubles) {
    if (!Dans(X, N)) return false;
    const float r = kRayon, d = r * 0.7071f;
    const float dx[8] = {r, -r, 0, 0, d, d, -d, -d}, dn[8] = {0, 0, r, -r, d, -d, d, -d};
    for (int k = 0; k < 8; ++k) if (!Dans(X + dx[k], N + dn[k])) return false;
    if (meubles != nullptr && meubles->Bloque(X, N, r)) return false;
    return true;
}

void Marche::Deplacer(float& X, float& N, float dX, float dN, const Mobilier* meubles) {
    // on avance par pas de 5 cm au plus : pas de saut a travers une cloison de 10 cm
    const float longueur = std::sqrt(dX * dX + dN * dN);
    const int pas = (int)std::ceil(longueur / 0.05f);
    if (pas == 0) return;
    const float sx = dX / pas, sn = dN / pas;
    for (int i = 0; i < pas; ++i) {
        if (Libre(X + sx, N + sn, meubles)) { X += sx; N += sn; }
        else if (Libre(X + sx, N, meubles)) X += sx;
        else if (Libre(X, N + sn, meubles)) N += sn;
        else return;
    }
}

} // namespace vr21
