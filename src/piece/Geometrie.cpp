#include "piece/Geometrie.h"

#include <cmath>
#include <cstdlib>
#include <new>

namespace vr21 {

Scene* Scene::Creer() {
    Scene* s = new Scene();
    s->faces = new Face[kMaxFaces];
    s->nombre = 0;
    return s;
}

void Scene::Detruire(Scene* s) {
    if (s == nullptr) return;
    delete[] s->faces;
    delete s;
}

namespace {

V3 Sous(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Vect(const V3& a, const V3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float Pscal(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// Lumiere fixe (monde) : venant d'en haut, un peu du sud-est.
float Eclairage(const V3& n) {
    const float lx = 0.35f, ly = 0.85f, lz = 0.40f;
    const float len = std::sqrt(lx * lx + ly * ly + lz * lz);
    const float d = (n.x * lx + n.y * ly + n.z * lz) / len;
    float f = 0.88f + 0.14f * d;
    if (f < 0.84f) f = 0.84f;
    if (f > 1.00f) f = 1.00f;
    return f;
}

} // namespace

void Constructeur::Ajouter(const V3* plan, int nb, int sens, Axe axe, Couleur c, const Style& st) {
    if (nb < 3 || nb > kMaxSommets || scene_->nombre >= kMaxFaces) return;
    Face& f = scene_->faces[scene_->nombre++];
    f = Face();
    const int nat = (axe == Axe::N) ? -1 : 1; // normale naturelle de l'ordre (a,b) anti-horaire
    f.n = nb;
    for (int i = 0; i < nb; ++i) {
        const int k = (sens == nat) ? i : (nb - 1 - i);
        f.p[i] = VersMonde(plan[k].x, plan[k].y, plan[k].z);
    }
    V3 nrm = Vect(Sous(f.p[1], f.p[0]), Sous(f.p[nb - 1], f.p[0]));
    // normale d'un polygone convexe : on prend deux aretes consecutives non degenerees
    float len = std::sqrt(Pscal(nrm, nrm));
    if (len < 1e-9f) nrm = Vect(Sous(f.p[2], f.p[0]), Sous(f.p[1], f.p[0]));
    len = std::sqrt(Pscal(nrm, nrm));
    if (len > 1e-9f) { nrm.x /= len; nrm.y /= len; nrm.z /= len; }
    f.normale = nrm;
    V3 ctr{0, 0, 0};
    for (int i = 0; i < nb; ++i) { ctr.x += f.p[i].x; ctr.y += f.p[i].y; ctr.z += f.p[i].z; }
    f.centre = {ctr.x / nb, ctr.y / nb, ctr.z / nb};
    f.emissif = st.emissif;
    f.biais = st.biais;
    const float k = st.emissif ? 1.0f : Eclairage(nrm);
    f.couleur = {c.r * k, c.g * k, c.b * k};
    f.avecContour = st.contour;
    f.contour = st.couleurContour;
}

void Constructeur::Rect(Axe axe, float fixe, float a0, float a1, float b0, float b1, int sens,
                        Couleur c, const Style& st) {
    if (a1 - a0 < 1e-5f || b1 - b0 < 1e-5f) return;
    const float cA = st.celluleA > 0.01f ? st.celluleA : 0.5f;
    const float cB = st.celluleB > 0.01f ? st.celluleB : 0.5f;
    const int iA0 = (int)std::floor((a0 - st.decalA) / cA + 1e-4f);
    const int iA1 = (int)std::ceil((a1 - st.decalA) / cA - 1e-4f);
    const int iB0 = (int)std::floor((b0 - st.decalB) / cB + 1e-4f);
    const int iB1 = (int)std::ceil((b1 - st.decalB) / cB - 1e-4f);
    for (int i = iA0; i < iA1; ++i) {
        const float xa = std::fmax(a0, st.decalA + i * cA);
        const float xb = std::fmin(a1, st.decalA + (i + 1) * cA);
        if (xb - xa < 1e-4f) continue;
        for (int j = iB0; j < iB1; ++j) {
            const float ya = std::fmax(b0, st.decalB + j * cB);
            const float yb = std::fmin(b1, st.decalB + (j + 1) * cB);
            if (yb - ya < 1e-4f) continue;
            V3 pl[4];
            const float aa[4] = {xa, xb, xb, xa};
            const float bb[4] = {ya, ya, yb, yb};
            for (int k = 0; k < 4; ++k) {
                switch (axe) {
                    case Axe::X: pl[k] = {fixe, aa[k], bb[k]}; break;   // (X,N,H) = (fixe, a, b)
                    case Axe::N: pl[k] = {aa[k], fixe, bb[k]}; break;   // (X,N,H) = (a, fixe, b)
                    case Axe::H: pl[k] = {aa[k], bb[k], fixe}; break;   // (X,N,H) = (a, b, fixe)
                }
            }
            Couleur col = c;
            if (st.couleur2.r >= 0.f && (((i + j) & 1) != 0)) col = st.couleur2;
            Ajouter(pl, 4, sens, axe, col, st);
        }
    }
}

void Constructeur::Boite(float x0, float x1, float n0, float n1, float h0, float h1, Couleur c, bool emissif,
                         float biais) {
    Style st;
    st.celluleA = st.celluleB = 0.6f;
    st.emissif = emissif;
    st.biais = biais;
    Rect(Axe::X, x0, n0, n1, h0, h1, -1, c, st);
    Rect(Axe::X, x1, n0, n1, h0, h1, +1, c, st);
    Rect(Axe::N, n0, x0, x1, h0, h1, -1, c, st);
    Rect(Axe::N, n1, x0, x1, h0, h1, +1, c, st);
    Rect(Axe::H, h0, x0, x1, n0, n1, -1, c, st);
    Rect(Axe::H, h1, x0, x1, n0, n1, +1, c, st);
}

void Constructeur::Polygone(const V3* plan, int nb, Couleur c) {
    Style st;
    Ajouter(plan, nb, +1, Axe::X, c, st); // Axe::X : normale naturelle +1, ordre conserve
}

void Constructeur::PolyHorizontal(const float* xs, const float* ns, int nb, float h, int sens, Couleur c,
                                  bool contour, Couleur cc) {
    V3 pl[kMaxSommets];
    if (nb > kMaxSommets) nb = kMaxSommets;
    for (int i = 0; i < nb; ++i) pl[i] = {xs[i], ns[i], h};
    Style st;
    st.contour = contour;
    st.couleurContour = cc;
    Ajouter(pl, nb, sens, Axe::H, c, st);
}

namespace {

// Sutherland-Hodgman : demi-plan a*x + b*n <= d.
int Couper(const float* xi, const float* ni, int nb, float a, float b, float d, float* xo, float* no) {
    int m = 0;
    for (int i = 0; i < nb; ++i) {
        const int j = (i + 1) % nb;
        const float si = a * xi[i] + b * ni[i] - d;
        const float sj = a * xi[j] + b * ni[j] - d;
        const bool ini = si <= 0.f, inj = sj <= 0.f;
        if (ini && m < 16) { xo[m] = xi[i]; no[m] = ni[i]; ++m; }
        if (ini != inj && m < 16) {
            const float t = si / (si - sj);
            xo[m] = xi[i] + (xi[j] - xi[i]) * t;
            no[m] = ni[i] + (ni[j] - ni[i]) * t;
            ++m;
        }
    }
    return m;
}

} // namespace

void Constructeur::SolDiagonal(float x0, float x1, float n0, float n1, float h, float t, Couleur c1,
                               Couleur c2, Couleur joint) {
    const float s = 0.70710678f;
    const float e1x = s, e1n = s, e2x = -s, e2n = s;
    const float ox = (x0 + x1) * 0.5f, on = (n0 + n1) * 0.5f; // un carreau centre au milieu de la piece
    // etendue des indices
    float pmin1 = 1e9f, pmax1 = -1e9f, pmin2 = 1e9f, pmax2 = -1e9f;
    const float cx[4] = {x0, x1, x1, x0}, cn[4] = {n0, n0, n1, n1};
    for (int k = 0; k < 4; ++k) {
        const float p1 = (cx[k] - ox) * e1x + (cn[k] - on) * e1n;
        const float p2 = (cx[k] - ox) * e2x + (cn[k] - on) * e2n;
        pmin1 = std::fmin(pmin1, p1); pmax1 = std::fmax(pmax1, p1);
        pmin2 = std::fmin(pmin2, p2); pmax2 = std::fmax(pmax2, p2);
    }
    const int i0 = (int)std::floor(pmin1 / t) - 1, i1 = (int)std::ceil(pmax1 / t) + 1;
    const int j0 = (int)std::floor(pmin2 / t) - 1, j1 = (int)std::ceil(pmax2 / t) + 1;
    // sous-couche de joint : un rectangle unique, tres bas (decale de 1 mm), rendu en premier par le tri
    for (int i = i0; i <= i1; ++i) {
        for (int j = j0; j <= j1; ++j) {
            const float cxm = ox + i * t * e1x + j * t * e2x;
            const float cnm = on + i * t * e1n + j * t * e2n;
            const float hx[4] = {-0.5f * t, 0.5f * t, 0.5f * t, -0.5f * t};
            const float hn[4] = {-0.5f * t, -0.5f * t, 0.5f * t, 0.5f * t};
            float px[16], pn[16], qx[16], qn[16];
            int m = 4;
            for (int k = 0; k < 4; ++k) {
                px[k] = cxm + hx[k] * e1x + hn[k] * e2x;
                pn[k] = cnm + hx[k] * e1n + hn[k] * e2n;
            }
            m = Couper(px, pn, m, -1.f, 0.f, -x0, qx, qn); if (m < 3) continue;
            m = Couper(qx, qn, m, 1.f, 0.f, x1, px, pn);   if (m < 3) continue;
            m = Couper(px, pn, m, 0.f, -1.f, -n0, qx, qn); if (m < 3) continue;
            m = Couper(qx, qn, m, 0.f, 1.f, n1, px, pn);   if (m < 3) continue;
            // aire (rejette les miettes)
            float aire = 0.f;
            for (int k = 0; k < m; ++k) {
                const int l = (k + 1) % m;
                aire += px[k] * pn[l] - px[l] * pn[k];
            }
            if (std::fabs(aire) * 0.5f < 0.002f) continue;
            if (m > kMaxSommets) m = kMaxSommets;
            PolyHorizontal(px, pn, m, h, +1, (((i + j) & 1) != 0) ? c2 : c1, true, joint);
        }
    }
}

} // namespace vr21
