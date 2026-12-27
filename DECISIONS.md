# Decisions techniques

## Decision S1-01 : mesurer les transformations avec NKMath

**Probleme**

Les types vec/mat realises pour la tete, les yeux et les projections doivent
suivre les conventions du kit Nkentseu sans doubler inutilement les mecanismes
mathématiques.

**Option 1**

Implementer des vecteurs et matrices propres au projet.

**Option 2**

Reutiliser les types `nkentseu::math::NkVec3f` et
`nkentseu::math::NkMat4f`, confirmés comme column-major et compatibles avec
les APIs NKRenderer/NKRHI.

**Choix**

Option 2 retenue.

**Justification**

Cette option evite les conversions inutiles, respecte les conventions
`LookAt`/`Perspective` de NKMath et conserve une integration directe future avec
NKRenderer. Les kits NKXR et NKRenderer sont maintenant fournis, mais leur
toolchain Clang 18/libc++ differe de l'environnement disponible. La
stereoscopie et le simulateur ne seront declares operationnels qu'apres
integration et execution verifiables.

## Decision S1-02 : cotes coherentes plutot que cotes du plan incoherent

**Probleme** : le plan fourni donnait des cotes qui se contredisent (6,30 m cumules contre 5,00 m annonces,
surfaces fausses) et le modele precedent empilait trois boites de 3 m de large, sans couloir ni
ouvertures : il ne ressemblait pas aux photos.

**Option 1** : garder les cotes du plan telles quelles. **Option 2** : fixer un jeu de cotes coherent
(largeur 3,00 = 2,00 + 0,10 + 0,90 ; profondeur 6,50), en marquant ce qui est estime d'apres les photos.

**Choix** : option 2, avec un modele qui suit la topologie des photos (mur des trois ouvertures,
couloir a poutres, balcon).

**Raison** : seule une geometrie coherente permet un metre virtuel juste. Les valeurs estimees sont
listees dans `docs/PIECE.md` et doivent etre confirmees au metre ruban par l'equipe.

## Decision S1-03 : noyau de piece et de projection independant du moteur

**Probleme** : tester la piece et le rendu sans casque ni kit.

**Option 1** : tout ecrire avec les types NKMath/NKRenderer. **Option 2** : un noyau en flottants simples
(`src/piece`, `src/interface/Rendu`) et une couche d'adaptation mince dans `src/app/main.cpp` (NkXrView
vers `Vue`, polygones vers `NkRender2D::FillTriangle`).

**Choix** : option 2 ; le dessin passe par Render2D comme l'exemple MonProjetVR du kit R3D 1.1.0.

**Raison** : le noyau est teste (`tests/piece_test.cpp`) et sert aussi a produire les comparaisons
photo/rendu. Ecart assume avec la consigne "pas de bibliotheque standard la ou le moteur a l'equivalent" :
le noyau utilise `<cmath>` ; a discuter avec le formateur.


## Decision S2-01 : mode de deplacement = marche continue avec collisions

**Probleme** : se deplacer partout dans l'appartement (chambre, cuisine, couloir, toilettes, balcon) sans
traverser les murs, avec un confort acceptable.

**Option 1** : teleportation par pointage (confortable au casque, mais on ne "marche" pas dans la piece).
**Option 2** : marche continue (ZQSD + souris dans le simulateur, vitesse 1,5 m/s), corrigee par des
collisions (cercle de 20 cm contre l'union des pieces, glissement le long des murs, meubles bloquants).

**Choix** : option 2 : le simulateur donne le mouvement brut, `src/interaction/Marche` rejoue son delta a
travers les collisions.

**Raison** : un visiteur qui verifie que "ses affaires tiennent" doit longer les murs et passer les portes.
Au casque reel, la marche continue peut donner la nausee : la teleportation sera le second mode (extension).

## Decision S2-02 : saisie par le regard et le clavier plutot que par manettes

**Probleme** : saisir, deplacer et poser des meubles dans le simulateur, qui n'a pas de manettes.

**Option 1** : manettes (actions NKXR) - inutilisables sans casque. **Option 2** : rayon au centre du
regard ; E ou clic gauche saisit/pose, R tourne d'un quart de tour ; le meuble tenu suit le regard a la
distance de la saisie.

**Choix** : option 2. Une pose dans un mur ou sur un autre meuble est refusee : le meuble revient a sa
place (teinte rouge pendant le deplacement).

**Raison** : testable sans materiel (`tests/interaction_test.cpp`) ; le meme rayon pourra venir d'une
manette plus tard sans changer `Mobilier`.


## Decision S3-01 : panneau de texte en pixels dans la scene, pas en surimpression 2D

**Probleme** : dire au visiteur quoi faire par un panneau lisible PLACE DANS L'ESPACE (pas colle a l'ecran).

**Option 1** : texte 2D dessine par-dessus chaque image (simple, mais il n'a pas de profondeur, flotte
entre les yeux et ne se range pas dans la piece). **Option 2** : texte compose de pixels (police 5x7 maison,
accents francais) poses sur un mur : de la geometrie de la scene, vue en relief par chaque oeil.

**Choix** : option 2 : un panneau d'accueil fixe sur le mur nord (au-dessus de l'armoire et de l'etagere)
et un panneau "meuble" sur le mur est, dont le texte suit le meuble vise ou tenu (nom, dimensions, pose possible).

**Raison** : la lisibilite se CALCULE : lettres vues sous 2,6 degres depuis le depart (seuil retenu : 2 degres),
contraste texte/fond 15,4:1 (seuil WCAG AAA : 7:1), texte entierement dans le cadre
(`tests/panneau_son_test.cpp`). Limite : la police n'a pas de cedille.

## Decision S3-02 : son spatialise par une source sur le balcon

**Probleme** : placer un son dans la piece, utile a la personne qui visite a distance.

**Option 1** : musique ou bruit d'ambiance non positionne. **Option 2** : source 3D (modele de distance
inverse, 1 m a 12 m) sur le balcon, devant la porte-fenetre, plus un "toc" place sur le meuble saisi ou pose.

**Choix** : option 2, avec NKAudio (`AudioEngine`, voix positionnelles) ; les oreilles suivent la tete corrigee
par les collisions.

**Raison** : le son renseigne sur la piece (la rue est du cote du balcon ; on l'entend davantage pres de la porte
que dans les toilettes) et n'est pas qu'un decor. Les sons sont synthetises par script (CREDITS.md) ;
le vrai son de la chambre, enregistre par l'equipe, est l'extension prevue.


## Decision S4-01 : echanger les tetes par datagrammes UDP (NkSocket)

**Probleme** : deux instances doivent voir la tete l'une de l'autre, avec peu de retard.

**Option 1** : `NkConnectionManager` de NKNetwork (connexion, canaux fiables). **Option 2** : `NkSocket` UDP avec
notre propre message de 44 octets, 30 fois par seconde.

**Choix** : option 2. Le guide ecoute, le visiteur lui ecrit ; chaque message porte un numero, un message en
retard est ignore ; l'autre est declare parti apres 2 s de silence.

**Raison** : une pose perdue est remplacee 33 ms plus tard, la renvoyer n'ajouterait que du retard ; le protocole
reste court et testable sans le kit (`tests/reseau_test.cpp`). Limite : les reperes "question" (poses et retires
par deux personnes) demanderont des messages avec accuse de reception.
