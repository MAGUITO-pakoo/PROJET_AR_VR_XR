// =============================================================================
// Geometrie.h : faces colorees d'une scene, independantes du moteur.
// Le coeur (piece + projection) n'utilise que des flottants : il se teste sans le
// kit (voir tests/). L'application (src/app) branche ce coeur sur NKXR/NKRenderer.
//
// Repere du PLAN : X est, N nord, H haut (droit). Repere MONDE de la scene :
// x = X - 1,5 ; y = H ; z = -N (convention OpenXR : l'avant d'une tete sans rotation
// regarde vers -Z, c'est-a-dire vers le nord).
// =============================================================================
#pragma once

namespace vr21 {

struct V3 { float x, y, z; };
struct Couleur { float r, g, b; };

constexpr int kMaxSommets = 8;
constexpr int kMaxFaces = 24000;

struct Face {
    V3 p[kMaxSommets];
    int n = 0;
    V3 normale{0, 1, 0};
    V3 centre{0, 0, 0};
    Couleur couleur{1, 1, 1};     // deja ombree
    Couleur contour{0, 0, 0};
    bool avecContour = false;
    bool emissif = false;         // lampe : pas d'ombrage
    float biais = 0.f;            // metres : une face collee a un mur gagne le tri contre lui
};

class Scene {
public:
    int nombre = 0;
    Face* faces = nullptr;        // tableau de kMaxFaces (alloue par Creer)
    static Scene* Creer();
    static void Detruire(Scene* s);
    const Face& operator[](int i) const { return faces[i]; }
};

enum class Axe { X, N, H };  // axe PERPENDICULAIRE au plan d'une face

struct Style {
    float celluleA = 0.5f, celluleB = 0.5f; // taille des cellules (m)
    float decalA = 0.f, decalB = 0.f;       // origine de la grille de cellules
    Couleur couleur2{-1, -1, -1};           // 2e teinte (damier discret) ; r<0 = aucune
    bool contour = false;
    Couleur couleurContour{0.4f, 0.4f, 0.4f};
    bool emissif = false;
    float biais = 0.f;
};

class Constructeur {
public:
    explicit Constructeur(Scene* s) : scene_(s) {}
    // Rectangle dans un plan axe-aligne, normale = sens (+1/-1) le long de l'axe.
    // Axe::X : plan X=fixe, a=N, b=H ;  Axe::N : plan N=fixe, a=X, b=H ;  Axe::H : plan H=fixe, a=X, b=N.
    void Rect(Axe axe, float fixe, float a0, float a1, float b0, float b1, int sens,
              Couleur c, const Style& st = Style());
    // Boite pleine (6 faces, normales vers l'exterieur), cellules <= 0,6 m.
    void Boite(float x0, float x1, float n0, float n1, float h0, float h1, Couleur c, bool emissif = false,
               float biais = 0.f);
    // Polygone horizontal convexe (sol en diagonale deja decoupe).
    void PolyHorizontal(const float* xs, const float* ns, int nb, float h, int sens, Couleur c,
                        bool contour, Couleur cc);
    // Sol de carreaux poses en diagonale (45 deg), decoupes au rectangle.
    void SolDiagonal(float x0, float x1, float n0, float n1, float h, float taille, Couleur c1, Couleur c2,
                     Couleur joint);
    // Polygone convexe quelconque en coordonnees PLAN (x=X, y=N, z=H), ordre anti-horaire vu de l'exterieur.
    void Polygone(const V3* plan, int nb, Couleur c);
    int Nombre() const { return scene_->nombre; }
private:
    void Ajouter(const V3* plan, int nb, int sens, Axe axe, Couleur c, const Style& st);
    Scene* scene_;
};

// Remplit la scene avec l'appartement complet (voir PieceModele.cpp).
// metreVirtuel : pose un metre de 1,00 m (graduations de 10 cm) au sol de la chambre (preuve des cotes).
void ConstruireAppartement(Scene* scene, bool metreVirtuel = false);

// Conversions plan -> monde.
inline V3 VersMonde(float X, float N, float H) { return V3{X - 1.5f, H, -N}; }

} // namespace vr21
