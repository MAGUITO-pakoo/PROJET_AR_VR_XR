// =============================================================================
// Reseau.h : deux instances, deux tetes (jalon S4), par NKNetwork (sockets UDP).
// Le GUIDE ecoute sur un port ; le VISITEUR lui ecrit. Le guide apprend l'adresse du visiteur
// au premier message recu. Aucun en-tete reseau ici : winsock reste enferme dans Reseau.cpp.
// =============================================================================
#pragma once
#include "reseau/Protocole.h"

namespace vr21 {

constexpr unsigned short kPortDefaut = 27021;

class Reseau {
public:
    Reseau() = default;
    ~Reseau() { Fermer(); }
    Reseau(const Reseau&) = delete;
    Reseau& operator=(const Reseau&) = delete;

    // hote : adresse du guide (ignoree par le guide). false si le socket ne s'ouvre pas.
    bool Ouvrir(Role role, const char* hote, unsigned short port);
    void Fermer();
    // t : temps en secondes (horloge croissante). Envoie au plus 30 fois par seconde.
    void Envoyer(const PoseTete& pose, double t);
    void Recevoir(double t);
    // Un message valide recu depuis moins de 2 s ?
    bool AutrePresent(double t) const;
    const PoseTete& Autre() const { return autre_; }
    Role RoleAutre() const { return roleAutre_; }
    unsigned int Envoyes() const { return envoyes_; }
    unsigned int Recus() const { return recus_; }

private:
    struct Interne;
    Interne* i_ = nullptr;
    Role role_ = Role::Aucun, roleAutre_ = Role::Aucun;
    PoseTete autre_;
    unsigned int session_ = 0, sessionAutre_ = 0, numero_ = 0, dernier_ = 0;
    unsigned int envoyes_ = 0, recus_ = 0;
    double dernierEnvoi_ = -1.0, derniereReception_ = -1.0;
};

} // namespace vr21
