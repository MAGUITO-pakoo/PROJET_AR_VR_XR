// =============================================================================
// Protocole.h : le message que les deux tetes s'echangent (jalon S4).
// Sans le kit : testable (tests/reseau_test.cpp).
// Position en coordonnees PLAN (X est, N nord, H haut), orientation = quaternion de l'oeil (monde).
// Message de taille fixe, octets en petit-boutiste, quel que soit le compilateur.
// =============================================================================
#pragma once

namespace vr21 {

enum class Role : unsigned char { Aucun = 0, Guide = 1, Visiteur = 2 };

struct PoseTete {
    float X = 0, N = 0, H = 0;
    float qx = 0, qy = 0, qz = 0, qw = 1;
};

struct MessageTete {
    Role role = Role::Aucun;
    unsigned int session = 0; // change a chaque lancement : un redemarrage repart de 0
    unsigned int numero = 0;  // croissant : un datagramme en retard est ignore
    PoseTete pose;
};

constexpr int kTailleMessage = 44;

// Ecrit kTailleMessage octets.
void Coder(const MessageTete& m, unsigned char* octets);
// false si taille, signature, version, role ou valeurs sont invalides.
bool Decoder(const unsigned char* octets, int taille, MessageTete& m);
// Le numero 'nouveau' est-il posterieur a 'dernier' ? (supporte le retour a zero du compteur)
bool PlusRecent(unsigned int nouveau, unsigned int dernier);

} // namespace vr21
