#include "reseau/Avatar.h"

namespace vr21 {

namespace {

// Tourne (x,y,z) du repere de la tete (x droite, y haut, -z devant) par son quaternion.
V3 Tourner(const PoseTete& t, float x, float y, float z) {
    const float tx = 2.f * (t.qy * z - t.qz * y), ty = 2.f * (t.qz * x - t.qx * z), tz = 2.f * (t.qx * y - t.qy * x);
    return {x + t.qw * tx + (t.qy * tz - t.qz * ty), y + t.qw * ty + (t.qz * tx - t.qx * tz),
            z + t.qw * tz + (t.qx * ty - t.qy * tx)};
}

// Boite [x0,x1]x[y0,y1]x[z0,z1] du repere de la tete, sommets anti-horaires vus de l'exterieur.
void BoiteOrientee(Constructeur& B, const PoseTete& t, float x0, float x1, float y0, float y1, float z0, float z1,
                   Couleur c) {
    V3 s[8];
    for (int i = 0; i < 8; ++i) {
        const V3 m = Tourner(t, (i & 1) ? x1 : x0, (i & 2) ? y1 : y0, (i & 4) ? z1 : z0);
        s[i] = {t.X + m.x, t.N - m.z, t.H + m.y}; // monde -> PLAN
    }
    static const int faces[6][4] = {
        {0, 4, 6, 2}, {1, 3, 7, 5},  // -x, +x
        {0, 1, 5, 4}, {2, 6, 7, 3},  // -y, +y
        {0, 2, 3, 1}, {4, 5, 7, 6}}; // -z, +z
    static const float ombre[6] = {0.80f, 0.80f, 0.60f, 1.10f, 0.95f, 0.70f};
    for (int f = 0; f < 6; ++f) {
        const V3 p[4] = {s[faces[f][0]], s[faces[f][1]], s[faces[f][2]], s[faces[f][3]]};
        B.Polygone(p, 4, {c.r * ombre[f], c.g * ombre[f], c.b * ombre[f]});
    }
}

} // namespace

void AjouterAvatar(Scene& s, const PoseTete& t, Role role) {
    Constructeur B(&s);
    const Couleur corps = (role == Role::Guide) ? Couleur{0.90f, 0.50f, 0.12f} : Couleur{0.15f, 0.65f, 0.30f};
    BoiteOrientee(B, t, -0.11f, 0.11f, -0.13f, 0.11f, -0.11f, 0.11f, corps);                      // tete
    BoiteOrientee(B, t, -0.09f, 0.09f, -0.03f, 0.04f, -0.14f, -0.11f, {0.08f, 0.08f, 0.10f});     // visiere
    // le buste reste vertical : il ne suit pas l'inclinaison de la tete
    PoseTete droit;
    droit.X = t.X;
    droit.N = t.N;
    droit.H = t.H;
    BoiteOrientee(B, droit, -0.17f, 0.17f, -0.75f, -0.18f, -0.09f, 0.09f, corps);
}

} // namespace vr21
