#!/usr/bin/env python3
"""Genere les meubles de la chambre en fichiers Wavefront OBJ/MTL (assets/meubles/).
Repere des fichiers : x = est, y = haut, z = sud ; origine au centre de l'emprise, au sol. Unite : metre.
Les dimensions sont des gabarits courants de meubles (a remplacer par ceux de la vraie chambre)."""
import os
OUT = os.path.join(os.path.dirname(__file__), "..", "assets", "meubles")
os.makedirs(OUT, exist_ok=True)

def ecrire(nom, materiaux, boites):
    with open(os.path.join(OUT, nom + ".mtl"), "w") as f:
        for m, (r, g, b) in materiaux.items():
            f.write(f"newmtl {m}\nKd {r:.3f} {g:.3f} {b:.3f}\n\n")
    with open(os.path.join(OUT, nom + ".obj"), "w") as f:
        f.write(f"# {nom} : gabarit genere par tools/generer_meubles.py\nmtllib {nom}.mtl\n")
        base = 0
        for (x0, x1, y0, y1, z0, z1, mat) in boites:
            f.write(f"usemtl {mat}\n")
            for x in (x0, x1):
                for y in (y0, y1):
                    for z in (z0, z1):
                        f.write(f"v {x:.3f} {y:.3f} {z:.3f}\n")
            # sommets : index = 1 + base + 4*ix + 2*iy + iz
            def v(ix, iy, iz): return base + 1 + 4 * ix + 2 * iy + iz
            for q in [(0,0,0, 0,0,1, 0,1,1, 0,1,0), (1,0,0, 1,1,0, 1,1,1, 1,0,1),
                      (0,0,0, 1,0,0, 1,0,1, 0,0,1), (0,1,0, 0,1,1, 1,1,1, 1,1,0),
                      (0,0,0, 0,1,0, 1,1,0, 1,0,0), (0,0,1, 1,0,1, 1,1,1, 0,1,1)]:
                f.write("f " + " ".join(str(v(q[i], q[i+1], q[i+2])) for i in range(0, 12, 3)) + "\n")
            base += 8

bois, bois_clair, tissu = (0.55, 0.36, 0.20), (0.78, 0.62, 0.42), (0.35, 0.50, 0.75)
# lit une place 0,90 x 1,90 m
ecrire("lit", {"bois": bois, "matelas": (0.88, 0.90, 0.95), "drap": tissu, "oreiller": (0.97, 0.97, 0.97)},
       [(-0.45, 0.45, 0.15, 0.30, -0.95, 0.95, "bois"), (-0.43, 0.43, 0.30, 0.48, -0.93, 0.93, "matelas"),
        (-0.43, 0.43, 0.48, 0.52, -0.40, 0.93, "drap"), (-0.35, 0.35, 0.48, 0.58, -0.90, -0.55, "oreiller"),
        (-0.45, 0.45, 0.0, 0.95, -0.98, -0.93, "bois"),
        (-0.45, -0.40, 0.0, 0.15, -0.95, -0.90, "bois"), (0.40, 0.45, 0.0, 0.15, -0.95, -0.90, "bois"),
        (-0.45, -0.40, 0.0, 0.15, 0.90, 0.95, "bois"), (0.40, 0.45, 0.0, 0.15, 0.90, 0.95, "bois")])
# bureau 1,20 x 0,60 m
ecrire("bureau", {"plateau": bois_clair, "pied": (0.25, 0.25, 0.27), "tiroir": bois},
       [(-0.60, 0.60, 0.72, 0.76, -0.30, 0.30, "plateau"),
        (-0.58, -0.54, 0.0, 0.72, -0.28, -0.24, "pied"), (0.54, 0.58, 0.0, 0.72, -0.28, -0.24, "pied"),
        (-0.58, -0.54, 0.0, 0.72, 0.24, 0.28, "pied"), (0.54, 0.58, 0.0, 0.72, 0.24, 0.28, "pied"),
        (0.15, 0.52, 0.50, 0.72, -0.26, 0.26, "tiroir")])
# chaise 0,45 x 0,45 m, dossier au nord (z negatif)
ecrire("chaise", {"assise": tissu, "pied": (0.25, 0.25, 0.27)},
       [(-0.22, 0.22, 0.43, 0.47, -0.22, 0.22, "assise"), (-0.22, 0.22, 0.47, 0.90, -0.22, -0.18, "assise"),
        (-0.21, -0.17, 0.0, 0.43, -0.21, -0.17, "pied"), (0.17, 0.21, 0.0, 0.43, -0.21, -0.17, "pied"),
        (-0.21, -0.17, 0.0, 0.43, 0.17, 0.21, "pied"), (0.17, 0.21, 0.0, 0.43, 0.17, 0.21, "pied")])
# armoire 0,90 x 0,50 x 1,90 m, portes vers le sud (z positif)
ecrire("armoire", {"caisson": bois, "porte": (0.62, 0.42, 0.25), "poignee": (0.80, 0.80, 0.80)},
       [(-0.45, 0.45, 0.0, 1.90, -0.25, 0.22, "caisson"), (-0.44, -0.01, 0.05, 1.85, 0.22, 0.25, "porte"),
        (0.01, 0.44, 0.05, 1.85, 0.22, 0.25, "porte"), (-0.06, -0.04, 0.90, 1.10, 0.25, 0.28, "poignee"),
        (0.04, 0.06, 0.90, 1.10, 0.25, 0.28, "poignee")])
# valise 0,60 x 0,25 x 0,40 m
ecrire("valise", {"coque": (0.15, 0.30, 0.60), "poignee": (0.1, 0.1, 0.1)},
       [(-0.30, 0.30, 0.0, 0.40, -0.125, 0.125, "coque"), (-0.08, 0.08, 0.40, 0.45, -0.03, 0.03, "poignee")])
# etagere 0,80 x 0,30 x 1,60 m
planches = [(-0.40, 0.40, y, y + 0.03, -0.15, 0.15, "bois") for y in (0.0, 0.40, 0.80, 1.20, 1.57)]
ecrire("etagere", {"bois": bois_clair},
       planches + [(-0.40, -0.37, 0.0, 1.60, -0.15, 0.15, "bois"), (0.37, 0.40, 0.0, 1.60, -0.15, 0.15, "bois")])
