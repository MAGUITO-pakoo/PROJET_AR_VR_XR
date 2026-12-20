#include "interface/PanneauInfo.h"
#include "piece/Cotes.h"

#include <cstdio>
#include <cstring>

namespace vr21 {

const char* const kTexteAccueil[kLignesAccueil] = {
    "BIENVENUE DANS LA CHAMBRE",
    "ZQSD MARCHER, SOURIS VISER",
    "E OU CLIC : SAISIR, POSER",
    "R : TOURNER LE MEUBLE",
};

StylePanneau StylePanneaux() { return StylePanneau(); }

SupportPanneau SupportAccueil() {
    // mur nord, au-dessus de l'armoire (1,90 m) et de l'etagere (1,60 m) ; lu de face en regardant le nord
    SupportPanneau s;
    s.axe = Axe::N;
    s.fixe = cotes::kChambreProfondeur - 0.002f;
    s.sens = -1;
    s.a0 = 0.10f;
    s.dir = +1;
    s.hBas = 1.95f;
    s.largeur = 2.80f;
    s.hauteur = 0.72f;
    return s;
}

SupportPanneau SupportInfoMeuble() {
    // mur est, au-dessus du lit ; en regardant l'est, la droite du lecteur est le SUD : 'a' (N) decroit
    SupportPanneau s;
    s.axe = Axe::X;
    s.fixe = cotes::kChambreLargeur - 0.002f;
    s.sens = -1;
    s.a0 = 2.90f;
    s.dir = -1;
    s.hBas = 1.45f;
    s.largeur = 1.95f;
    s.hauteur = 0.72f;
    return s;
}

void AjouterPanneauAccueil(Scene& sc) {
    Constructeur B(&sc);
    ConstruirePanneau(B, SupportAccueil(), StylePanneaux(), kTexteAccueil, kLignesAccueil);
}

void AjouterPanneauMeuble(Scene& sc, const Mobilier& m) {
    char l1[64], l2[64], l3[64], l4[64];
    const char* lignes[4] = {l1, l2, l3, l4};
    int i = m.Tenu() >= 0 ? m.Tenu() : m.Vise();
    if (i < 0) {
        std::snprintf(l1, sizeof l1, "VISEZ UN MEUBLE");
        std::snprintf(l2, sizeof l2, "POUR VOIR SES");
        std::snprintf(l3, sizeof l3, "DIMENSIONS");
        l4[0] = 0;
    } else {
        const Meuble& mb = m.Obtenir(i);
        char nom[40];
        std::snprintf(nom, sizeof nom, "%s", mb.nom);
        char* point = std::strrchr(nom, '.');
        if (point != nullptr) *point = 0;
        std::snprintf(l1, sizeof l1, "%s : %.24s", m.Tenu() >= 0 ? "EN MAIN" : "VISE", nom);
        std::snprintf(l2, sizeof l2, "%d X %d CM", (int)(mb.demiX * 200.f + 0.5f), (int)(mb.demiN * 200.f + 0.5f));
        std::snprintf(l3, sizeof l3, "HAUTEUR %d CM", (int)(mb.hauteur * 100.f + 0.5f));
        std::snprintf(l4, sizeof l4, "%s", m.Tenu() >= 0 ? (mb.valide ? "POSE POSSIBLE" : "POSE IMPOSSIBLE") : "E : LE SAISIR");
    }
    Constructeur B(&sc);
    ConstruirePanneau(B, SupportInfoMeuble(), StylePanneaux(), lignes, 4);
}

} // namespace vr21
