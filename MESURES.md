# Mesures de temps d'image

Aucun benchmark de reference n'est renseigne. Les caracteristiques ci-dessous
sont transcrites des captures DxDiag partagees le 6 decembre 2026 ; elles ne
constituent pas des resultats FPS.

## Table des relevés

| Identite | Machine / OS | CPU | GPU | Compilation | Resolution de rendu | Methode | Duree | Date | ms/image | FPS moyen | Min ms | Max ms |
|---|---|---|---|---|---|---|---:|---|---:|---:|---:|---:|
| MAGUITO PAKOO SUZI RICHTEL | HP OMEN 16-u0xxx, Windows 11 Pro 64 bits, build 26300 | Intel Core i9-13900HX, 32 Go RAM | NVIDIA GeForce RTX 4060 Laptop GPU, 7 956 Mo VRAM ; Intel UHD Graphics integree | A faire | A confirmer ; DxDiag ne montre pas le mode actif dans la capture fournie | A faire | A faire | A faire | Non mesure | Non mesure | Non mesure | Non mesure |
| KAMDEM MOUOFO KEVIN | Dell Latitude 5580, Windows 10 Pro 64 bits, version 17134 | Intel Core i5-7200U @ 2,50 GHz, 16 Go RAM | Intel HD Graphics 620, 128 Mo VRAM dediee ; memoire partagee indiquee par DxDiag | A faire | 1920 x 1080, 60 Hz (mode actif visible dans la capture) | A faire | A faire | A faire | Non mesure | Non mesure | Non mesure | Non mesure |

Source des caracteristiques : captures DxDiag fournies par les membres. La
capture du Dell signale un probleme sur un appareil Virtual Desktop Monitor
(code 31) ; verifier l'affichage et les pilotes avant une mesure VR. Les
informations de compilation, la resolution effectivement rendue et les FPS
restent a relever pendant une execution reelle sur chaque machine.

## Observation visuelle ponctuelle

Le 7 decembre 2026, le premier visualiseur, qui ne contenait que la chambre,
a affiche la scene sur la machine de developpement a 1440 x 900. Le titre a
ponctuellement indique 7,9 FPS et 126,98 ms/image. Ce releve ne correspond pas
a la maquette actuelle, plus etendue ; sa duree et le mode GPU actif n'ont pas
ete consignes. Il n'est pas une mesure de reference, ne remplace pas le
protocole de 60 secondes ci-dessous et n'est attribue a aucune des deux
machines du tableau. Les essais ponctuels de la maquette etendue, effectues
avec plusieurs fenetres de visualisation ouvertes, ne sont pas non plus
exploitables comme benchmark.

## Methode reproductible

1. Compiler en Release.
2. Fermer les applications utilisant fortement le GPU.
3. Compiler le mode kit puis lancer `build-clang18/vr21_room_viewer.exe`.
4. Lancer l'application a la resolution annoncee ci-dessus.
5. Attendre 5 secondes puis relever les FPS et ms/image affiches dans le titre
   de la fenetre ou dans la console pendant 60 secondes.
6. Reporter les statistiques affichees par `FrameTiming`.
7. Renseigner les informations machine sans arrondir les mesures.

## Sorties attendues

- temps moyen d'une image en millisecondes ;
- FPS moyen ;
- temps minimum ;
- temps maximum ;
- nombre d'echantillons.