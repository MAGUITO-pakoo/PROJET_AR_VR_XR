// =============================================================================
// Cotes.h : LA source unique des dimensions de la piece (en metres).
//
// Convention du plan : X = est, N = nord, H = hauteur. Origine = angle sud-ouest
// INTERIEUR de la chambre (contre le mur du balcon et le mur des trois ouvertures).
// Statut de chaque valeur : voir docs/PIECE.md (colonne "Statut").
//   [releve]  = lu sur le plan manuscrit ou annonce par l'equipe ;
//   [estime]  = deduit des photos (carrelage, portes standard...) : A CONFIRMER
//               AU METRE RUBAN avant la remise du jalon.
// Pour corriger une cote, on ne modifie QUE ce fichier.
// =============================================================================
#pragma once

namespace vr21 {
namespace cotes {

// --- Volume general --------------------------------------------------------
constexpr float kEpaisseurMur   = 0.10f;  // [estime] cloisons et murs
constexpr float kHauteurPlafond = 2.70f;  // [estime] photos : ~2,6 a 2,8 m (l'equipe avait note 3,00 m)

// --- Chambre ---------------------------------------------------------------
constexpr float kChambreLargeur    = 3.00f; // [releve] plan : 3,00 m (axe est-ouest)
constexpr float kChambreProfondeur = 3.00f; // [releve] plan : 3,00 m (axe sud-nord)

// --- Cuisine (au sud de la chambre, cote ouest) ------------------------------
constexpr float kCuisineLargeur    = 2.00f; // [estime] 3,00 - couloir 0,90 - cloison 0,10
constexpr float kCuisineProfondeur = 1.80f; // [releve] plan : 1,80 m

// --- Toilettes (au sud de la cuisine) ---------------------------------------
constexpr float kToiletteLargeur    = 2.00f; // [estime] meme largeur que la cuisine
constexpr float kToiletteProfondeur = 1.50f; // [releve] plan : 1,50 m

// --- Couloir (cote est, du mur des ouvertures jusqu'au fond) ---------------------
constexpr float kCouloirLargeur = 0.90f;    // [releve] plan : 0,90 m

// --- Portes ------------------------------------------------------------------
constexpr float kPorteLargeur = 0.90f;      // [estime] porte-fenetre balcon, cuisine, couloir
constexpr float kPorteHauteur = 2.05f;      // [estime]
constexpr float kPorteToiletteLargeur = 0.80f; // [releve] equipe : 0,80 m
constexpr float kPorteToiletteHauteur = 2.00f; // [releve] equipe : 2,00 m

// --- Fenetres ------------------------------------------------------------------
constexpr float kFenChambreLargeur = 1.20f; // [estime] photos (l'equipe avait note 0,80 m)
constexpr float kFenChambreHauteur = 1.20f; // [estime]
constexpr float kFenChambreAllege  = 0.80f; // [estime]
constexpr float kFenCuisineLargeur = 0.60f; // [releve] equipe : 0,60 m
constexpr float kFenCuisineHauteur = 0.60f; // [estime]
constexpr float kFenCuisineAllege  = 1.35f; // [estime] au-dessus du plan de travail
constexpr float kFenToiletteLargeur = 0.60f; // [releve] equipe : 0,60 m
constexpr float kFenToiletteHauteur = 0.60f; // [estime]
constexpr float kFenToiletteAllege  = 1.30f; // [estime]

// --- Equipements ----------------------------------------------------------------
constexpr float kPlanTravailHauteur    = 0.85f; // [estime]
constexpr float kPlanTravailProfondeur = 0.60f; // [estime]
constexpr float kPlinthe = 0.08f;               // [estime]
constexpr float kTailleCarreauSol = 0.40f;      // [estime] carreaux poses en diagonale
constexpr float kYeuxHauteur = 1.60f;           // hauteur des yeux de la tete virtuelle

// --- Grandeurs deduites (ne pas editer) ----------------------------------------
constexpr float kLargeurTotale = kCuisineLargeur + kEpaisseurMur + kCouloirLargeur; // = 3,00
constexpr float kProfondeurTotale =
    kChambreProfondeur + kEpaisseurMur + kCuisineProfondeur + kEpaisseurMur + kToiletteProfondeur; // = 6,50

} // namespace cotes
} // namespace vr21
