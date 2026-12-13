// =============================================================================
// Mobilier.h : les meubles de la chambre, charges depuis assets/meubles/*.obj,
// que l'on vise (regard), saisit, deplace, tourne et pose. Sans le kit : testable.
// Repere : PLAN (X est, N nord, H haut), comme src/piece.
// =============================================================================
#pragma once
#include "piece/ChargeurObj.h"
#include "piece/Geometrie.h"

namespace vr21 {

struct Meuble {
    char nom[40] = {0};
    Maillage maillage;
    float X = 0, N = 0;     // centre de l'emprise
    int quart = 0;          // rotation en quarts de tour (0..3), sens anti-horaire vu d'en haut
    float X0 = 0, N0 = 0;   // position avant saisie (retour si la pose est refusee)
    int quart0 = 0;
    float demiX = 0, demiN = 0, hauteur = 0; // emprise APRES rotation
    bool valide = true;
};

class Mobilier {
public:
    static constexpr int kMax = 12;
    // Lit <dossier>/disposition.txt puis chaque .obj liste. Retourne le nombre de meubles charges.
    int Charger(const char* dossier);
    int Nombre() const { return n_; }
    const Meuble& Obtenir(int i) const { return m_[i]; }
    int Tenu() const { return tenu_; }
    int Vise() const { return vise_; }

    // Rayon de visee (origine et direction en PLAN). Met a jour Vise() ; retourne l'indice ou -1.
    int Viser(const V3& origine, const V3& dir, float portee);
    bool Saisir(const V3& origine, const V3& dir);          // saisit le meuble vise
    void Deplacer(const V3& origine, const V3& dir);        // le meuble tenu suit le regard
    bool Poser();                                           // true si pose, false si refusee (retour a l'ancienne place)
    void Tourner();                                         // quart de tour du meuble tenu
    // Un cercle de rayon r centre en (X,N) heurte-t-il un meuble ? (pour la marche)
    bool Bloque(float X, float N, float r) const;
    // Regenere les faces de tous les meubles dans la scene (teinte : vise / tenu / pose refusee).
    void ConstruireFaces(Scene& s) const;

private:
    void Recalculer(Meuble& m) const;
    bool Valide(int i) const;
    Meuble m_[kMax];
    int n_ = 0, tenu_ = -1, vise_ = -1;
    float distanceTenue_ = 1.5f;
};

} // namespace vr21
