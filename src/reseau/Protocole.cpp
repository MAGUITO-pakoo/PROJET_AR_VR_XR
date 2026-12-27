#include "reseau/Protocole.h"

#include <cstring>

namespace vr21 {

namespace {

constexpr unsigned int kSignature = 0x31325256u; // "VR21"
constexpr unsigned char kVersion = 1;

void Ecrire32(unsigned char*& p, unsigned int v) {
    for (int i = 0; i < 4; ++i) *p++ = (unsigned char)(v >> (8 * i));
}
unsigned int Lire32(const unsigned char*& p) {
    unsigned int v = 0;
    for (int i = 0; i < 4; ++i) v |= (unsigned int)(*p++) << (8 * i);
    return v;
}
void EcrireF(unsigned char*& p, float f) {
    unsigned int v;
    std::memcpy(&v, &f, 4);
    Ecrire32(p, v);
}
float LireF(const unsigned char*& p) {
    const unsigned int v = Lire32(p);
    float f;
    std::memcpy(&f, &v, 4);
    return f;
}
// Rejette aussi NaN et infini (toute comparaison avec NaN est fausse).
bool Borne(float f) { return f > -100.f && f < 100.f; }

} // namespace

void Coder(const MessageTete& m, unsigned char* octets) {
    unsigned char* p = octets;
    Ecrire32(p, kSignature);
    *p++ = kVersion;
    *p++ = (unsigned char)m.role;
    *p++ = 0;
    *p++ = 0;
    Ecrire32(p, m.session);
    Ecrire32(p, m.numero);
    const PoseTete& t = m.pose;
    const float v[7] = {t.X, t.N, t.H, t.qx, t.qy, t.qz, t.qw};
    for (float f : v) EcrireF(p, f);
}

bool Decoder(const unsigned char* octets, int taille, MessageTete& m) {
    if (taille != kTailleMessage) return false;
    const unsigned char* p = octets;
    if (Lire32(p) != kSignature) return false;
    if (*p++ != kVersion) return false;
    const unsigned char role = *p++;
    if (role != (unsigned char)Role::Guide && role != (unsigned char)Role::Visiteur) return false;
    p += 2;
    MessageTete r;
    r.role = (Role)role;
    r.session = Lire32(p);
    r.numero = Lire32(p);
    float v[7];
    for (float& f : v) {
        f = LireF(p);
        if (!Borne(f)) return false;
    }
    r.pose = {v[0], v[1], v[2], v[3], v[4], v[5], v[6]};
    m = r;
    return true;
}

bool PlusRecent(unsigned int nouveau, unsigned int dernier) {
    const unsigned int ecart = nouveau - dernier;
    return ecart != 0 && ecart < 0x80000000u;
}

} // namespace vr21
