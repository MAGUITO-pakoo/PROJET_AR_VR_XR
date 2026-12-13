// Test (sans le kit) : chargement OBJ, marche avec collisions, visee/saisie/pose des meubles.
// g++ -std=c++17 -Isrc tests/interaction_test.cpp src/piece/*.cpp src/interaction/*.cpp
#include "interaction/Marche.h"
#include "interaction/Mobilier.h"
#include "piece/Cotes.h"

#include <cmath>
#include <cstdio>
#include <cstring>

using namespace vr21;
static int echecs = 0;
#define VERIF(c, m) do { if (!(c)) { std::printf("ECHEC : %s\n", m); ++echecs; } } while (0)

// marche en ligne droite par pas de 5 cm (comme le fera le simulateur image par image)
static void Aller(float& X, float& N, float cx, float cn, const Mobilier* mb) {
    for (int i = 0; i < 400; ++i) {
        const float dx = cx - X, dn = cn - N, d = std::sqrt(dx * dx + dn * dn);
        if (d < 0.02f) return;
        const float s = d < 0.05f ? d : 0.05f;
        Marche::Deplacer(X, N, dx / d * s, dn / d * s, mb);
    }
}

int main(int argc, char** argv) {
    const char* dossier = argc > 1 ? argv[1] : "assets/meubles";
    Mobilier mb;
    const int nb = mb.Charger(dossier);
    VERIF(nb >= 5, "au moins 5 meubles charges depuis des fichiers");
    for (int i = 0; i < nb; ++i) {
        VERIF(mb.Obtenir(i).maillage.nf >= 6, "chaque meuble a des faces");
        VERIF(mb.Obtenir(i).valide, "disposition initiale valide (dans la chambre, sans chevauchement)");
    }
    std::printf("%d meubles : ", nb);
    for (int i = 0; i < nb; ++i) std::printf("%s(%dx%d cm) ", mb.Obtenir(i).nom, (int)(mb.Obtenir(i).demiX * 200), (int)(mb.Obtenir(i).demiN * 200));
    std::printf("\n");

    // --- marche : on va partout, on ne traverse rien
    float X = 1.7f, N = 0.45f;   // point de depart
    VERIF(Marche::Libre(X, N, &mb), "le depart est libre");
    Aller(X, N, 1.5f, 0.3f, &mb); Aller(X, N, 1.5f, -1.0f, &mb);
    VERIF(X > 0.2f && X < 1.8f && N < -0.3f && N > -1.7f, "chambre -> cuisine par la porte");
    Aller(X, N, 1.0f, -2.6f, &mb);
    VERIF(N > -1.75f, "la cloison cuisine/toilettes arrete");
    Aller(X, N, 0.3f, -1.0f, &mb); Aller(X, N, -1.0f, -1.0f, &mb);
    VERIF(X >= 0.19f, "le mur ouest de la cuisine arrete");
    X = 2.55f; N = 0.3f;
    Aller(X, N, 2.55f, -2.85f, &mb); Aller(X, N, 1.0f, -2.85f, &mb);
    VERIF(X < 1.5f && N < -2.4f, "chambre -> couloir -> toilettes par la porte");
    Aller(X, N, 1.0f, -3.9f, &mb);
    VERIF(N >= -3.31f, "le mur sud des toilettes arrete");
    X = 1.7f; N = 0.45f;
    Aller(X, N, 0.5f, 0.5f, &mb); Aller(X, N, -0.8f, 0.5f, &mb);
    VERIF(X < -0.5f, "chambre -> balcon par la porte-fenetre");
    Aller(X, N, -3.0f, 0.5f, &mb);
    VERIF(X >= -1.06f, "le garde-corps arrete");
    X = 1.5f; N = 2.0f;
    Aller(X, N, -0.8f, 2.0f, &mb);
    VERIF(X >= 0.19f, "le mur ouest (fenetre) arrete");
    X = 1.5f; N = 1.0f;
    Aller(X, N, 1.5f, 5.0f, &mb);
    VERIF(N <= 3.0f, "le mur nord arrete (ou un meuble)");

    // --- saisie : on vise la valise depuis la tete (1,6 m), on la prend, on la pose ailleurs
    const V3 tete{1.5f, 0.45f, 1.6f};
    int iv = -1;
    for (int i = 0; i < nb; ++i) if (std::strstr(mb.Obtenir(i).nom, "valise") != nullptr) iv = i;
    const Meuble& v = mb.Obtenir(iv);
    V3 dir{v.X - tete.x, v.N - tete.y, 0.2f - tete.z};
    const float l = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir = {dir.x / l, dir.y / l, dir.z / l};
    VERIF(mb.Viser(tete, dir, 4.f) == iv, "on vise la valise");
    VERIF(mb.Saisir(tete, dir), "on saisit la valise");
    // vise la zone libre pres du mur sud-est (sol) : (2.5, 0.5)
    V3 d2{2.5f - tete.x, 0.5f - tete.y, 0.f - tete.z};
    const float l2 = std::sqrt(d2.x * d2.x + d2.y * d2.y + d2.z * d2.z);
    d2 = {d2.x / l2, d2.y / l2, d2.z / l2};
    mb.Deplacer(tete, d2);
    const float xv = mb.Obtenir(iv).X;
    VERIF(mb.Poser(), "pose acceptee dans un espace libre");
    VERIF(std::fabs(mb.Obtenir(iv).X - xv) < 1e-4f, "la valise reste ou on l'a posee");
    VERIF(mb.Obtenir(iv).X != 1.5f || mb.Obtenir(iv).N != 0.95f, "la valise a bien bouge");
    // pose refusee : on pousse la valise dans le lit -> retour a l'ancienne place
    const float xa = mb.Obtenir(iv).X, na = mb.Obtenir(iv).N;
    V3 dl{2.5f - tete.x, 1.95f - tete.y, 0.3f - tete.z};
    const float l3 = std::sqrt(dl.x * dl.x + dl.y * dl.y + dl.z * dl.z);
    dl = {dl.x / l3, dl.y / l3, dl.z / l3};
    V3 dv{xa - tete.x, na - tete.y, 0.2f - tete.z};
    const float l4 = std::sqrt(dv.x * dv.x + dv.y * dv.y + dv.z * dv.z);
    dv = {dv.x / l4, dv.y / l4, dv.z / l4};
    VERIF(mb.Saisir(tete, dv), "on resaisit la valise");
    mb.Deplacer(tete, dl);
    VERIF(!mb.Obtenir(iv).valide, "sur le lit : position invalide signalee");
    VERIF(!mb.Poser(), "pose refusee");
    VERIF(std::fabs(mb.Obtenir(iv).X - xa) < 1e-4f && std::fabs(mb.Obtenir(iv).N - na) < 1e-4f, "retour a l'ancienne place");

    // --- rotation : le bureau (0,60 x 1,20) tourne d'un quart de tour
    int ib = -1;
    for (int i = 0; i < nb; ++i) if (std::strstr(mb.Obtenir(i).nom, "bureau") != nullptr) ib = i;
    const float hx = mb.Obtenir(ib).demiX, hn = mb.Obtenir(ib).demiN;
    V3 db{mb.Obtenir(ib).X - tete.x, mb.Obtenir(ib).N - tete.y, 0.7f - tete.z};
    const float l5 = std::sqrt(db.x * db.x + db.y * db.y + db.z * db.z);
    db = {db.x / l5, db.y / l5, db.z / l5};
    VERIF(mb.Saisir(tete, db), "on saisit le bureau");
    mb.Tourner();
    VERIF(std::fabs(mb.Obtenir(ib).demiX - hn) < 1e-3f && std::fabs(mb.Obtenir(ib).demiN - hx) < 1e-3f, "emprise tournee");
    mb.Poser();

    std::printf(echecs == 0 ? "OK : tous les tests passent\n" : "%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
