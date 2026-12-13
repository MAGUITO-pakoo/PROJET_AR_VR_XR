#include "interface/Rendu.h"

#include <cmath>

namespace vr21 {

namespace {

constexpr float kProche = 0.05f;

// Rotation du vecteur v par le quaternion INVERSE (monde -> repere de l'oeil).
V3 VersOeil(const Vue& u, const V3& m) {
    const float vx = m.x - u.position.x, vy = m.y - u.position.y, vz = m.z - u.position.z;
    const float qx = -u.qx, qy = -u.qy, qz = -u.qz, qw = u.qw; // conjugue
    // t = 2 * cross(q.xyz, v) ; v' = v + w*t + cross(q.xyz, t)
    const float tx = 2.f * (qy * vz - qz * vy);
    const float ty = 2.f * (qz * vx - qx * vz);
    const float tz = 2.f * (qx * vy - qy * vx);
    return {vx + qw * tx + (qy * tz - qz * ty), vy + qw * ty + (qz * tx - qx * tz), vz + qw * tz + (qx * ty - qy * tx)};
}

// Coupe un polygone (x,y) par le demi-plan a*x+b*y <= d.
int CouperPlan2D(const float* xi, const float* yi, int nb, float a, float b, float d, float* xo, float* yo) {
    int m = 0;
    for (int i = 0; i < nb; ++i) {
        const int j = (i + 1) % nb;
        const float si = a * xi[i] + b * yi[i] - d, sj = a * xi[j] + b * yi[j] - d;
        const bool ini = si <= 0.f, inj = sj <= 0.f;
        if (ini && m < 16) { xo[m] = xi[i]; yo[m] = yi[i]; ++m; }
        if (ini != inj && m < 16) {
            const float t = si / (si - sj);
            xo[m] = xi[i] + (xi[j] - xi[i]) * t;
            yo[m] = yi[i] + (yi[j] - yi[i]) * t;
            ++m;
        }
    }
    return m;
}

} // namespace

Rendu::Rendu() {
    polys_ = new Poly2D[kMaxPolys];
    cles_ = new float[kMaxPolys];
    ordre_ = new int[kMaxPolys];
}
Rendu::~Rendu() { delete[] polys_; delete[] cles_; delete[] ordre_; }

int Rendu::Preparer(const Scene& scene0, const Scene* extra, const Vue& vue, const Panneau& pan) {
    const float tg = std::tan(vue.gauche), td = std::tan(vue.droite), th = std::tan(vue.haut), tb = std::tan(vue.bas);
    int total = 0;
    for (int passe = 0; passe < 2; ++passe) {
    const Scene& scene = (passe == 0) ? scene0 : (extra != nullptr ? *extra : scene0);
    if (passe == 1 && extra == nullptr) break;
    for (int fi = 0; fi < scene.nombre && total < kMaxPolys; ++fi) {
        const Face& f = scene[fi];
        // face dos a l'oeil ?
        const float dx = vue.position.x - f.p[0].x, dy = vue.position.y - f.p[0].y, dz = vue.position.z - f.p[0].z;
        if (dx * f.normale.x + dy * f.normale.y + dz * f.normale.z <= 0.f) continue;
        // repere de l'oeil + coupe au plan proche (z <= -kProche)
        V3 e[kMaxSommets];
        for (int i = 0; i < f.n; ++i) e[i] = VersOeil(vue, f.p[i]);
        V3 c[kMaxSommets + 2];
        int m = 0;
        for (int i = 0; i < f.n; ++i) {
            const int j = (i + 1) % f.n;
            const bool ini = e[i].z <= -kProche, inj = e[j].z <= -kProche;
            if (ini) c[m++] = e[i];
            if (ini != inj) {
                const float t = (-kProche - e[i].z) / (e[j].z - e[i].z);
                c[m++] = {e[i].x + (e[j].x - e[i].x) * t, e[i].y + (e[j].y - e[i].y) * t, -kProche};
            }
        }
        if (m < 3) continue;
        float px[16], py[16];
        for (int i = 0; i < m; ++i) {
            const float tx = c[i].x / -c[i].z, ty = c[i].y / -c[i].z;
            const float u = (tx - tg) / (td - tg), v = (th - ty) / (th - tb);
            px[i] = pan.x + u * pan.l;
            py[i] = pan.y + v * pan.h;
        }
        // coupe au panneau
        float ax[16], ay[16];
        int k = CouperPlan2D(px, py, m, -1.f, 0.f, -pan.x, ax, ay); if (k < 3) continue;
        k = CouperPlan2D(ax, ay, k, 1.f, 0.f, pan.x + pan.l, px, py); if (k < 3) continue;
        k = CouperPlan2D(px, py, k, 0.f, -1.f, -pan.y, ax, ay); if (k < 3) continue;
        k = CouperPlan2D(ax, ay, k, 0.f, 1.f, pan.y + pan.h, px, py); if (k < 3) continue;
        // polygone minuscule ? (moins d'un demi-pixel d'aire)
        float aire = 0.f;
        for (int i = 0; i < k; ++i) { const int j = (i + 1) % k; aire += px[i] * py[j] - px[j] * py[i]; }
        if (std::fabs(aire) < 0.5f) continue;
        Poly2D& o = polys_[total];
        o.n = k;
        for (int i = 0; i < k; ++i) { o.x[i] = px[i]; o.y[i] = py[i]; }
        o.couleur = f.couleur;
        o.avecContour = f.avecContour;
        o.contour = f.contour;
        const float ddx = f.centre.x - vue.position.x, ddy = f.centre.y - vue.position.y, ddz = f.centre.z - vue.position.z;
        cles_[total] = std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz) - f.biais;
        ordre_[total] = total;
        ++total;
    }
    }
    // tri decroissant des cles (tri par fusion ascendant simple : insertion sur blocs -> on utilise un tas)
    // tas-max sur cles_ : implementation locale pour eviter la bibliotheque standard.
    auto cle = [&](int i) { return cles_[ordre_[i]]; };
    auto echange = [&](int a, int b) { const int t = ordre_[a]; ordre_[a] = ordre_[b]; ordre_[b] = t; };
    // tas-min : la racine est la plus petite cle ; on extrait vers la fin => ordre decroissant.
    auto descendre = [&](int i, int n) {
        for (;;) {
            int g = 2 * i + 1, d = g + 1, p = i;
            if (g < n && cle(g) < cle(p)) p = g;
            if (d < n && cle(d) < cle(p)) p = d;
            if (p == i) return;
            echange(i, p);
            i = p;
        }
    };
    for (int i = total / 2 - 1; i >= 0; --i) descendre(i, total);
    for (int fin = total - 1; fin > 0; --fin) { echange(0, fin); descendre(0, fin); }
    // ordre_ est maintenant decroissant (plus loin d'abord). Reordonne les polygones.
    static thread_local Poly2D* tmp = nullptr;
    if (tmp == nullptr) tmp = new Poly2D[kMaxPolys];
    for (int i = 0; i < total; ++i) tmp[i] = polys_[ordre_[i]];
    for (int i = 0; i < total; ++i) polys_[i] = tmp[i];
    return total;
}

} // namespace vr21
