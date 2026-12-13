// =============================================================================
// PieceModele.cpp : l'appartement tel que le montrent le plan et les 9 photos.
//
//   Plan (nord en haut, X = est) :
//
//        +-------------------------+   N = 3,00
//        |        CHAMBRE          |
//   O  ~ |   3,00 x 3,00 m         |   mur ouest : porte-fenetre du balcon + fenetre
//        |                         |
//        +--porte--cuisine--couloir+   N = 0   (mur "des trois ouvertures")
//        | CUISINE   |c|  COULOIR  |
//        | 2,00x1,80 |l|  0,90 m   |
//        +-----------+o+           |
//        | TOILETTES |i|           |
//        | 2,00x1,50 |s|           |
//        +-----------+-+-----------+   N = -3,50
//
// Les cotes viennent de Cotes.h ; les details (prises, grilles, poutres...) viennent
// des photos et sont places a 5 cm pres : ils sont signales [photo] dans docs/PIECE.md.
// =============================================================================
#include "piece/Cotes.h"
#include "piece/Geometrie.h"

namespace vr21 {

namespace {

namespace K = cotes;

// ---- palette (releve a l'oeil sur les photos) --------------------------------
const Couleur kPeinture{0.94f, 0.94f, 0.96f};
const Couleur kPlafond{0.97f, 0.97f, 0.98f};
const Couleur kPlintheC{0.78f, 0.60f, 0.36f};
const Couleur kSolBeigeA{0.86f, 0.73f, 0.54f};
const Couleur kSolBeigeB{0.83f, 0.70f, 0.51f};
const Couleur kJointSol{0.55f, 0.43f, 0.30f};
const Couleur kSolCuisineA{0.64f, 0.56f, 0.46f};
const Couleur kSolCuisineB{0.61f, 0.53f, 0.43f};
const Couleur kJointCuisine{0.38f, 0.32f, 0.26f};
const Couleur kSolWcA{0.90f, 0.90f, 0.88f};
const Couleur kSolWcB{0.87f, 0.87f, 0.85f};
const Couleur kJointWc{0.45f, 0.45f, 0.47f};
const Couleur kCarreauCuisineA{0.91f, 0.77f, 0.60f};
const Couleur kCarreauCuisineB{0.88f, 0.73f, 0.55f};
const Couleur kJointMur{0.97f, 0.90f, 0.80f};
const Couleur kBleuA{0.36f, 0.48f, 0.84f};
const Couleur kBleuB{0.40f, 0.52f, 0.87f};
const Couleur kJointBleu{0.82f, 0.86f, 0.95f};
const Couleur kLambris{0.74f, 0.80f, 0.94f};
const Couleur kBois{0.64f, 0.27f, 0.08f};
const Couleur kFer{0.07f, 0.07f, 0.08f};
const Couleur kAlu{0.66f, 0.68f, 0.70f};
const Couleur kVitre{0.58f, 0.75f, 0.86f};
const Couleur kVitreDepolie{0.80f, 0.86f, 0.90f};
const Couleur kGranit{0.72f, 0.68f, 0.60f};
const Couleur kInox{0.66f, 0.69f, 0.72f};
const Couleur kPorcelaine{0.96f, 0.96f, 0.94f};
const Couleur kTerreCuite{0.86f, 0.47f, 0.26f};
const Couleur kPierre{0.80f, 0.62f, 0.55f};
const Couleur kPlaque{0.95f, 0.95f, 0.95f};
const Couleur kLampe{1.00f, 1.00f, 0.96f};

struct Ouv { float a0, a1, h0, h1; };

enum class Fini { PEINT, PEINT_PLINTHE, CARR_CUISINE, CARR_BLEU };

// Une surface rectangulaire dans un plan, avec son fini.
void Surface(Constructeur& B, Axe axe, float fixe, float a0, float a1, float b0, float b1, int sens, Fini fini) {
    if (a1 - a0 < 1e-4f || b1 - b0 < 1e-4f) return;
    Style p;
    p.celluleA = p.celluleB = 0.5f;
    switch (fini) {
    case Fini::PEINT:
        B.Rect(axe, fixe, a0, a1, b0, b1, sens, kPeinture, p);
        break;
    case Fini::PEINT_PLINTHE: {
        const float hp = K::kPlinthe;
        if (b0 < hp - 1e-4f) {
            Style sp; sp.celluleA = 0.5f; sp.celluleB = 1.f;
            B.Rect(axe, fixe, a0, a1, b0, (b1 < hp ? b1 : hp), sens, kPlintheC, sp);
        }
        if (b1 > hp + 1e-4f) B.Rect(axe, fixe, a0, a1, (b0 > hp ? b0 : hp), b1, sens, kPeinture, p);
        break;
    }
    case Fini::CARR_CUISINE: {
        const float hc = 2.30f;
        Style t; t.celluleA = 0.30f; t.celluleB = 0.45f; t.couleur2 = kCarreauCuisineB;
        t.contour = true; t.couleurContour = kJointMur;
        if (b0 < hc) B.Rect(axe, fixe, a0, a1, b0, (b1 < hc ? b1 : hc), sens, kCarreauCuisineA, t);
        if (b1 > hc) B.Rect(axe, fixe, a0, a1, (b0 > hc ? b0 : hc), b1, sens, kPeinture, p);
        break;
    }
    case Fini::CARR_BLEU: {
        Style t; t.celluleA = 0.25f; t.celluleB = 0.40f; t.couleur2 = kBleuB;
        t.contour = true; t.couleurContour = kJointBleu;
        B.Rect(axe, fixe, a0, a1, b0, b1, sens, kBleuA, t);
        break;
    }
    }
}

// Un mur (une face) troue par des ouvertures triees par a croissant.
void Mur(Constructeur& B, Axe axe, float fixe, float a0, float a1, float hauteur, int sens, Fini fini,
         const Ouv* ouv, int nb) {
    float curseur = a0;
    for (int i = 0; i < nb; ++i) {
        Surface(B, axe, fixe, curseur, ouv[i].a0, 0.f, hauteur, sens, fini);
        Surface(B, axe, fixe, ouv[i].a0, ouv[i].a1, 0.f, ouv[i].h0, sens, fini);
        Surface(B, axe, fixe, ouv[i].a0, ouv[i].a1, ouv[i].h1, hauteur, sens, fini);
        curseur = ouv[i].a1;
    }
    Surface(B, axe, fixe, curseur, a1, 0.f, hauteur, sens, fini);
}

// Embrasure (epaisseur du mur) d'une ouverture dans un mur perpendiculaire a X (ouest/est).
// e0..e1 : etendue en X de l'epaisseur ; a = N.
void EmbrasureX(Constructeur& B, float e0, float e1, const Ouv& o, Couleur c, bool seuil) {
    Style s; s.celluleA = s.celluleB = 0.6f;
    B.Rect(Axe::N, o.a0, e0, e1, o.h0, o.h1, +1, c, s);   // montant sud : regarde le nord
    B.Rect(Axe::N, o.a1, e0, e1, o.h0, o.h1, -1, c, s);   // montant nord : regarde le sud
    B.Rect(Axe::H, o.h1, e0, e1, o.a0, o.a1, -1, c, s);   // linteau
    if (seuil) B.Rect(Axe::H, o.h0, e0, e1, o.a0, o.a1, +1, c, s); // appui
}
// Idem pour un mur perpendiculaire a N ; a = X.
void EmbrasureN(Constructeur& B, float e0, float e1, const Ouv& o, Couleur c, bool seuil) {
    Style s; s.celluleA = s.celluleB = 0.6f;
    B.Rect(Axe::X, o.a0, e0, e1, o.h0, o.h1, +1, c, s);   // montant ouest : regarde l'est
    B.Rect(Axe::X, o.a1, e0, e1, o.h0, o.h1, -1, c, s);   // montant est : regarde l'ouest
    B.Rect(Axe::H, o.h1, o.a0, o.a1, e0, e1, -1, c, s);   // linteau
    if (seuil) B.Rect(Axe::H, o.h0, o.a0, o.a1, e0, e1, +1, c, s);
}

void Plaque(Constructeur& B, float x, float n, float h, int cote /*0=O 1=E 2=S(N-) 3=N(N+)*/, float l = 0.08f) {
    // petite plaque (prise/interrupteur) collee a un mur
    const float e = 0.012f, d = l * 0.5f;
    switch (cote) {
    case 0: B.Boite(x, x + e, n - d, n + d, h - d, h + d, kPlaque, false, 0.25f); break;
    case 1: B.Boite(x - e, x, n - d, n + d, h - d, h + d, kPlaque, false, 0.25f); break;
    case 2: B.Boite(x - d, x + d, n, n + e, h - d, h + d, kPlaque, false, 0.25f); break;
    default: B.Boite(x - d, x + d, n - e, n, h - d, h + d, kPlaque, false, 0.25f); break;
    }
}

// Grille en fer forge (barreaux + traverses + petits enroulements) devant une ouverture.
// plan : mur ouest (X) : x fixe ; a = N.
void GrilleOuest(Constructeur& B, float x0, float x1, float n0, float n1, float h0, float h1, float pas) {
    const float s = 0.007f;
    for (float n = n0 + pas * 0.5f; n < n1; n += pas) B.Boite(x0, x1, n - s, n + s, h0, h1, kFer, false, 0.2f);
    const float hh = h1 - h0;
    for (int k = 0; k <= 3; ++k) {
        const float h = h0 + hh * k / 3.f;
        B.Boite(x0, x1, n0, n1, h - s, h + s, kFer, false, 0.2f);
    }
    // enroulements : petits carres noirs alternes (rappel des volutes des photos)
    for (float n = n0 + pas; n < n1 - pas * 0.5f; n += pas * 2.f) {
        for (int k = 0; k < 3; ++k) {
            const float h = h0 + hh * (0.18f + 0.32f * k);
            B.Boite(x0, x1, n - 0.03f, n + 0.03f, h - 0.03f, h + 0.03f, kFer, false, 0.2f);
        }
    }
}

void AjouterBalcon(Constructeur& B) {
    // Dalle en terre cuite, au-dela du mur ouest (X < -0,10).
    const float x0 = -1.35f, x1 = -0.10f, n0 = -0.22f, n1 = 2.15f;
    B.SolDiagonal(x0, x1, n0, n1, 0.f, 0.30f, kTerreCuite, {0.83f, 0.43f, 0.23f}, {0.55f, 0.28f, 0.16f});
    // garde-corps : lisse en bois + barreaux fer
    B.Boite(x0 - 0.04f, x0 + 0.04f, n0, n1, 0.93f, 1.00f, kBois);
    B.Boite(x0, x1, n1 - 0.04f, n1 + 0.04f, 0.93f, 1.00f, kBois);
    B.Boite(x0, x1, n0 - 0.04f, n0 + 0.04f, 0.93f, 1.00f, kBois);
    for (float n = n0 + 0.1f; n < n1; n += 0.11f) B.Boite(x0 - 0.01f, x0 + 0.01f, n - 0.012f, n + 0.012f, 0.10f, 0.93f, kFer);
    for (float x = x0 + 0.1f; x < x1; x += 0.11f) {
        B.Boite(x - 0.012f, x + 0.012f, n1 - 0.01f, n1 + 0.01f, 0.10f, 0.93f, kFer);
        B.Boite(x - 0.012f, x + 0.012f, n0 - 0.01f, n0 + 0.01f, 0.10f, 0.93f, kFer);
    }
    // colonnes en pierre aux deux angles exterieurs
    B.Boite(x0 - 0.10f, x0 + 0.15f, n0 - 0.12f, n0 + 0.13f, 0.f, 2.95f, kPierre);
    B.Boite(x0 - 0.10f, x0 + 0.15f, n1 - 0.13f, n1 + 0.12f, 0.f, 2.95f, kPierre);
    // le "dehors" : sol lointain vert et quelques toits (reperes de profondeur)
    Style t; t.celluleA = t.celluleB = 8.f;
    B.Rect(Axe::H, -7.0f, -60.f, -2.f, -40.f, 40.f, +1, {0.40f, 0.55f, 0.28f}, t);
    B.Boite(-30.f, -24.f, -8.f, -1.f, -7.f, -2.f, {0.78f, 0.42f, 0.28f});
    B.Boite(-38.f, -30.f, 8.f, 15.f, -7.f, -3.f, {0.88f, 0.84f, 0.76f});
    B.Boite(-26.f, -20.f, 14.f, 20.f, -7.f, -4.f, {0.72f, 0.38f, 0.26f});
    B.Boite(-45.f, -36.f, -14.f, -6.f, -7.f, -1.f, {0.90f, 0.88f, 0.80f});
}

void AjouterChambre(Constructeur& B, bool metreVirtuel) {
    const float H = K::kHauteurPlafond;
    const float L = K::kChambreLargeur, P = K::kChambreProfondeur;

    // ---- sol et plafond
    B.SolDiagonal(0.f, L, 0.f, P, 0.f, K::kTailleCarreauSol, kSolBeigeA, kSolBeigeB, kJointSol);
    { Style s; B.Rect(Axe::H, H, 0.f, L, 0.f, P, -1, kPlafond, s); }

    // ---- mur ouest (balcon + fenetre)
    const Ouv ouest[2] = {
        {0.05f, 0.05f + K::kPorteLargeur, 0.f, K::kPorteHauteur},
        {1.30f, 1.30f + K::kFenChambreLargeur, K::kFenChambreAllege, K::kFenChambreAllege + K::kFenChambreHauteur}};
    Mur(B, Axe::X, 0.f, 0.f, P, H, +1, Fini::PEINT_PLINTHE, ouest, 2);
    EmbrasureX(B, -K::kEpaisseurMur, 0.f, ouest[0], kPeinture, false);
    EmbrasureX(B, -K::kEpaisseurMur, 0.f, ouest[1], kPeinture, true);
    // exterieur du mur ouest (vu depuis le balcon)
    {
        const Ouv ex[2] = {ouest[0], ouest[1]};
        Mur(B, Axe::X, -K::kEpaisseurMur, 0.f, P, H, -1, Fini::PEINT, ex, 2);
    }
    // cadre noir de la porte-fenetre
    {
        const Ouv& o = ouest[0];
        B.Boite(-0.07f, -0.02f, o.a0, o.a0 + 0.04f, 0.f, o.h1, kFer);
        B.Boite(-0.07f, -0.02f, o.a1 - 0.04f, o.a1, 0.f, o.h1, kFer);
        B.Boite(-0.07f, -0.02f, o.a0, o.a1, o.h1 - 0.04f, o.h1, kFer);
        // vantail ouvert a 90 deg, charniere cote sud, plaque contre le mur des ouvertures
        const float lx0 = 0.02f, lx1 = 0.02f + K::kPorteLargeur - 0.04f;
        B.Boite(lx0, lx1, 0.03f, 0.07f, 0.f, 1.02f, {0.13f, 0.13f, 0.14f});   // soubassement plein
        B.Boite(lx0, lx1, 0.03f, 0.07f, 1.02f, 2.02f, {0.55f, 0.70f, 0.78f}); // partie vitree
        B.Boite(lx0, lx1, 0.06f, 0.075f, 1.00f, 1.04f, kFer);
        B.Boite(lx0, lx1, 0.06f, 0.075f, 1.98f, 2.02f, kFer);
        B.Boite(lx0, lx0 + 0.04f, 0.06f, 0.075f, 1.0f, 2.02f, kFer);
        B.Boite(lx1 - 0.04f, lx1, 0.06f, 0.075f, 1.0f, 2.02f, kFer);
        for (float x = lx0 + 0.09f; x < lx1 - 0.04f; x += 0.075f) B.Boite(x - 0.01f, x + 0.01f, 0.06f, 0.08f, 1.04f, 1.98f, kFer);
        for (int k = 0; k < 4; ++k) {
            const float h = 1.20f + 0.2f * k;
            B.Boite(lx0, lx1, 0.06f, 0.08f, h - 0.01f, h + 0.01f, kFer);
        }
        B.Boite(lx1 - 0.14f, lx1 - 0.02f, 0.06f, 0.10f, 1.00f, 1.04f, kInox);  // poignee
    }
    // fenetre : cadre alu, deux vantaux, grille en fer forge cote chambre
    {
        const Ouv& o = ouest[1];
        const float f = 0.045f;
        B.Boite(-0.08f, -0.03f, o.a0, o.a0 + f, o.h0, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.08f, -0.03f, o.a1 - f, o.a1, o.h0, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.08f, -0.03f, o.a0, o.a1, o.h0, o.h0 + f, kAlu, false, 0.2f);
        B.Boite(-0.08f, -0.03f, o.a0, o.a1, o.h1 - f, o.h1, kAlu, false, 0.2f);
        const float m = (o.a0 + o.a1) * 0.5f;
        B.Boite(-0.08f, -0.03f, m - 0.03f, m + 0.03f, o.h0, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.065f, -0.055f, o.a0 + f, o.a1 - f, o.h0 + f, o.h1 - f, kVitre, false, 0.15f);
        GrilleOuest(B, 0.0f, 0.02f, o.a0 + f, o.a1 - f, o.h0 + f, o.h1 - f, 0.14f);
    }
    // tringle a rideau en fer forge au-dessus de la fenetre (mur ouest) + supports
    B.Boite(0.08f, 0.11f, 0.00f, P, 2.30f, 2.33f, kFer, false, 0.1f);
    const float supports[3] = {0.20f, 1.50f, 2.80f};
    for (float n : supports) B.Boite(0.0f, 0.11f, n - 0.03f, n + 0.03f, 2.27f, 2.36f, kFer, false, 0.1f);

    // ---- mur nord (prises basses, interrupteur)
    Mur(B, Axe::N, P, 0.f, L, H, -1, Fini::PEINT_PLINTHE, nullptr, 0);
    Plaque(B, 0.35f, P, 0.30f, 3, 0.10f);   // prise double
    Plaque(B, 0.75f, P, 0.30f, 3, 0.07f);   // prise simple
    Plaque(B, 2.00f, P, 1.20f, 3, 0.07f);   // interrupteur

    // ---- mur est
    Mur(B, Axe::X, L, -K::kCuisineProfondeur - K::kEpaisseurMur - K::kEpaisseurMur - K::kToiletteProfondeur, P, H, -1,
        Fini::PEINT_PLINTHE, nullptr, 0);

    // ---- mur sud (les trois ouvertures), face chambre
    const Ouv sud[2] = {{1.05f, 1.95f, 0.f, K::kPorteHauteur}, {2.10f, 3.00f, 0.f, K::kPorteHauteur}};
    Mur(B, Axe::N, 0.f, 0.f, L, H, +1, Fini::PEINT_PLINTHE, sud, 2);
    EmbrasureN(B, -K::kEpaisseurMur, 0.f, sud[0], kBois, false);
    // chambranle en bois autour de la porte de la cuisine et du couloir
    B.Boite(1.00f, 1.05f, -0.005f, 0.02f, 0.f, 2.10f, kBois, false, 0.2f);
    B.Boite(1.95f, 2.00f, -0.005f, 0.02f, 0.f, 2.10f, kBois, false, 0.2f);
    B.Boite(1.00f, 2.00f, -0.005f, 0.02f, 2.05f, 2.10f, kBois, false, 0.2f);
    B.Boite(2.05f, 2.10f, -0.005f, 0.02f, 0.f, 2.10f, kBois, false, 0.2f);
    B.Boite(2.05f, 3.00f, -0.005f, 0.02f, 2.05f, 2.10f, kBois, false, 0.2f);
    Plaque(B, 2.025f, 0.f, 1.20f, 2, 0.07f);   // interrupteur entre cuisine et couloir
    Plaque(B, 0.f, 1.12f, 1.15f, 0, 0.07f);    // interrupteur a droite de la porte-fenetre (mur ouest)
    // detecteur noir et mini-camera blanche pres du coin balcon
    B.Boite(0.12f, 0.22f, 0.f, 0.03f, 2.20f, 2.36f, {0.08f, 0.08f, 0.09f}, false, 0.2f);
    B.Boite(0.44f, 0.49f, 0.f, 0.03f, 2.26f, 2.31f, {0.92f, 0.92f, 0.92f}, false, 0.2f);

    // ---- eclairage : ampoule suspendue au centre + spot encastre cote balcon
    B.Boite(1.49f, 1.51f, 1.49f, 1.51f, 2.28f, H, kFer, false, 0.1f);
    B.Boite(1.45f, 1.55f, 1.45f, 1.55f, 2.18f, 2.28f, kLampe, true);
    B.Boite(0.92f, 1.08f, 0.72f, 0.88f, H - 0.012f, H, kLampe, true);

    // ---- le metre virtuel de 1,00 m (jalon S1 : il matérialise l'echelle 1:1)
    for (int k = 0; metreVirtuel && k < 10; ++k) {
        const Couleur c = (k & 1) ? Couleur{0.95f, 0.95f, 0.95f} : Couleur{0.85f, 0.12f, 0.10f};
        B.Boite(1.00f + 0.10f * k, 1.10f + 0.10f * k, 0.38f, 0.42f, 0.f, 0.012f, c, false, 0.2f);
    }
}

void AjouterCuisine(Constructeur& B) {
    const float H = K::kHauteurPlafond, e = K::kEpaisseurMur;
    const float L = K::kCuisineLargeur;
    const float nN = -e, nS = -e - K::kCuisineProfondeur;   // faces nord et sud de la cuisine

    B.SolDiagonal(0.f, L, nS, nN, 0.f, 0.40f, kSolCuisineA, kSolCuisineB, kJointCuisine);
    { Style s; B.Rect(Axe::H, H, 0.f, L, nS, nN, -1, kPlafond, s); }
    // seuil entre chambre et cuisine
    { Style s; B.Rect(Axe::H, 0.001f, 1.05f, 1.95f, -e, 0.f, +1, {0.60f, 0.55f, 0.50f}, s); }

    // mur ouest + fenetre
    const float fc = (nS + 0.45f);
    const Ouv fen[1] = {{fc - K::kFenCuisineLargeur * 0.5f, fc + K::kFenCuisineLargeur * 0.5f, K::kFenCuisineAllege,
                         K::kFenCuisineAllege + K::kFenCuisineHauteur}};
    Mur(B, Axe::X, 0.f, nS, nN, H, +1, Fini::CARR_CUISINE, fen, 1);
    EmbrasureX(B, -e, 0.f, fen[0], kJointMur, true);
    {
        const Ouv& o = fen[0];
        const float f = 0.04f;
        B.Boite(-0.07f, -0.02f, o.a0, o.a0 + f, o.h0, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.07f, -0.02f, o.a1 - f, o.a1, o.h0, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.07f, -0.02f, o.a0, o.a1, o.h0, o.h0 + f, kAlu, false, 0.2f);
        B.Boite(-0.07f, -0.02f, o.a0, o.a1, o.h1 - f, o.h1, kAlu, false, 0.2f);
        B.Boite(-0.06f, -0.05f, o.a0 + f, o.a1 - f, o.h0 + f, o.h1 - f, kVitre, false, 0.15f);
        GrilleOuest(B, 0.0f, 0.015f, o.a0 + f, o.a1 - f, o.h0 + f, o.h1 - f, 0.10f);
    }
    // mur est
    Mur(B, Axe::X, L, nS, nN, H, -1, Fini::CARR_CUISINE, nullptr, 0);
    Plaque(B, L, nS + 0.80f, 0.30f, 1, 0.08f);   // prise basse (photo cuisine)
    // mur sud (cloison avec les toilettes)
    Mur(B, Axe::N, nS, 0.f, L, H, +1, Fini::CARR_CUISINE, nullptr, 0);
    // mur nord (face cuisine) + porte sans vantail
    const Ouv n[1] = {{1.05f, 1.95f, 0.f, K::kPorteHauteur}};
    Mur(B, Axe::N, nN, 0.f, L, H, -1, Fini::CARR_CUISINE, n, 1);
    EmbrasureN(B, -e, 0.f, n[0], kBois, false);
    B.Boite(1.00f, 1.05f, -e - 0.02f, -e + 0.005f, 0.f, 2.10f, kBois, false, 0.2f);
    B.Boite(1.95f, 2.00f, -e - 0.02f, -e + 0.005f, 0.f, 2.10f, kBois, false, 0.2f);
    B.Boite(1.00f, 2.00f, -e - 0.02f, -e + 0.005f, 2.05f, 2.10f, kBois, false, 0.2f);
    Plaque(B, 0.15f, nN, 1.12f, 2, 0.08f);       // prise au-dessus du plan de travail (cote nord)

    // ---- plan de travail le long du mur ouest : dalle, tablier en bois, 3 niches encadrees de bois
    const float pt = K::kPlanTravailProfondeur;
    B.Boite(0.f, pt + 0.02f, nS, nN, K::kPlanTravailHauteur - 0.04f, K::kPlanTravailHauteur, kGranit);
    B.Boite(pt - 0.04f, pt + 0.02f, nS, nN, K::kPlanTravailHauteur - 0.12f, K::kPlanTravailHauteur - 0.04f, kBois);
    const float hb = K::kPlanTravailHauteur - 0.12f;
    float cur = nN;                                // on part du nord
    const float pil = 0.15f, nich = 0.40f;
    for (int k = 0; k < 4; ++k) {
        B.Boite(0.f, pt, cur - pil, cur, 0.f, hb, kCarreauCuisineA);           // pilier carrele
        cur -= pil;
        if (k < 3) {
            // niche : fond + sol + cadre de bois
            Style s; s.celluleA = s.celluleB = 0.5f;
            B.Rect(Axe::X, 0.06f, cur - nich, cur, 0.03f, hb, +1, {0.84f, 0.84f, 0.86f}, s);
            B.Rect(Axe::H, 0.03f, 0.06f, pt, cur - nich, cur, +1, {0.62f, 0.60f, 0.54f}, s);
            B.Boite(pt - 0.03f, pt, cur - nich, cur, 0.f, 0.03f, kBois, false, 0.1f);
            cur -= nich;
        }
    }
    // evier en inox (cuve encastree), robinet col-de-cygne
    const float sn = nS + 0.55f;
    { Style s; B.Rect(Axe::H, K::kPlanTravailHauteur + 0.001f, 0.07f, 0.53f, sn - 0.25f, sn + 0.25f, +1, kInox, s); }
    { Style s; B.Rect(Axe::H, K::kPlanTravailHauteur - 0.045f, 0.12f, 0.48f, sn - 0.20f, sn + 0.20f, +1, {0.36f, 0.38f, 0.40f}, s); }
    B.Boite(0.10f, 0.13f, sn + 0.00f, sn + 0.03f, K::kPlanTravailHauteur, K::kPlanTravailHauteur + 0.30f, kInox, false, 0.2f);
    B.Boite(0.10f, 0.28f, sn + 0.00f, sn + 0.03f, K::kPlanTravailHauteur + 0.27f, K::kPlanTravailHauteur + 0.30f, kInox, false, 0.2f);

    // ampoule suspendue
    B.Boite(0.99f, 1.01f, nS + 0.89f, nS + 0.91f, 2.30f, H, kFer, false, 0.1f);
    B.Boite(0.95f, 1.05f, nS + 0.85f, nS + 0.95f, 2.20f, 2.30f, kLampe, true);
}

void AjouterCouloir(Constructeur& B) {
    const float H = K::kHauteurPlafond, e = K::kEpaisseurMur;
    const float x0 = K::kCuisineLargeur + e, x1 = x0 + K::kCouloirLargeur;
    const float nF = -e - K::kCuisineProfondeur - e - K::kToiletteProfondeur;  // fond du couloir
    B.SolDiagonal(x0, x1, nF, 0.f, 0.f, K::kTailleCarreauSol, kSolBeigeA, kSolBeigeB, kJointSol);
    { Style s; B.Rect(Axe::H, H, x0, x1, nF, 0.f, -1, kPlafond, s); }
    // linteau cote couloir
    Surface(B, Axe::N, -e, x0, x1, K::kPorteHauteur, H, -1, Fini::PEINT);
    // mur ouest (cote couloir) avec la porte des toilettes
    const float pn0 = nF + K::kToiletteProfondeur - 0.45f - K::kPorteToiletteLargeur;  // montant sud de la porte
    const Ouv pt[1] = {{pn0, pn0 + K::kPorteToiletteLargeur, 0.f, K::kPorteToiletteHauteur}};
    Mur(B, Axe::X, x0, nF, -e, H, +1, Fini::PEINT_PLINTHE, pt, 1);
    EmbrasureX(B, x0 - e, x0, pt[0], kBois, false);
    B.Boite(x0, x0 + 0.02f, pt[0].a0 - 0.05f, pt[0].a0, 0.f, 2.05f, kBois, false, 0.2f);
    B.Boite(x0, x0 + 0.02f, pt[0].a1, pt[0].a1 + 0.05f, 0.f, 2.05f, kBois, false, 0.2f);
    B.Boite(x0, x0 + 0.02f, pt[0].a0 - 0.05f, pt[0].a1 + 0.05f, 2.00f, 2.05f, kBois, false, 0.2f);
    // fond du couloir
    Mur(B, Axe::N, nF, x0, x1, H, +1, Fini::PEINT_PLINTHE, nullptr, 0);
    // pergola de poutres en bois a l'entree du couloir (photos : plafond a poutres + spot)
    for (int k = 0; k < 6; ++k) {
        const float x = x0 + 0.075f + k * 0.15f;
        B.Boite(x - 0.025f, x + 0.025f, -1.00f, -e, 2.16f, 2.28f, kBois, false, 0.05f);
    }
    B.Boite(x0, x1, -e - 0.04f, -e, 2.16f, 2.28f, kBois, false, 0.05f);
    B.Boite(x0, x1, -1.04f, -1.00f, 2.16f, 2.28f, kBois, false, 0.05f);
    B.Boite(x0 + 0.40f, x0 + 0.50f, -0.50f, -0.40f, 2.275f, 2.28f, kLampe, true, 0.3f);
    // spot au milieu du couloir
    B.Boite(x0 + 0.40f, x0 + 0.50f, -2.20f, -2.10f, H - 0.012f, H, kLampe, true);
}

void AjouterToilettes(Constructeur& B) {
    const float H = K::kHauteurPlafond, e = K::kEpaisseurMur;
    const float L = K::kToiletteLargeur;
    const float nN = -e - K::kCuisineProfondeur - e;            // face nord (cloison)
    const float nS = nN - K::kToiletteProfondeur;               // face sud (mur exterieur)

    B.SolDiagonal(0.f, L, nS, nN, 0.f, 0.30f, kSolWcA, kSolWcB, kJointWc);
    // plafond en lambris PVC bleu clair
    { Style s; s.celluleA = 0.20f; s.celluleB = 1.5f; s.couleur2 = {0.70f, 0.76f, 0.91f}; B.Rect(Axe::H, H, 0.f, L, nS, nN, -1, kLambris, s); }

    // mur ouest
    Mur(B, Axe::X, 0.f, nS, nN, H, +1, Fini::CARR_BLEU, nullptr, 0);
    // mur est + porte
    const float pn0 = nS + K::kToiletteProfondeur - 0.45f - K::kPorteToiletteLargeur;
    const Ouv pt[1] = {{pn0, pn0 + K::kPorteToiletteLargeur, 0.f, K::kPorteToiletteHauteur}};
    Mur(B, Axe::X, L, nS, nN, H, -1, Fini::CARR_BLEU, pt, 1);
    // vantail ouvert contre la cloison nord (charniere au montant nord de la porte)
    const float jn = pt[0].a1;   // montant nord de la porte : charniere
    B.Boite(L - 0.82f, L - 0.02f, jn - 0.04f, jn, 0.f, 2.0f, kBois);
    B.Boite(L - 0.82f, L - 0.76f, jn - 0.05f, jn - 0.04f, 0.95f, 1.05f, {0.80f, 0.70f, 0.30f}, false, 0.1f);
    // mur nord
    Mur(B, Axe::N, nN, 0.f, L, H, -1, Fini::CARR_BLEU, nullptr, 0);
    // mur sud + fenetre au-dessus du lavabo
    const float fx = 1.25f;
    const Ouv fen[1] = {{fx - K::kFenToiletteLargeur * 0.5f, fx + K::kFenToiletteLargeur * 0.5f, K::kFenToiletteAllege,
                         K::kFenToiletteAllege + K::kFenToiletteHauteur}};
    Mur(B, Axe::N, nS, 0.f, L, H, +1, Fini::CARR_BLEU, fen, 1);
    EmbrasureN(B, nS - e, nS, fen[0], kPeinture, true);
    {
        const Ouv& o = fen[0];
        const float f = 0.04f;
        B.Boite(o.a0, o.a0 + f, nS - 0.07f, nS - 0.02f, o.h0, o.h1, kPorcelaine, false, 0.2f);
        B.Boite(o.a1 - f, o.a1, nS - 0.07f, nS - 0.02f, o.h0, o.h1, kPorcelaine, false, 0.2f);
        B.Boite(o.a0, o.a1, nS - 0.07f, nS - 0.02f, o.h0, o.h0 + f, kPorcelaine, false, 0.2f);
        B.Boite(o.a0, o.a1, nS - 0.07f, nS - 0.02f, o.h1 - f, o.h1, kPorcelaine, false, 0.2f);
        B.Boite(o.a0 + f, o.a1 - f, nS - 0.06f, nS - 0.05f, o.h0 + f, o.h1 - f, kVitreDepolie, false, 0.15f);
    }

    // WC contre le mur sud, a l'ouest ; lavabo mural au milieu ; miroir et tablette
    const float cx = 0.55f;
    B.Boite(cx - 0.20f, cx + 0.20f, nS, nS + 0.68f, 0.00f, 0.40f, kPorcelaine);          // cuvette
    B.Boite(cx - 0.20f, cx + 0.20f, nS + 0.10f, nS + 0.66f, 0.40f, 0.43f, kPorcelaine);  // abattant
    B.Boite(cx - 0.18f, cx + 0.18f, nS, nS + 0.20f, 0.43f, 0.85f, kPorcelaine);          // reservoir
    B.Boite(cx - 0.18f, cx + 0.18f, nS, nS + 0.20f, 0.85f, 0.88f, {0.90f, 0.90f, 0.88f});
    B.Boite(cx - 0.02f, cx + 0.02f, nS + 0.08f, nS + 0.12f, 0.88f, 0.895f, kInox, false, 0.1f);
    const float lx = 1.25f;
    B.Boite(lx - 0.23f, lx + 0.23f, nS, nS + 0.36f, 0.76f, 0.88f, kPorcelaine);           // lavabo
    B.Boite(lx - 0.02f, lx + 0.02f, nS + 0.05f, nS + 0.09f, 0.88f, 0.97f, kInox, false, 0.1f); // mitigeur
    B.Boite(lx - 0.20f, lx - 0.17f, nS + 0.22f, nS + 0.25f, 0.00f, 0.76f, {0.15f, 0.16f, 0.18f}); // colonne noire
    B.Boite(lx - 0.04f, lx + 0.04f, nS + 0.10f, nS + 0.18f, 0.60f, 0.76f, kPorcelaine);   // siphon
    B.Boite(1.55f, 1.95f, nS, nS + 0.012f, 1.05f, 1.75f, {0.50f, 0.62f, 0.88f}, false, 0.2f); // miroir
    B.Boite(1.00f, 1.95f, nS, nS + 0.12f, 0.95f, 0.98f, kPorcelaine, false, 0.2f);        // tablette
    B.Boite(0.86f, 1.00f, nS, nS + 0.14f, 0.92f, 1.04f, kPorcelaine, false, 0.2f);        // distributeur papier
    B.Boite(1.78f, 1.86f, nS, nS + 0.12f, 1.78f, 1.84f, kInox, false, 0.2f);              // support de douchette
    B.Boite(0.00f, 0.12f, nS + 0.50f, nS + 0.64f, 0.82f, 0.90f, kInox, false, 0.2f);      // porte-papier (mur ouest)
    // spot au plafond
    B.Boite(0.95f, 1.05f, nS + 0.70f, nS + 0.80f, H - 0.012f, H, kLampe, true);
}

} // namespace

void ConstruireAppartement(Scene* scene, bool metreVirtuel) {
    scene->nombre = 0;
    Constructeur B(scene);
    AjouterChambre(B, metreVirtuel);
    AjouterCuisine(B);
    AjouterCouloir(B);
    AjouterToilettes(B);
    AjouterBalcon(B);
}

} // namespace vr21
