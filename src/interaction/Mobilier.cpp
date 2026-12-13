#include "interaction/Mobilier.h"
#include "piece/Cotes.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr21 {

namespace {
// emprise autorisee des meubles : l'interieur de la chambre, a 2 cm des murs
constexpr float kMarge = 0.02f;

V3 Tourne(const V3& p, int q) {
    switch (q & 3) {
        case 1: return {-p.y, p.x, p.z};
        case 2: return {-p.x, -p.y, p.z};
        case 3: return {p.y, -p.x, p.z};
        default: return p;
    }
}
} // namespace

void Mobilier::Recalculer(Meuble& m) const {
    float xm = 0, nm = 0;
    for (int i = 0; i < m.maillage.nf; ++i)
        for (int k = 0; k < m.maillage.f[i].n; ++k) {
            const V3 r = Tourne(m.maillage.f[i].p[k], m.quart);
            if (std::fabs(r.x) > xm) xm = std::fabs(r.x);
            if (std::fabs(r.y) > nm) nm = std::fabs(r.y);
        }
    m.demiX = xm; m.demiN = nm; m.hauteur = m.maillage.hmax;
}

bool Mobilier::Valide(int i) const {
    const Meuble& a = m_[i];
    if (a.X - a.demiX < kMarge - 1e-4f || a.X + a.demiX > cotes::kChambreLargeur - kMarge + 1e-4f) return false;
    if (a.N - a.demiN < kMarge - 1e-4f || a.N + a.demiN > cotes::kChambreProfondeur - kMarge + 1e-4f) return false;
    for (int j = 0; j < n_; ++j) {
        if (j == i) continue;
        const Meuble& b = m_[j];
        if (std::fabs(a.X - b.X) < a.demiX + b.demiX - 0.005f && std::fabs(a.N - b.N) < a.demiN + b.demiN - 0.005f) return false;
    }
    return true;
}

int Mobilier::Charger(const char* dossier) {
    n_ = 0; tenu_ = vise_ = -1;
    char chemin[400];
    std::snprintf(chemin, sizeof chemin, "%s/disposition.txt", dossier);
    FILE* f = std::fopen(chemin, "r");
    if (f == nullptr) return 0;
    char ligne[256];
    while (std::fgets(ligne, sizeof ligne, f) != nullptr && n_ < kMax) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r') continue;
        char nom[40];
        float x, n;
        int q;
        if (std::sscanf(ligne, "%39s %f %f %d", nom, &x, &n, &q) != 4) continue;
        Meuble& m = m_[n_];
        std::snprintf(chemin, sizeof chemin, "%s/%s", dossier, nom);
        if (!ChargerObj(chemin, m.maillage)) { std::printf("[mobilier] echec : %s\n", chemin); continue; }
        std::strncpy(m.nom, nom, 39); m.nom[39] = 0;
        m.X = m.X0 = x; m.N = m.N0 = n; m.quart = m.quart0 = q & 3;
        Recalculer(m);
        ++n_;
    }
    std::fclose(f);
    for (int i = 0; i < n_; ++i) m_[i].valide = Valide(i);
    return n_;
}

int Mobilier::Viser(const V3& o, const V3& d, float portee) {
    vise_ = -1;
    float meilleur = portee;
    for (int i = 0; i < n_; ++i) {
        const Meuble& m = m_[i];
        const float mn[3] = {m.X - m.demiX, m.N - m.demiN, 0.f};
        const float mx[3] = {m.X + m.demiX, m.N + m.demiN, m.hauteur};
        const float org[3] = {o.x, o.y, o.z}, dir[3] = {d.x, d.y, d.z};
        float t0 = 0.f, t1 = meilleur;
        bool ok = true;
        for (int a = 0; a < 3 && ok; ++a) {
            if (std::fabs(dir[a]) < 1e-6f) { if (org[a] < mn[a] || org[a] > mx[a]) ok = false; continue; }
            float ta = (mn[a] - org[a]) / dir[a], tb = (mx[a] - org[a]) / dir[a];
            if (ta > tb) { const float t = ta; ta = tb; tb = t; }
            if (ta > t0) t0 = ta;
            if (tb < t1) t1 = tb;
            if (t0 > t1) ok = false;
        }
        if (ok && t0 < meilleur) { meilleur = t0; vise_ = i; }
    }
    if (vise_ >= 0) distanceTenue_ = meilleur;
    return vise_;
}

bool Mobilier::Saisir(const V3& o, const V3& d) {
    if (tenu_ >= 0) return false;
    if (Viser(o, d, 3.5f) < 0) return false;
    tenu_ = vise_;
    Meuble& m = m_[tenu_];
    m.X0 = m.X; m.N0 = m.N; m.quart0 = m.quart;
    if (distanceTenue_ < 0.9f) distanceTenue_ = 0.9f;
    return true;
}

void Mobilier::Deplacer(const V3& o, const V3& d) {
    if (tenu_ < 0) return;
    Meuble& m = m_[tenu_];
    float x = o.x + d.x * distanceTenue_, n = o.y + d.y * distanceTenue_;
    // on reste dans la chambre (le meuble ne traverse pas les murs)
    const float x0 = m.demiX + kMarge, x1 = cotes::kChambreLargeur - m.demiX - kMarge;
    const float n0 = m.demiN + kMarge, n1 = cotes::kChambreProfondeur - m.demiN - kMarge;
    if (x < x0) { x = x0; }
    if (x > x1) { x = x1; }
    if (n < n0) { n = n0; }
    if (n > n1) { n = n1; }
    m.X = x; m.N = n;
    m.valide = Valide(tenu_);
}

bool Mobilier::Poser() {
    if (tenu_ < 0) return false;
    Meuble& m = m_[tenu_];
    const bool ok = Valide(tenu_);
    if (!ok) { m.X = m.X0; m.N = m.N0; m.quart = m.quart0; Recalculer(m); }
    m.valide = true;
    tenu_ = -1;
    return ok;
}

void Mobilier::Tourner() {
    if (tenu_ < 0) return;
    Meuble& m = m_[tenu_];
    m.quart = (m.quart + 1) & 3;
    Recalculer(m);
    m.valide = Valide(tenu_);
}

bool Mobilier::Bloque(float X, float N, float r) const {
    for (int i = 0; i < n_; ++i) {
        if (i == tenu_) continue;
        const Meuble& m = m_[i];
        if (m.hauteur < 0.25f) continue;
        if (std::fabs(X - m.X) < m.demiX + r && std::fabs(N - m.N) < m.demiN + r) return true;
    }
    return false;
}

void Mobilier::ConstruireFaces(Scene& s) const {
    s.nombre = 0;
    Constructeur B(&s);
    for (int i = 0; i < n_; ++i) {
        const Meuble& m = m_[i];
        float r = 1.f, g = 1.f, b = 1.f;
        if (i == tenu_) { if (m.valide) { r = 1.10f; g = 1.15f; b = 0.80f; } else { r = 1.25f; g = 0.55f; b = 0.55f; } }
        else if (i == vise_) { r = 1.12f; g = 1.12f; b = 1.12f; }
        for (int k = 0; k < m.maillage.nf; ++k) {
            const FaceObj& fo = m.maillage.f[k];
            V3 p[4];
            for (int j = 0; j < fo.n; ++j) {
                const V3 q = Tourne(fo.p[j], m.quart);
                p[j] = {q.x + m.X, q.y + m.N, q.z};
            }
            B.Polygone(p, fo.n, {fo.c.r * r, fo.c.g * g, fo.c.b * b});
        }
    }
}

} // namespace vr21
