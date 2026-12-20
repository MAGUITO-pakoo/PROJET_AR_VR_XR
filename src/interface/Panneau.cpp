#include "interface/Panneau.h"

#include <cmath>

namespace vr21 {

namespace {

// Police 5 colonnes x 7 lignes ; un bit par colonne (bit 4 = colonne de gauche).
struct Glyphe { char c; unsigned char r[7]; };

#define R(a, b, c_, d, e, f, g) { a, b, c_, d, e, f, g }
const Glyphe kPolice[] = {
    {'A', R(0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11)}, {'B', R(0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E)},
    {'C', R(0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E)}, {'D', R(0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E)},
    {'E', R(0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F)}, {'F', R(0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10)},
    {'G', R(0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F)}, {'H', R(0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11)},
    {'I', R(0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E)}, {'J', R(0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C)},
    {'K', R(0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11)}, {'L', R(0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F)},
    {'M', R(0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11)}, {'N', R(0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11)},
    {'O', R(0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E)}, {'P', R(0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10)},
    {'Q', R(0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D)}, {'R', R(0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11)},
    {'S', R(0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E)}, {'T', R(0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04)},
    {'U', R(0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E)}, {'V', R(0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04)},
    {'W', R(0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A)}, {'X', R(0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11)},
    {'Y', R(0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04)}, {'Z', R(0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F)},
    {'0', R(0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E)}, {'1', R(0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E)},
    {'2', R(0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F)}, {'3', R(0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E)},
    {'4', R(0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02)}, {'5', R(0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E)},
    {'6', R(0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E)}, {'7', R(0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08)},
    {'8', R(0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E)}, {'9', R(0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C)},
    {'.', R(0, 0, 0, 0, 0, 0, 0x04)},                   {',', R(0, 0, 0, 0, 0, 0x04, 0x08)},
    {':', R(0, 0, 0x04, 0, 0x04, 0, 0)},                {';', R(0, 0, 0x04, 0, 0x04, 0x04, 0x08)},
    {'\'', R(0x04, 0x04, 0x08, 0, 0, 0, 0)},            {'!', R(0x04, 0x04, 0x04, 0x04, 0x04, 0, 0x04)},
    {'?', R(0x0E, 0x11, 0x01, 0x02, 0x04, 0, 0x04)},    {'-', R(0, 0, 0, 0x0E, 0, 0, 0)},
    {'+', R(0, 0x04, 0x04, 0x1F, 0x04, 0x04, 0)},       {'/', R(0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10)},
    {'(', R(0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02)}, {')', R(0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08)},
    {'=', R(0, 0, 0x1F, 0, 0x1F, 0, 0)},                {' ', R(0, 0, 0, 0, 0, 0, 0)},
};
#undef R

const Glyphe* Trouve(char c) {
    for (const Glyphe& g : kPolice) if (g.c == c) return &g;
    return nullptr;
}

enum Accent { SANS = 0, AIGU, GRAVE, CIRC, TREMA };

struct Car { char base; Accent acc; };

// Decode un caractere UTF-8 (francais) ; avance le pointeur. Les minuscules deviennent des majuscules.
Car Suivant(const char*& p) {
    const unsigned char c = (unsigned char)*p++;
    if (c < 0x80) {
        char b = (char)c;
        if (b >= 'a' && b <= 'z') b = (char)(b - 'a' + 'A');
        return {b, SANS};
    }
    if (c == 0xC3 && *p != 0) {
        const unsigned char d = (unsigned char)*p++;
        switch (d) {
            case 0xA9: case 0x89: return {'E', AIGU};
            case 0xA8: case 0x88: return {'E', GRAVE};
            case 0xAA: case 0x8A: return {'E', CIRC};
            case 0xAB: case 0x8B: return {'E', TREMA};
            case 0xA0: case 0x80: return {'A', GRAVE};
            case 0xA2: case 0x82: return {'A', CIRC};
            case 0xAE: case 0x8E: return {'I', CIRC};
            case 0xAF: case 0x8F: return {'I', TREMA};
            case 0xB4: case 0x94: return {'O', CIRC};
            case 0xBB: case 0x9B: return {'U', CIRC};
            case 0xB9: case 0x99: return {'U', GRAVE};
            case 0xA7: case 0x87: return {'C', SANS};
            default: return {'?', SANS};
        }
    }
    return {'?', SANS};
}

constexpr int kAdvance = 6;      // 5 colonnes + 1 d'espace
constexpr int kLigne = 9;        // 1 rangee d'accent + 7 + 1 d'interligne

} // namespace

float LargeurTexte(const char* ligne, float pixel) {
    int n = 0;
    for (const char* p = ligne; *p != 0;) { Suivant(p); ++n; }
    return n > 0 ? (n * kAdvance - 1) * pixel : 0.f;
}

float HauteurTexte(int nbLignes, float pixel) { return (nbLignes * kLigne - 1) * pixel; }

float AngleLettreDeg(float pixel, float distance) {
    const float h = 7.f * pixel;
    return 2.f * std::atan(h / (2.f * distance)) * 180.f / 3.14159265f;
}

static float LinCanal(float c) { return c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
static float Luminance(const Couleur& c) { return 0.2126f * LinCanal(c.r) + 0.7152f * LinCanal(c.g) + 0.0722f * LinCanal(c.b); }

float Contraste(const Couleur& a, const Couleur& b) {
    const float la = Luminance(a), lb = Luminance(b);
    const float hi = la > lb ? la : lb, lo = la > lb ? lb : la;
    return (hi + 0.05f) / (lo + 0.05f);
}

void ConstruirePanneau(Constructeur& B, const SupportPanneau& s, const StylePanneau& st, const char* const* lignes, int nb) {
    // rectangle (a0..a1) dans la direction de lecture -> bornes croissantes de 'a'
    auto bornes = [&](float debut, float fin, float& lo, float& hi) {
        const float x0 = s.a0 + s.dir * debut, x1 = s.a0 + s.dir * fin;
        lo = x0 < x1 ? x0 : x1; hi = x0 < x1 ? x1 : x0;
    };
    float lo, hi;
    // fond et bordure
    Style fond; fond.celluleA = fond.celluleB = 0.30f; fond.biais = 0.50f;
    bornes(0.f, s.largeur, lo, hi);
    B.Rect(s.axe, s.fixe, lo, hi, s.hBas, s.hBas + s.hauteur, s.sens, st.bordure, fond);
    const float e = 0.025f;
    Style fond2 = fond; fond2.biais = 0.60f;
    bornes(e, s.largeur - e, lo, hi);
    B.Rect(s.axe, s.fixe + s.sens * 0.002f, lo, hi, s.hBas + e, s.hBas + s.hauteur - e, s.sens, st.fond, fond2);

    // texte : pixels groupes en segments horizontaux
    Style tx; tx.celluleA = tx.celluleB = 10.f; tx.biais = 0.80f;
    const float plan = s.fixe + s.sens * 0.004f;
    const float px = st.pixel;
    float haut = s.hBas + s.hauteur - st.marge;
    for (int l = 0; l < nb; ++l) {
        const char* p = lignes[l];
        int col = 0;
        const float x0 = st.marge;
        while (*p != 0) {
            const Car c = Suivant(p);
            const Glyphe* g = Trouve(c.base);
            if (g == nullptr) g = Trouve('?');
            // rangee d'accent : rangee 0 ; lettre : rangees 1..7
            for (int rg = 0; rg < 8; ++rg) {
                unsigned char bits = 0;
                if (rg == 0) {
                    switch (c.acc) {
                        case AIGU: bits = 0x02; break;
                        case GRAVE: bits = 0x08; break;
                        case CIRC: bits = 0x04; break;
                        case TREMA: bits = 0x0A; break;
                        default: break;
                    }
                } else bits = g->r[rg - 1];
                if (bits == 0) continue;
                const float v1 = haut - (l * kLigne + rg) * px, v0 = v1 - px;
                int k = 0;
                while (k < 5) {
                    if (!((bits >> (4 - k)) & 1)) { ++k; continue; }
                    int m = k;
                    while (m + 1 < 5 && ((bits >> (4 - (m + 1))) & 1)) ++m;
                    bornes(x0 + (col * kAdvance + k) * px, x0 + (col * kAdvance + m + 1) * px, lo, hi);
                    B.Rect(s.axe, plan, lo, hi, v0, v1, s.sens, st.texte, tx);
                    k = m + 1;
                }
            }
            ++col;
        }
    }
}

} // namespace vr21
