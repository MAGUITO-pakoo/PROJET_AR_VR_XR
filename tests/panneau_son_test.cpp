// Test (sans le kit) : lisibilite des panneaux (taille angulaire, contraste, texte dans le cadre) et
// placement du son (source sur le balcon, plus forte pres du balcon que loin).
// g++ -std=c++17 -Isrc tests/panneau_son_test.cpp src/piece/*.cpp src/interaction/Mobilier.cpp src/interface/Panneau*.cpp
#include "interaction/Mobilier.h"
#include "interaction/Son.h"
#include "interface/PanneauInfo.h"
#include "piece/Cotes.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace vr21;
static int echecs = 0;
#define VERIF(c, m) do { if (!(c)) { std::printf("ECHEC : %s\n", m); ++echecs; } } while (0)

static float Dist(const V3& a, const V3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

int main(int argc, char** argv) {
    const StylePanneau st = StylePanneaux();
    // --- police : accents et minuscules
    VERIF(LargeurTexte("a", st.pixel) == LargeurTexte("A", st.pixel), "minuscule = majuscule");
    VERIF(LargeurTexte("\xC3\xA9" "t" "\xC3\xA9", st.pixel) == LargeurTexte("ETE", st.pixel), "e accent = 1 caractere");

    // --- lisibilite du panneau d'accueil depuis le point de depart (tete a 1,60 m)
    const SupportPanneau a = SupportAccueil();
    for (int i = 0; i < kLignesAccueil; ++i)
        VERIF(LargeurTexte(kTexteAccueil[i], st.pixel) <= a.largeur - 2.f * st.marge - 0.001f, "ligne d'accueil dans le cadre");
    VERIF(HauteurTexte(kLignesAccueil, st.pixel) <= a.hauteur - 2.f * st.marge, "bloc d'accueil dans le cadre");
    const V3 tete = VersMonde(1.70f, 0.60f, cotes::kYeuxHauteur);
    const V3 centre = VersMonde(a.a0 + a.largeur * 0.5f, a.fixe, a.hBas + a.hauteur * 0.5f);
    const float d = Dist(tete, centre);
    const float ang = AngleLettreDeg(st.pixel, d);
    std::printf("panneau d'accueil : distance %.2f m, hauteur de lettre %.1f deg\n", d, ang);
    VERIF(ang >= 2.0f, "lettres vues sous >= 2 degres depuis le depart");
    const float c = Contraste(st.texte, st.fond);
    std::printf("contraste texte/fond : %.1f : 1\n", c);
    VERIF(c >= 7.0f, "contraste >= 7:1 (WCAG AAA)");

    // --- le panneau d'accueil est au-dessus des meubles les plus hauts (rien ne le cache)
    Mobilier mb;
    VERIF(mb.Charger(argc > 1 ? argv[1] : "assets/meubles") >= 5, "meubles charges");
    float plusHaut = 0;
    for (int i = 0; i < mb.Nombre(); ++i) if (mb.Obtenir(i).hauteur > plusHaut) plusHaut = mb.Obtenir(i).hauteur;
    VERIF(a.hBas > plusHaut + 0.03f, "panneau d'accueil au-dessus du meuble le plus haut");
    VERIF(a.hBas + a.hauteur <= cotes::kHauteurPlafond - 0.02f, "panneau sous le plafond");

    // --- toutes les faces du panneau restent dans son cadre
    Scene* sc = Scene::Creer();
    AjouterPanneauAccueil(*sc);
    VERIF(sc->nombre > 150, "le panneau a des faces (fond + pixels de texte)");
    bool dedans = true;
    for (int i = 0; i < sc->nombre; ++i)
        for (int k = 0; k < (*sc)[i].n; ++k) {
            const V3& p = (*sc)[i].p[k];
            const float X = p.x + 1.5f, H = p.y;
            if (X < a.a0 - 1e-3f || X > a.a0 + a.largeur + 1e-3f || H < a.hBas - 1e-3f || H > a.hBas + a.hauteur + 1e-3f) dedans = false;
        }
    VERIF(dedans, "aucune face hors du cadre du panneau");

    // --- panneau "meuble" : vise un meuble -> le texte change
    Scene* dyn = Scene::Creer();
    AjouterPanneauMeuble(*dyn, mb);
    const int sans = dyn->nombre;
    const V3 o{1.5f, 0.45f, 1.6f};
    int iv = -1;
    for (int i = 0; i < mb.Nombre(); ++i) if (std::string(mb.Obtenir(i).nom).find("lit") == 0) iv = i;
    V3 dir{mb.Obtenir(iv).X - o.x, mb.Obtenir(iv).N - o.y, 0.3f - o.z};
    const float l = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir = {dir.x / l, dir.y / l, dir.z / l};
    mb.Viser(o, dir, 4.f);
    VERIF(mb.Vise() == iv, "on vise le lit");
    Scene* dyn2 = Scene::Creer();
    AjouterPanneauMeuble(*dyn2, mb);
    VERIF(dyn2->nombre != sans, "le panneau change quand on vise un meuble");
    std::printf("panneau meuble : %d faces (rien vise) / %d faces (lit vise)\n", sans, dyn2->nombre);

    // --- son : la source est dehors (balcon), plus forte pres du balcon que dans les toilettes
    float sx, sy, sz;
    Son::PositionRue(sx, sy, sz);
    const V3 src{sx, sy, sz};
    VERIF(sx < -1.5f, "la source d'ambiance est sur le balcon (hors de la chambre)");
    auto gain = [&](const V3& oreille) {   // modele INVERSE : min/(min+rolloff*(d-min)), min = 1 m
        const float dd = Dist(src, oreille);
        return dd <= 1.f ? 1.f : 1.f / (1.f + (dd - 1.f));
    };
    const float gBalcon = gain(VersMonde(-0.3f, 0.5f, 1.6f)), gDepart = gain(tete), gWc = gain(VersMonde(1.0f, -2.8f, 1.6f));
    std::printf("gain relatif de l'ambiance : balcon %.2f, depart %.2f, toilettes %.2f\n", gBalcon, gDepart, gWc);
    VERIF(gBalcon > gDepart && gDepart > gWc, "le son s'attenue avec la distance au balcon");
    VERIF(Dist(src, VersMonde(1.0f, -2.8f, 1.6f)) < 12.f, "meme aux toilettes, la source est dans la portee (12 m)");

    Scene::Detruire(sc); Scene::Detruire(dyn); Scene::Detruire(dyn2);
    std::printf(echecs == 0 ? "OK : tous les tests passent\n" : "%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
