// =============================================================================
// VR-21 : la chambre a louer, visitee a distance. Jalon S1.
// Base : l'exemple MonProjetVR du kit R3D 1.1.0 (NKXR en mode SIMULATEUR : aucune
// casque necessaire). Chaque image :
//   1. NKXR   : WaitFrame, BeginFrame, LocateViews (pose + champ de vision de chaque oeil) ;
//   2. piece  : l'appartement (src/piece) est projete pour CHAQUE oeil (src/interface/Rendu) ;
//   3. NKRenderer / Render2D : les polygones tries sont dessines dans la moitie de fenetre de l'oeil ;
//   4. NKXR   : EndFrame.
// Jalon S2 : on MARCHE partout dans l'appartement (ZQSD + souris du simulateur, corriges par des collisions :
// src/interaction/Marche) et on REAMENAGE la chambre : viser un meuble (le point au centre), E ou clic gauche
// pour le saisir puis le poser, R pour le tourner d'un quart de tour. Les 6 meubles sont lus dans
// assets/meubles/*.obj (src/piece/ChargeurObj). Pose refusee (mur/meuble) : le meuble revient en place.
// Jalon S3 : un PANNEAU lisible dans l'espace (mur nord : les commandes ; mur est : le meuble vise, ses
// dimensions) et un SON place (ambiance de rue sur le balcon, 'toc' a la pose d'un meuble ; NKAudio).
// Arguments : --images N | --duree S (secondes, protocole de mesure) | --ipd M (metres, ex 0.065)
//             --metre (affiche le metre virtuel de 1 m) | --assets DOSSIER (defaut : assets/meubles)
// Jalon S4 : DEUX TETES (src/reseau, NKNetwork). --guide ecoute ; --visiteur ADRESSE rejoint le guide ;
//             --port P (defaut 27021). Sans ces options, l'application tourne seule comme avant.
// Variables : NK_XR_SIM_POSE="lacet,tangage,x,y,z" fige la tete ; NK_GFX_BACKEND, NK_GPU.
// Simulateur : souris/clavier dans la fenetre (voir LISEZMOI du kit) pour bouger la tete.
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

#include "interface/FrameTiming.h"
#include "interface/Rendu.h"
#include "interaction/Marche.h"
#include "interaction/Mobilier.h"
#include "interaction/Son.h"
#include "interface/PanneauInfo.h"
#include "piece/Cotes.h"
#include "piece/Geometrie.h"
#include "reseau/Avatar.h"
#include "reseau/Reseau.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR21-ChambreALouer"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

    struct Options {
        uint64 images = 0;
        float64 duree = 0.0;
        float32 ipd = 0.063f;
        char assets[260] = "assets/meubles";
        bool metre = false;   // --metre : affiche le metre virtuel de 1 m (preuve des cotes)
        vr21::Role role = vr21::Role::Aucun;   // --guide ou --visiteur ADRESSE
        char hote[64] = "127.0.0.1";
        uint16 port = vr21::kPortDefaut;
    };

    Options LireOptions(const NkEntryState &state) {
        Options o;
        for (usize i = 0; i < state.args.Size(); ++i) {
            // options sans valeur
            if (state.args[i] == "--metre") o.metre = true;
            if (state.args[i] == "--guide") o.role = vr21::Role::Guide;
            if (i + 1 >= state.args.Size()) break;
            uint64 n = 0;
            if (state.args[i] == "--visiteur") {
                o.role = vr21::Role::Visiteur;
                std::snprintf(o.hote, sizeof o.hote, "%s", state.args[i + 1].CStr());
            }
            if (state.args[i] == "--port" && state.args[i + 1].ToUInt64(n) && n > 0 && n < 65536) o.port = (uint16)n;
            if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) o.images = n;
            if (state.args[i] == "--duree" && state.args[i + 1].ToUInt64(n)) o.duree = (float64)n;
            if (state.args[i] == "--assets") std::snprintf(o.assets, sizeof o.assets, "%s", state.args[i + 1].CStr());
            if (state.args[i] == "--ipd") {
                const float64 v = std::atof(state.args[i + 1].CStr());
                if (v > 0.04 && v < 0.09) o.ipd = (float32)v;
            }
        }
        return o;
    }

    vr21::Vue VersVue(const nkxr::NkXrView &v) {
        vr21::Vue u;
        u.position = { v.position.x, v.position.y, v.position.z };
        u.qx = v.orientation.x; u.qy = v.orientation.y; u.qz = v.orientation.z; u.qw = v.orientation.w;
        u.gauche = v.fov.angleLeft; u.droite = v.fov.angleRight; u.haut = v.fov.angleUp; u.bas = v.fov.angleDown;
        return u;
    }

    // Oeil : decalage (dx,dz) de la tete corrigee par les collisions par rapport a la tete du simulateur.
    void DessinerOeil(NkRender2D *r2d, vr21::Rendu &rendu, const vr21::Scene &scene, const vr21::Scene &mobilier,
                      const nkxr::NkXrView &vue, float dx, float dy, float dz, const vr21::Panneau &p) {
        r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.63f, 0.80f, 0.94f, 1.f }); // ciel
        vr21::Vue v = VersVue(vue);
        v.position.x += dx;
        v.position.z += dz;
        v.position.y += dy;
        const int n = rendu.Preparer(scene, &mobilier, v, p);
        const vr21::Poly2D *polys = rendu.Polygones();
        for (int i = 0; i < n; ++i) {
            const vr21::Poly2D &q = polys[i];
            const NkVec4f c = { q.couleur.r, q.couleur.g, q.couleur.b, 1.f };
            for (int k = 1; k + 1 < q.n; ++k)
                r2d->FillTriangle({ q.x[0], q.y[0] }, { q.x[k], q.y[k] }, { q.x[k + 1], q.y[k + 1] }, c);
            if (q.avecContour) {
                const NkVec4f cc = { q.contour.r, q.contour.g, q.contour.b, 1.f };
                for (int k = 0; k < q.n; ++k) {
                    const int m = (k + 1) % q.n;
                    r2d->DrawLine({ q.x[k], q.y[k] }, { q.x[m], q.y[m] }, cc, 1.f);
                }
            }
        }
        // reticule de visee au centre de l'oeil
        const float cx = p.x + p.l * 0.5f, cy = p.y + p.h * 0.5f;
        r2d->FillRect({ cx - 8.f, cy - 1.f, 16.f, 2.f }, { 1.f, 1.f, 1.f, 0.9f });
        r2d->FillRect({ cx - 1.f, cy - 8.f, 2.f, 16.f }, { 1.f, 1.f, 1.f, 0.9f });
        r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.1f, 0.1f, 0.12f, 1.f }, 2.f);
    }

    // Vecteur (vx,vy,vz) tourne par l'orientation de l'oeil (monde).
    vr21::V3 Pivote(const nkxr::NkXrView &v, float vx, float vy, float vz) {
        const float qx = v.orientation.x, qy = v.orientation.y, qz = v.orientation.z, qw = v.orientation.w;
        const float tx = 2.f * (qy * vz - qz * vy), ty = 2.f * (qz * vx - qx * vz), tz = 2.f * (qx * vy - qy * vx);
        const float fx = vx + qw * tx + (qy * tz - qz * ty);
        const float fy = vy + qw * ty + (qz * tx - qx * tz);
        const float fz = vz + qw * tz + (qx * ty - qy * tx);
        return { fx, fy, fz };
    }

    // Direction du regard en PLAN (X est, N nord, H haut) ; l'avant d'une tete sans rotation est -Z (nord).
    vr21::V3 RegardPlan(const nkxr::NkXrView &v) {
        const vr21::V3 m = Pivote(v, 0.f, 0.f, -1.f);
        return { m.x, -m.z, m.y };
    }

} // namespace

int nkmain(const NkEntryState &state) {
    const Options opt = LireOptions(state);

    NkWindowConfig cfg;
    cfg.title = opt.role == vr21::Role::Guide      ? "VR-21 - GUIDE"
                : opt.role == vr21::Role::Visiteur ? "VR-21 - VISITEUR"
                                                   : "VR-21 - La chambre a louer (NKXR + NKRenderer)";
    cfg.width = 1280;
    cfg.height = 640;
    cfg.centered = true;
    cfg.vsync = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        logger.Errorf("[VR21] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }

    // Session XR : simulateur. La tete demarre dans la chambre, pres du mur des trois ouvertures,
    // face au nord (vers la fenetre et le mur du fond). L'IPD est reglable : --ipd 0.065.
    nkxr::NkXrSessionDesc xd;
    xd.window = &fenetre;
    xd.ipdMeters = opt.ipd;
    // Le guide demarre plus au nord : au lancement, le visiteur le voit devant lui.
    const bool estGuide = opt.role == vr21::Role::Guide;
    const vr21::V3 depart = vr21::VersMonde(estGuide ? 1.55f : 1.70f, estGuide ? 2.25f : 0.60f,
                                            vr21::cotes::kYeuxHauteur);
    xd.simulator.position = { depart.x, depart.y, depart.z };
    xd.simulator.eyeHeightMeters = vr21::cotes::kYeuxHauteur;
    xd.simulator.moveSpeed = 1.5f;
    nkxr::NkXrApplyEnvOverrides(xd);
    nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
    if (session == nullptr) {
        logger.Errorf("[VR21] la session XR a ete refusee\n");
        return 2;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        logger.Errorf("[VR21] aucune API graphique disponible\n");
        nkxr::NkXrSession::Destroy(session);
        return 3;
    }
    NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        logger.Errorf("[VR21] le renderer n'a pas pu s'initialiser\n");
        nkxr::NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 4;
    }
    logger.Infof("[VR21] API graphique : %s ; systeme XR : %s ; IPD : %.1f mm\n", NkGraphicsApiName(devInit.api),
                 session->GetSystemInfo().systemName, (double)opt.ipd * 1000.0);

    // La piece, construite une seule fois.
    vr21::Scene *scene = vr21::Scene::Creer();
    vr21::ConstruireAppartement(scene, opt.metre);
    vr21::AjouterPanneauAccueil(*scene);
    vr21::Rendu rendu;
    logger.Infof("[VR21] %d faces dans la scene\n", scene->nombre);

    // Le mobilier : lu dans les fichiers .obj (essaie quelques dossiers courants).
    vr21::Mobilier mobilier;
    int nbMeubles = mobilier.Charger(opt.assets);
    if (nbMeubles == 0) {
        const char *autres[] = { "../assets/meubles", "../../assets/meubles", "../../../assets/meubles" };
        for (const char *d : autres) { nbMeubles = mobilier.Charger(d); if (nbMeubles > 0) break; }
    }
    logger.Infof("[VR21] %d meubles charges depuis les fichiers OBJ\n", nbMeubles);
    if (nbMeubles == 0) logger.Errorf("[VR21] aucun meuble : lancez depuis le dossier du projet ou donnez --assets\n");
    vr21::Scene *dyn = vr21::Scene::Creer();

    // Le son : assets/sons/ est a cote de assets/meubles/ (memes dossiers essayes).
    vr21::Son son;
    {
        char dossierSons[300];
        std::snprintf(dossierSons, sizeof dossierSons, "%s", opt.assets);
        char *m = std::strstr(dossierSons, "meubles");
        if (m != nullptr) std::snprintf(m, 8, "sons");
        bool ok = son.Ouvrir(dossierSons);
        const char *autres[] = { "assets/sons", "../assets/sons", "../../assets/sons", "../../../assets/sons" };
        for (const char *d : autres) { if (ok) break; ok = son.Ouvrir(d); }
        logger.Infof("[VR21] son : %s\n", ok ? "actif (ambiance de rue sur le balcon)" : "inactif");
    }
    // Le reseau (jalon S4).
    vr21::Reseau reseau;
    bool autreAvant = false;
    if (opt.role != vr21::Role::Aucun) {
        if (reseau.Ouvrir(opt.role, opt.hote, opt.port))
            logger.Infof("[VR21] reseau : %s, port UDP %u\n", estGuide ? "guide (en attente)" : opt.hote,
                         (unsigned)opt.port);
        else
            logger.Errorf("[VR21] reseau : ouverture impossible (port %u deja pris ? adresse fausse ?)\n",
                          (unsigned)opt.port);
    }
    bool initTete = false, eAvant = false, rAvant = false;
    float simX = 0, simN = 0, userX = 0, userN = 0; // tete du simulateur / tete corrigee (PLAN)

    const float32 demi = (float32)devInit.width * 0.5f;
    const vr21::Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
                                                            { demi, 0.f, demi, (float32)devInit.height } };
    nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
    uint64 image = 0, vuesLocalisees = 0;
    vr21::FrameTiming chrono;     // la mesure du jalon S1 : temps d'image
    vr21::FrameTiming chronoTotal;
    const auto debut = std::chrono::steady_clock::now();
    auto dernierRapport = debut;
    float hRef = 0.f;
    float saut = 0.f, vSaut = 0.f, decY = 0.f;
    bool espaceAvant = false;
    auto tPrec = std::chrono::steady_clock::now();
    bool tourne = true;
    while (tourne && fenetre.IsOpen()) {
        const auto t0 = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(t0 - tPrec).count();
        tPrec = t0;
        if (dt > 0.05f) dt = 0.05f;   // pas de saut enorme apres une image lente
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        nkxr::NkXrEvent xe;
        while (session->PollEvent(xe)) {
            if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
                session->Begin();
        }
        if (!tourne) break;

        bool vuesOk = false;
        nkxr::NkXrFrameState fs;
        const bool xrImage = session->WaitFrame(fs);
        if (xrImage) {
            session->BeginFrame();
            const nkxr::NkXrSpace espace(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
            vuesOk = session->LocateViews(espace, fs.predictedDisplayTime, vues);
            if (vuesOk) ++vuesLocalisees;
        }

        float decX = 0.f, decZ = 0.f;
        if (vuesOk) {
            // 1. deplacement : le simulateur bouge la tete librement ; on rejoue son DELTA a travers les collisions.
            const float teteX = (vues[0].position.x + vues[1].position.x) * 0.5f + 1.5f;
            const float teteN = -(vues[0].position.z + vues[1].position.z) * 0.5f;
            // Premiere image : le simulateur ignore la position de depart demandee (il part de l'origine du
            // monde). On place donc la tete corrigee nous-memes : le guide au nord, les autres au sud.
            if (!initTete) {
                simX = teteX; simN = teteN;
                userX = estGuide ? 1.55f : 1.70f;
                userN = estGuide ? 2.25f : 0.60f;
                initTete = true;
            }
            const NkEventState &entres = NkEvents().GetInputState();   // deplace ici (retire la ligne plus bas)

            const float teteHBrut = (vues[0].position.y + vues[1].position.y) * 0.5f;
            const bool espace = entres.keyboard.IsKeyPressed(NkKey::NK_SPACE);
            if (espace && !espaceAvant && saut <= 0.f) vSaut = 3.0f;   // ~46 cm de hauteur max
            espaceAvant = espace;
            vSaut -= 9.81f * dt;
            saut += vSaut * dt;
            if (saut <= 0.f) { saut = 0.f; vSaut = 0.f; }
            const float teteH = vr21::cotes::kYeuxHauteur + saut;
            decY = teteH - teteHBrut;
            vr21::Marche::Deplacer(userX, userN, teteX - simX, teteN - simN, &mobilier);
            simX = teteX; simN = teteN;
            decX = userX - teteX;
            decZ = -(userN - teteN);
            // 2. interaction : regard, saisie, pose, rotation
            const vr21::V3 origine{ userX, userN, teteH };
            {    // les oreilles suivent la tete corrigee (monde : x = X - 1,5 ; y = H ; z = -N)
                const vr21::V3 av = Pivote(vues[0], 0.f, 0.f, -1.f), ha = Pivote(vues[0], 0.f, 1.f, 0.f);
                son.Oreilles(userX - 1.5f, teteH, -userN, av.x, av.y, av.z, ha.x, ha.y, ha.z);
            }
            const vr21::V3 dir = RegardPlan(vues[0]);
            const NkEventState &entrees = NkEvents().GetInputState();
            const bool eMaintenant = entrees.keyboard.IsKeyPressed(NkKey::NK_E) || entrees.mouse.IsLeftDown();
            const bool rMaintenant = entrees.keyboard.IsKeyPressed(NkKey::NK_R);
            if (mobilier.Tenu() < 0) mobilier.Viser(origine, dir, 3.5f);
            if (eMaintenant && !eAvant) {
                if (mobilier.Tenu() >= 0) {
                    const int iT = mobilier.Tenu();
                    const bool ok = mobilier.Poser();
                    { const vr21::Meuble &mt = mobilier.Obtenir(iT); const vr21::V3 w = vr21::VersMonde(mt.X, mt.N, mt.hauteur * 0.5f); son.Toc(w.x, w.y, w.z); }
                    logger.Infof("[VR21] meuble %s\n", ok ? "pose" : "pose refusee : retour a sa place");
                } else if (mobilier.Saisir(origine, dir)) {
                    logger.Infof("[VR21] meuble saisi : %s\n", mobilier.Obtenir(mobilier.Tenu()).nom);
                    { const vr21::Meuble &mt = mobilier.Obtenir(mobilier.Tenu()); const vr21::V3 w = vr21::VersMonde(mt.X, mt.N, mt.hauteur * 0.5f); son.Toc(w.x, w.y, w.z); }
                }
            }
            if (rMaintenant && !rAvant) mobilier.Tourner();
            eAvant = eMaintenant; rAvant = rMaintenant;
            mobilier.Deplacer(origine, dir);
            mobilier.ConstruireFaces(*dyn);
            vr21::AjouterPanneauMeuble(*dyn, mobilier);
            // 3. reseau : on recoit la tete de l'autre, on envoie la notre, on la dessine.
            const double tReseau = std::chrono::duration<double>(t0 - debut).count();
            reseau.Recevoir(tReseau);
            vr21::PoseTete moi;
            moi.X = userX; moi.N = userN; moi.H = teteH;
            moi.qx = vues[0].orientation.x; moi.qy = vues[0].orientation.y;
            moi.qz = vues[0].orientation.z; moi.qw = vues[0].orientation.w;
            reseau.Envoyer(moi, tReseau);
            const bool autre = reseau.AutrePresent(tReseau);
            // trop pres (moins de 35 cm), on verrait l'interieur de sa tete : on ne la dessine pas
            const float ex = reseau.Autre().X - userX, en = reseau.Autre().N - userN;
            if (autre && ex * ex + en * en > 0.35f * 0.35f) vr21::AjouterAvatar(*dyn, reseau.Autre(), reseau.RoleAutre());
            if (autre != autreAvant) {
                logger.Infof("[VR21] reseau : l'autre tete %s\n", autre ? "est arrivee" : "ne repond plus");
                autreAvant = autre;
            }
        }

        if (rEcran->BeginFrame()) {
            if (auto *r2d = rEcran->GetRender2D()) {
                for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
                    if (vuesOk)
                        DessinerOeil(r2d, rendu, *scene, *dyn, vues[oeil], decX, decY, decZ, panneaux[oeil]);
                    else
                        r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
                                      { 0.2f, 0.05f, 0.05f, 1.f });
                }
            }
            rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
            rEcran->EndFrame();
        }
        if (xrImage) {
            nkxr::NkXrFrameEndInfo fe;
            fe.displayTime = fs.predictedDisplayTime;
            session->EndFrame(fe);
        }

        const auto t1 = std::chrono::steady_clock::now();
        const float ms = std::chrono::duration<float, std::milli>(t1 - t0).count();
        chrono.SampleFrame(ms);
        chronoTotal.SampleFrame(ms);
        if (t1 - dernierRapport >= std::chrono::seconds(1)) {
            logger.Infof("[VR21] %.1f FPS | moy %.2f ms | min %.2f | max %.2f | %lu images\n", (double)chrono.Fps(),
                         (double)chrono.AverageMilliseconds(), (double)chrono.MinimumMilliseconds(),
                         (double)chrono.MaximumMilliseconds(), chrono.SampleCount());
            chrono.Reset();
            if (opt.role != vr21::Role::Aucun) {
                const vr21::PoseTete &a = reseau.Autre();
                logger.Infof("[VR21] reseau : %u envoyes, %u recus | autre : X %.2f N %.2f H %.2f\n",
                             reseau.Envoyes(), reseau.Recus(), (double)a.X, (double)a.N, (double)a.H);
            }
            dernierRapport = t1;
        }
        ++image;
        if (opt.images != 0 && image >= opt.images) tourne = false;
        if (opt.duree > 0.0 && std::chrono::duration<double>(t1 - debut).count() >= opt.duree) tourne = false;
    }

    // Resume a recopier dans MESURES.md (machine, methode et date a ajouter a la main).
    logger.Infof("[VR21] RESUME : %lu images | moy %.3f ms | %.1f FPS | min %.3f ms | max %.3f ms | IPD %.1f mm\n",
                 chronoTotal.SampleCount(), (double)chronoTotal.AverageMilliseconds(), (double)chronoTotal.Fps(),
                 (double)chronoTotal.MinimumMilliseconds(), (double)chronoTotal.MaximumMilliseconds(),
                 (double)opt.ipd * 1000.0);
    reseau.Fermer();
    son.Fermer();
    vr21::Scene::Detruire(dyn);
    vr21::Scene::Detruire(scene);
    nkxr::NkXrSession::Destroy(session);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return vuesLocalisees > 0 ? 0 : 5;
}
