# PROJET_AR_VR_XR - VR-21 : la chambre a louer, visitee a distance

But : rebatir en VR, a l'echelle 1, la chambre (et son appartement) d'une personne qui loue, pour qu'un
futur locataire arrive d'une autre ville la visite a distance. Equipe : voir EQUIPE.md.
Kit : **R3D 1.1.0** (NKXR + NKRenderer/NKRHI + NKAudio), NKCode 1.7.2, Jenga. Le kit n'est pas dans le depot.

## Construire et lancer (simulateur, sans casque)
1. Poser le dossier `R3D` du kit dans `Kits/` (il contient `R3D.jenga`) :
   https://github.com/Rihen-Universe/Nkentseu-Kits/releases/download/r3d-v1.1.0/R3D-1.1.0-windows-x86_64-clang18-libcxx-statique.zip
2. `jenga build` puis `jenga run` (ou NKCode : ouvrir `PROJET_AR_VR_XR.jenga`).
3. Options : `jenga run -- --ipd 0.065 --duree 60` (IPD en metres ; mesure de 60 s, resume dans le journal).
   `NK_XR_SIM_POSE="lacet,tangage,x,y,z"` fige la tete.

## Commandes (jalon S2)
Souris = tete ; ZQSD = marche (collisions : on ne traverse ni mur ni meuble ; portes, couloir, toilettes et
balcon sont accessibles) ; viser un meuble avec le point central ; **E ou clic gauche** = saisir / poser ;
**R** = quart de tour ; une pose impossible ramene le meuble a sa place. Lancer depuis le dossier du projet
(les meubles sont lus dans `assets/meubles/*.obj`, disposition dans `disposition.txt`).

## Test du noyau (sans le kit)
`g++ -std=c++17 -Isrc tests/piece_test.cpp src/piece/*.cpp src/interface/Rendu.cpp && ./a.out`
`g++ -std=c++17 -Isrc tests/interaction_test.cpp src/piece/*.cpp src/interaction/*.cpp && ./a.out assets/meubles`

## Contenu
- `src/piece/` : cotes (`Cotes.h`) et modele de l'appartement ;
- `src/interaction/` : mobilier (chargement, visee, saisie, pose) et marche avec collisions ;
- `assets/meubles/` : lit, armoire, bureau, chaise, valise, etagere (OBJ/MTL, generes par `tools/generer_meubles.py`) ;
- `src/interface/` : projection par oeil (`Rendu`) et temps d'image (`FrameTiming`) ;
- `src/app/main.cpp` : session NKXR simulateur, deux yeux, mesure ;
- `docs/PIECE.md` : plan coté, statut des cotes ; `docs/comparaison/` : photo | rendu.
Version du kit : R3D 1.1.0. Video : a ajouter en S6.
