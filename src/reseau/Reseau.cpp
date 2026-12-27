#include "reseau/Reseau.h"

#include "NKNetwork/Transport/NkSocket.h"

#include <chrono>

namespace vr21 {

namespace net = nkentseu::net;

namespace {
constexpr double kPeriode = 1.0 / 30.0; // 30 messages par seconde
constexpr double kSilenceMax = 2.0;     // au-dela, l'autre est considere parti
} // namespace

struct Reseau::Interne {
    net::NkSocket socket;
    net::NkAddress pair; // l'autre machine
    bool pairConnu = false;
};

bool Reseau::Ouvrir(Role role, const char* hote, unsigned short port) {
    Fermer();
    if (role == Role::Aucun) return false;
    if (net::NkSocket::PlatformInit() != net::NkNetResult::NK_NET_OK) return false;
    i_ = new Interne();
    const bool guide = role == Role::Guide;
    if (i_->socket.Create(net::NkAddress::Any(guide ? port : 0), net::NkSocket::Type::NK_UDP) !=
            net::NkNetResult::NK_NET_OK ||
        i_->socket.SetNonBlocking(true) != net::NkNetResult::NK_NET_OK) {
        Fermer();
        return false;
    }
    if (!guide) {
        i_->pair = net::NkAddress(hote, port);
        i_->pairConnu = i_->pair.IsValid();
        if (!i_->pairConnu) {
            Fermer();
            return false;
        }
    }
    role_ = role;
    session_ = (unsigned int)std::chrono::system_clock::now().time_since_epoch().count();
    return true;
}

void Reseau::Fermer() {
    if (i_ != nullptr) {
        i_->socket.Close();
        delete i_;
        i_ = nullptr;
        net::NkSocket::PlatformShutdown();
    }
    role_ = roleAutre_ = Role::Aucun;
    numero_ = dernier_ = envoyes_ = recus_ = sessionAutre_ = 0;
    dernierEnvoi_ = derniereReception_ = -1.0;
}

void Reseau::Envoyer(const PoseTete& pose, double t) {
    if (i_ == nullptr || !i_->pairConnu) return;
    if (dernierEnvoi_ >= 0.0 && t - dernierEnvoi_ < kPeriode) return;
    dernierEnvoi_ = t;
    MessageTete m;
    m.role = role_;
    m.session = session_;
    m.numero = ++numero_;
    m.pose = pose;
    unsigned char octets[kTailleMessage];
    Coder(m, octets);
    if (i_->socket.SendTo(octets, kTailleMessage, i_->pair) == net::NkNetResult::NK_NET_OK) ++envoyes_;
}

void Reseau::Recevoir(double t) {
    if (i_ == nullptr) return;
    // on vide la file (bornee : une image ne doit pas rester bloquee ici)
    for (int n = 0; n < 64; ++n) {
        unsigned char octets[128];
        nkentseu::uint32 taille = 0;
        net::NkAddress de;
        if (i_->socket.RecvFrom(octets, sizeof octets, taille, de) != net::NkNetResult::NK_NET_OK || taille == 0)
            return;
        MessageTete m;
        if (!Decoder(octets, (int)taille, m) || m.role == role_) continue;
        if (role_ == Role::Guide) {
            // un seul visiteur a la fois ; un autre n'est accepte qu'apres 2 s de silence
            if (i_->pairConnu && de != i_->pair && AutrePresent(t)) continue;
            i_->pair = de;
            i_->pairConnu = true;
        } else if (de != i_->pair) {
            continue;
        }
        if (m.session == sessionAutre_ && !PlusRecent(m.numero, dernier_)) continue;
        sessionAutre_ = m.session;
        dernier_ = m.numero;
        autre_ = m.pose;
        roleAutre_ = m.role;
        derniereReception_ = t;
        ++recus_;
    }
}

bool Reseau::AutrePresent(double t) const {
    return derniereReception_ >= 0.0 && t - derniereReception_ < kSilenceMax;
}

} // namespace vr21
