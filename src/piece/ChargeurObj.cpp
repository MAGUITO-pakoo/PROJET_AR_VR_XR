#include "piece/ChargeurObj.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace vr21 {

namespace {

constexpr int kMaxSomm = 512;
constexpr int kMaxMat = 16;

struct Mat { char nom[48]; Couleur c; };

int LireMtl(const char* chemin, Mat* mats) {
    FILE* f = std::fopen(chemin, "r");
    if (f == nullptr) return 0;
    int n = 0;
    char ligne[256];
    while (std::fgets(ligne, sizeof ligne, f) != nullptr) {
        char nom[48];
        float r, g, b;
        if (std::sscanf(ligne, "newmtl %47s", nom) == 1 && n < kMaxMat) {
            std::strncpy(mats[n].nom, nom, 47); mats[n].nom[47] = 0;
            mats[n].c = {0.7f, 0.7f, 0.7f};
            ++n;
        } else if (n > 0 && std::sscanf(ligne, "Kd %f %f %f", &r, &g, &b) == 3) {
            mats[n - 1].c = {r, g, b};
        }
    }
    std::fclose(f);
    return n;
}

} // namespace

bool ChargerObj(const char* chemin, Maillage& m) {
    FILE* f = std::fopen(chemin, "r");
    if (f == nullptr) return false;
    m = Maillage();
    V3 som[kMaxSomm];
    int ns = 0;
    Mat mats[kMaxMat];
    int nm = 0;
    Couleur courante{0.7f, 0.7f, 0.7f};
    char dossier[300];
    std::strncpy(dossier, chemin, 299); dossier[299] = 0;
    char* sep = std::strrchr(dossier, '/');
    char* sep2 = std::strrchr(dossier, '\\');
    if (sep2 != nullptr && (sep == nullptr || sep2 > sep)) sep = sep2;
    if (sep != nullptr) sep[1] = 0; else dossier[0] = 0;

    char ligne[512];
    while (std::fgets(ligne, sizeof ligne, f) != nullptr) {
        char mot[48];
        float x, y, z;
        if (std::sscanf(ligne, "mtllib %47s", mot) == 1) {
            char chm[400];
            std::snprintf(chm, sizeof chm, "%s%s", dossier, mot);
            nm = LireMtl(chm, mats);
        } else if (std::sscanf(ligne, "usemtl %47s", mot) == 1) {
            for (int i = 0; i < nm; ++i) if (std::strcmp(mats[i].nom, mot) == 0) courante = mats[i].c;
        } else if (std::sscanf(ligne, "v %f %f %f", &x, &y, &z) == 3) {
            if (ns < kMaxSomm) som[ns++] = {x, -z, y};   // (x,y,z) fichier -> (X,N,H) plan
        } else if (ligne[0] == 'f' && ligne[1] == ' ' && m.nf < kMaxFacesObj) {
            int idx[4], k = 0;
            char* s = ligne + 2;
            while (*s != 0 && k < 4) {
                char* fin = nullptr;
                const long v = std::strtol(s, &fin, 10);
                if (fin == s) break;
                if (v >= 1 && v <= ns) idx[k++] = (int)v - 1;
                s = fin;
                while (*s != 0 && *s != ' ') ++s;   // saute /vt/vn eventuels
                while (*s == ' ') ++s;
            }
            if (k >= 3) {
                FaceObj& fo = m.f[m.nf++];
                fo.n = k;
                fo.c = courante;
                for (int i = 0; i < k; ++i) fo.p[i] = som[idx[i]];
            }
        }
    }
    std::fclose(f);
    if (m.nf == 0) return false;
    m.xmin = m.nmin = 1e9f; m.xmax = m.nmax = -1e9f; m.hmax = 0;
    for (int i = 0; i < m.nf; ++i)
        for (int k = 0; k < m.f[i].n; ++k) {
            const V3& p = m.f[i].p[k];
            if (p.x < m.xmin) { m.xmin = p.x; }
            if (p.x > m.xmax) { m.xmax = p.x; }
            if (p.y < m.nmin) { m.nmin = p.y; }
            if (p.y > m.nmax) { m.nmax = p.y; }
            if (p.z > m.hmax) { m.hmax = p.z; }
        }
    return true;
}

} // namespace vr21
