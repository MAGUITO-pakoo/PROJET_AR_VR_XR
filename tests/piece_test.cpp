// Test du noyau de la piece (sans le kit) : g++ -std=c++17 -Isrc tests/piece_test.cpp src/piece/*.cpp src/interface/Rendu.cpp
#include "interface/Rendu.h"
#include "piece/Cotes.h"
#include "piece/Geometrie.h"

#include <cmath>
#include <cstdio>

using namespace vr21;

static int echecs = 0;
#define VERIF(cond, msg) do { if (!(cond)) { std::printf("ECHEC : %s\n", msg); ++echecs; } } while (0)
static bool Proche(float a, float b, float tol = 0.02f) { return std::fabs(a - b) <= tol; }

int main() {
    // 1. coherence des cotes : la largeur totale vaut bien 3,00 m, la profondeur 6,50 m
    static_assert(cotes::kLargeurTotale > 2.99f && cotes::kLargeurTotale < 3.01f, "largeur totale");
    VERIF(Proche(cotes::kProfondeurTotale, 6.50f), "profondeur totale = 6,50 m");
    VERIF(Proche(cotes::kChambreLargeur * cotes::kChambreProfondeur, 9.0f), "chambre = 9 m2");
    VERIF(Proche(cotes::kCuisineLargeur * cotes::kCuisineProfondeur, 3.6f), "cuisine = 3,6 m2");
    VERIF(Proche(cotes::kToiletteLargeur * cotes::kToiletteProfondeur, 3.0f), "toilettes = 3 m2");

    // 2. la scene reproduit les cotes a 2 cm pres : etendue des sols (faces horizontales a H=0)
    Scene* sc = Scene::Creer();
    ConstruireAppartement(sc);
    VERIF(sc->nombre > 1000 && sc->nombre < kMaxFaces, "nombre de faces plausible");
    float xmin = 1e9f, xmax = -1e9f, zmin = 1e9f, zmax = -1e9f, hmax = -1e9f;
    for (int i = 0; i < sc->nombre; ++i) {
        const Face& f = (*sc)[i];
        bool sol = true, dedans = true;
        for (int k = 0; k < f.n; ++k) {
            if (std::fabs(f.p[k].y) > 1e-4f) sol = false;
            if (f.p[k].x < -1.55f) dedans = false; // exclut le balcon
        }
        if (sol && dedans) {
            for (int k = 0; k < f.n; ++k) {
                xmin = std::fmin(xmin, f.p[k].x); xmax = std::fmax(xmax, f.p[k].x);
                zmin = std::fmin(zmin, f.p[k].z); zmax = std::fmax(zmax, f.p[k].z);
            }
        }
        // plafond : aucune face interieure au-dessus de 2,70 m (hors colonnes du balcon)
        if (f.p[0].x > -1.55f) for (int k = 0; k < f.n; ++k) hmax = std::fmax(hmax, f.p[k].y);
    }
    VERIF(Proche(xmax - xmin, 3.00f), "sols : largeur 3,00 m");
    VERIF(Proche(zmax - zmin, 6.50f), "sols : profondeur 6,50 m (chambre+cuisine+toilettes+2 cloisons)");
    VERIF(hmax <= cotes::kHauteurPlafond + 0.01f, "rien au-dessus du plafond");

    // 3. une face est vue de l'interieur : depuis le centre de la chambre, des polygones sont rendus
    Rendu r;
    Vue v;
    v.position = VersMonde(1.5f, 1.5f, 1.6f);
    v.gauche = -1.f; v.droite = 1.f; v.haut = 1.f; v.bas = -1.f;
    const int n = r.Preparer(*sc, v, Panneau{0, 0, 800, 800});
    VERIF(n > 100, "des polygones sont rendus depuis la chambre");
    // deux yeux ecartes de 63 mm donnent des images differentes (stereo)
    Vue g = v, d = v;
    g.position.x -= 0.0315f; d.position.x += 0.0315f;
    r.Preparer(*sc, g, Panneau{0, 0, 800, 800});
    const float xg = r.Polygones()[n / 2].x[0];
    r.Preparer(*sc, d, Panneau{0, 0, 800, 800});
    const float xd = r.Polygones()[n / 2].x[0];
    VERIF(std::fabs(xg - xd) > 0.01f, "les deux yeux different");

    Scene::Detruire(sc);
    std::printf(echecs == 0 ? "OK : tous les tests passent\n" : "%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
