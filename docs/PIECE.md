# VR-21 - La piece : plan coté, photos, personne servie

## Personne servie et usage
Une personne qui arrive d'une autre ville pour ses etudes et doit louer une chambre sans pouvoir la visiter.
Le GUIDE (celui qui loue) lui fait visiter la chambre a distance ; le VISITEUR verifie que ses affaires
tiennent et pose ses questions sur place.

## Ce qui est modelise
L'appartement tel que le montrent les 9 photos : la CHAMBRE (avec le mur des trois ouvertures, la
porte-fenetre du balcon et la fenetre), la CUISINE (plan de travail carrele avec trois niches), le COULOIR
(entree a poutres) et les TOILETTES (carrelage bleu), plus le balcon. Le modele est dans `src/piece/`
(cotes dans `Cotes.h`, la seule source). Convention : X est, N nord, H haut, origine = angle sud-ouest
interieur de la chambre ; dans la scene, 1 unite = 1 m.

![Plan coté](plan-cote.png)

## Etat des cotes (IMPORTANT : lire la colonne Statut)
Le plan manuscrit (`images/IMG_20261206_105940_8.jpg`) ne porte qu'UNE seule cote lisible. Le plan
"propre" precedent (`images/plan-initial-incoherent.png`) etait incoherent : 3,00 + 1,80 + 1,50 = 6,30 m
et non 5,00 m ; surfaces annoncees fausses (15 m2 pour 3x3, 9 m2 pour 3x1,8...) ; toutes les pieces y
etaient supposees larges de 3,00 m alors que le couloir de 0,90 m occupe une partie de la largeur.
Les cotes ci-dessous sont COHERENTES entre elles (largeur 2,00 + 0,10 + 0,90 = 3,00 m ; profondeur
3,00 + 0,10 + 1,80 + 0,10 + 1,50 = 6,50 m) ; celles marquees "estime" viennent des photos et DOIVENT etre
remesurees au metre ruban par l'equipe avant S1.

| ID | Cote | Valeur | Statut | Valeur au metre (a remplir) |
|---|---|---:|---|---|
| P01 | Chambre, largeur (est-ouest) | 3,00 m | plan | |
| P02 | Chambre, profondeur (sud-nord) | 3,00 m | plan | |
| P03 | Cuisine, profondeur | 1,80 m | plan | |
| P04 | Cuisine, largeur | 2,00 m | estime (3,00 - 0,90 - 0,10) | |
| P05 | Toilettes, profondeur | 1,50 m | plan | |
| P06 | Toilettes, largeur | 2,00 m | estime | |
| P07 | Couloir, largeur | 0,90 m | plan | |
| P08 | Hauteur sous plafond | 2,70 m | estime (photos ; l'equipe avait note 3,00 m) | |
| P09 | Epaisseur des murs/cloisons | 0,10 m | estime | |
| P10 | Porte-fenetre du balcon | 0,90 x 2,05 m | estime | |
| P11 | Portes cuisine et couloir | 0,90 x 2,05 m | estime | |
| P12 | Porte des toilettes | 0,80 x 2,00 m | equipe | |
| P13 | Fenetre de la chambre | 1,20 x 1,20 m, allege 0,80 m | estime (photos ; l'equipe avait note 0,80 m de large) | |
| P14 | Fenetre de la cuisine | 0,60 x 0,60 m, allege 1,35 m | largeur equipe, reste estime | |
| P15 | Fenetre des toilettes | 0,60 x 0,60 m, allege 1,30 m | largeur equipe, reste estime | |
| P16 | Plan de travail (cuisine) | 0,60 m de profondeur, 0,85 m de haut, 1,80 m de long | estime | |
| P17 | Carreaux de sol | 0,40 m poses en diagonale | estime | |

Surfaces deduites : chambre 9,0 m2, cuisine 3,6 m2, toilettes 3,0 m2, couloir 0,90 x 3,5 m.
Si une valeur releve change, modifier uniquement `src/piece/Cotes.h`, relancer `tests/piece_test.cpp`.

## Details places d'apres les photos (a 5 cm pres, non cotes)
Prises et interrupteurs (mur nord, mur des ouvertures, mur ouest), tringle a rideau en fer forge sur le mur
ouest, detecteur noir et mini-camera pres du coin du balcon, ampoule suspendue + spot encastre,
poutres de l'entree du couloir, grilles en fer forge, niches du plan de travail, sanitaires.

## Photos
Voir `images/` et `chambre.pdf`. Comparaisons photo | rendu : `docs/comparaison/`.

## Mètre virtuel
Un metre de 1,00 m (graduations rouge/blanc de 10 cm) est pose au sol de la chambre (de X=1,00 a 2,00 m,
N=0,40 m) : il permet de verifier l'echelle 1:1 dans la scene.
