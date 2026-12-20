// =============================================================================
// Panneau.h : un panneau de texte PLACE DANS L'ESPACE de la piece (jalon S3).
// Le texte est compose de pixels (police 5x7 maison, majuscules accentuees) poses sur un mur :
// c'est de la geometrie de la scene, donc il est vu en relief par chaque oeil, masque par les objets,
// et sa lisibilite se calcule (taille angulaire, contraste) sans casque.
// =============================================================================
#pragma once
#include "piece/Geometrie.h"

namespace vr21 {

struct SupportPanneau {
    Axe axe;          // Axe::N : mur nord/sud ; Axe::X : mur est/ouest
    float fixe;       // coordonnee du plan du mur (deja decalee vers la piece)
    int sens;         // normale du panneau, +1 / -1 le long de l'axe, vers la personne qui lit
    float a0;         // coordonnee 'a' du bord GAUCHE du panneau (vu par la personne qui lit)
    int dir;          // +1 si 'a' croit vers la droite du lecteur, -1 sinon
    float hBas;       // hauteur du bord bas (m)
    float largeur, hauteur;
};

struct StylePanneau {
    float pixel = 0.016f;                          // cote d'un pixel de police (m)
    Couleur fond{0.04f, 0.10f, 0.30f};             // bleu nuit
    Couleur texte{1.00f, 0.97f, 0.80f};            // blanc chaud
    Couleur bordure{0.92f, 0.92f, 0.96f};
    float marge = 0.05f;
};

// Pose le panneau (fond, bordure, texte). 'lignes' : UTF-8 (accents francais pris en charge).
void ConstruirePanneau(Constructeur& B, const SupportPanneau& s, const StylePanneau& st,
                       const char* const* lignes, int nb);

// Largeur du texte (m) d'une ligne, et hauteur d'un bloc de n lignes (m).
float LargeurTexte(const char* ligne, float pixel);
float HauteurTexte(int nbLignes, float pixel);

// Lisibilite : angle (degres) sous lequel on voit la hauteur d'une lettre a la distance d (m).
float AngleLettreDeg(float pixel, float distance);
// Rapport de contraste (WCAG) entre deux couleurs : 1 (nul) a 21 (noir/blanc).
float Contraste(const Couleur& a, const Couleur& b);

} // namespace vr21
