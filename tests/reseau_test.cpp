// Test du protocole et de l'avatar, sans le kit.
#include "reseau/Avatar.h"
#include "reseau/Protocole.h"

#include <cmath>
#include <cstdio>

using namespace vr21;

static int echecs = 0;
#define VERIFIE(c) do { if (!(c)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #c); ++echecs; } } while (0)

int main() {
    MessageTete m;
    m.role = Role::Visiteur;
    m.session = 0xCAFEBABEu;
    m.numero = 42;
    m.pose = {1.70f, 0.60f, 1.60f, 0.f, 0.7071f, 0.f, 0.7071f};
    unsigned char o[kTailleMessage];
    Coder(m, o);

    MessageTete r;
    VERIFIE(Decoder(o, kTailleMessage, r));
    VERIFIE(r.role == Role::Visiteur && r.session == m.session && r.numero == 42);
    VERIFIE(r.pose.X == m.pose.X && r.pose.N == m.pose.N && r.pose.H == m.pose.H && r.pose.qw == m.pose.qw);
    VERIFIE(!Decoder(o, kTailleMessage - 1, r)); // message tronque
    o[0] ^= 0xFF;
    VERIFIE(!Decoder(o, kTailleMessage, r)); // mauvaise signature
    o[0] ^= 0xFF;
    m.pose.X = std::nanf("");
    Coder(m, o);
    VERIFIE(!Decoder(o, kTailleMessage, r)); // valeur absurde

    VERIFIE(PlusRecent(2, 1));
    VERIFIE(!PlusRecent(1, 2));             // en retard
    VERIFIE(!PlusRecent(5, 5));             // doublon
    VERIFIE(PlusRecent(1, 0xFFFFFFFFu));    // retour a zero

    // Avatar : 3 boites de 6 faces, et la tete a des normales tournees vers l'exterieur.
    Scene* s = Scene::Creer();
    const PoseTete t{1.5f, 2.0f, 1.6f, 0.f, 0.f, 0.f, 1.f};
    AjouterAvatar(*s, t, Role::Guide);
    VERIFIE(s->nombre == 18);
    const V3 c = VersMonde(t.X, t.N, t.H - 0.01f);
    for (int i = 0; i < 6 && i < s->nombre; ++i) {
        const Face& f = (*s)[i];
        VERIFIE((f.centre.x - c.x) * f.normale.x + (f.centre.y - c.y) * f.normale.y +
                    (f.centre.z - c.z) * f.normale.z > 0.f);
    }
    Scene::Detruire(s);

    std::printf(echecs == 0 ? "reseau_test : OK\n" : "reseau_test : %d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
