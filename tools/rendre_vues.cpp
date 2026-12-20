// Outil de verification (Linux/Windows, sans le kit) : rend des vues de la piece en PPM
// depuis les points de vue des photos, pour les comparer a l'oeil aux photos originales.
// Usage : rendre_vues <dossier_sortie>
#include "interface/Rendu.h"
#include "interaction/Mobilier.h"
#include "interface/PanneauInfo.h"
#include "piece/Geometrie.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace vr21;

static void Remplir(std::vector<unsigned char>& im, int W, int H, const Poly2D& p) {
    float ymin = 1e9f, ymax = -1e9f;
    for (int i = 0; i < p.n; ++i) { ymin = std::fmin(ymin, p.y[i]); ymax = std::fmax(ymax, p.y[i]); }
    const unsigned char r = (unsigned char)(std::fmin(1.f, p.couleur.r) * 255), g = (unsigned char)(std::fmin(1.f, p.couleur.g) * 255),
                        b = (unsigned char)(std::fmin(1.f, p.couleur.b) * 255);
    for (int y = std::max(0, (int)std::floor(ymin)); y <= std::min(H - 1, (int)std::ceil(ymax)); ++y) {
        const float yc = y + 0.5f;
        float xs[32]; int nx = 0;
        for (int i = 0; i < p.n; ++i) {
            const int j = (i + 1) % p.n;
            const float y0 = p.y[i], y1 = p.y[j];
            if ((y0 <= yc && y1 > yc) || (y1 <= yc && y0 > yc)) {
                const float t = (yc - y0) / (y1 - y0);
                if (nx < 32) xs[nx++] = p.x[i] + (p.x[j] - p.x[i]) * t;
            }
        }
        for (int a = 0; a < nx; ++a) for (int c = a + 1; c < nx; ++c) if (xs[c] < xs[a]) std::swap(xs[a], xs[c]);
        for (int a = 0; a + 1 < nx; a += 2)
            for (int x = std::max(0, (int)std::floor(xs[a] + 0.5f)); x < std::min(W, (int)std::floor(xs[a + 1] + 0.5f)); ++x) {
                unsigned char* q = &im[(y * W + x) * 3]; q[0] = r; q[1] = g; q[2] = b;
            }
    }
    if (p.avecContour) {
        const unsigned char cr = (unsigned char)(p.contour.r * 255), cg = (unsigned char)(p.contour.g * 255), cb = (unsigned char)(p.contour.b * 255);
        for (int i = 0; i < p.n; ++i) {
            const int j = (i + 1) % p.n;
            const int steps = (int)(std::fmax(std::fabs(p.x[j] - p.x[i]), std::fabs(p.y[j] - p.y[i]))) + 1;
            for (int s = 0; s <= steps; ++s) {
                const float t = (float)s / steps;
                const int x = (int)(p.x[i] + (p.x[j] - p.x[i]) * t), y = (int)(p.y[i] + (p.y[j] - p.y[i]) * t);
                if (x >= 0 && x < W && y >= 0 && y < H) { unsigned char* q = &im[(y * W + x) * 3]; q[0] = cr; q[1] = cg; q[2] = cb; }
            }
        }
    }
}

struct Pt { const char* nom; float X, N, h, lacet, tangage; };

int main(int argc, char** argv) {
    const std::string dossier = argc > 1 ? argv[1] : ".";
    Scene* sc = Scene::Creer();
    ConstruireAppartement(sc);
    AjouterPanneauAccueil(*sc);
    std::printf("faces : %d\n", sc->nombre);
    Mobilier mb;
    const int nm = mb.Charger(argc > 2 ? argv[2] : "assets/meubles");
    Scene* dyn = Scene::Creer();
    mb.ConstruireFaces(*dyn);
    AjouterPanneauMeuble(*dyn, mb);
    std::printf("meubles : %d\n", nm);
    const Pt pts[] = {
        {"v18_chambre_vers_nord", 1.7f, 0.15f, 1.45f, 0.f, 0.f},
        {"v19_chambre_vers_ouest", 2.9f, 1.9f, 1.45f, 90.f, 0.f},
        {"v14_chambre_vers_sud", 1.2f, 2.7f, 1.45f, 180.f, 0.f},
        {"v16_chambre_vers_nordest", 0.9f, 0.4f, 1.45f, -45.f, 0.f},
        {"v15_cuisine_vers_sud", 1.5f, -0.3f, 1.45f, 180.f, 0.f},
        {"v17_cuisine_vers_ouest", 1.8f, -1.0f, 1.45f, 90.f, -10.f},
        {"v13_toilettes_vers_ouest", 1.95f, -2.8f, 1.45f, 90.f, 0.f},
        {"p1_depart_panneau_accueil", 1.7f, 0.6f, 1.6f, 0.f, 8.f},
        {"p2_panneau_meuble_est", 1.0f, 2.0f, 1.6f, -80.f, 5.f},
        {"v12_cuisine_vers_chambre", 0.9f, -1.6f, 1.45f, 0.f, 0.f},
        {"m1_chambre_meublee_sud_ouest", 2.8f, 2.8f, 1.6f, 150.f, -15.f},
        {"m2_chambre_meublee_nord", 1.5f, 0.3f, 1.6f, 15.f, -12.f},
        {"m3_chambre_meublee_est", 0.3f, 1.2f, 1.6f, -90.f, -10.f},
    };
    const int W = 455, H = 800;
    Rendu r;
    for (const Pt& p : pts) {
        Vue v;
        v.position = VersMonde(p.X, p.N, p.h);
        const float th = p.lacet * 3.14159265f / 180.f * 0.5f, ph = p.tangage * 3.14159265f / 180.f * 0.5f;
        // q = qlacet(Y) * qtangage(X)
        const float qy = std::sin(th), qw = std::cos(th), qx2 = std::sin(ph), qw2 = std::cos(ph);
        v.qx = qw * qx2; v.qy = qy * qw2; v.qz = -qy * qx2; v.qw = qw * qw2;
        const float tx = 1.35f, ty = tx * H / W;
        v.gauche = -std::atan(tx); v.droite = std::atan(tx); v.haut = std::atan(ty); v.bas = -std::atan(ty);
        std::vector<unsigned char> im(W * H * 3);
        for (int i = 0; i < W * H; ++i) { im[i * 3] = 160; im[i * 3 + 1] = 205; im[i * 3 + 2] = 240; }
        const int n = r.Preparer(*sc, dyn, v, Panneau{0, 0, (float)W, (float)H});
        for (int i = 0; i < n; ++i) Remplir(im, W, H, r.Polygones()[i]);
        const std::string f = dossier + "/" + p.nom + ".ppm";
        FILE* fp = std::fopen(f.c_str(), "wb");
        std::fprintf(fp, "P6\n%d %d\n255\n", W, H);
        std::fwrite(im.data(), 1, im.size(), fp);
        std::fclose(fp);
        std::printf("%s : %d polygones\n", p.nom, n);
    }
    Scene::Detruire(sc);
    return 0;
}
