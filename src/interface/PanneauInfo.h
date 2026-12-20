// Panneaux de la chambre (jalon S3) : le panneau d'accueil (fixe, mur nord) et le panneau "meuble" (mur est),
// dont le texte suit le meuble que l'on vise ou que l'on tient.
#pragma once
#include "interaction/Mobilier.h"
#include "interface/Panneau.h"

namespace vr21 {

// Supports (coordonnees PLAN) : voir Cotes.h / docs/PIECE.md.
SupportPanneau SupportAccueil();
SupportPanneau SupportInfoMeuble();
StylePanneau StylePanneaux();
constexpr int kLignesAccueil = 4;
extern const char* const kTexteAccueil[kLignesAccueil];

// Panneau d'accueil : fixe, construit avec la piece.
void AjouterPanneauAccueil(Scene& s);
// Panneau "meuble" : a reconstruire a chaque image dans la scene mobile (apres Mobilier::ConstruireFaces).
void AjouterPanneauMeuble(Scene& s, const Mobilier& m);

} // namespace vr21
