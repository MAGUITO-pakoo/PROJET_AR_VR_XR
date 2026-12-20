# Credits

- Plan manuscrit, photos et PDF : realises par l'equipe.
- Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio) : Rihen / Nkentseu ; `src/app/main.cpp` est adapte de
  l'exemple `MonProjetVR` de ce kit (auteur : TEUGUIA TADJUIDJE Rodolf Séderis).
- Assistance par IA (Claude, Anthropic), declaree : refonte du modele de la piece (`src/piece/`),
  du rendu par oeil (`src/interface/Rendu.*`), des tests, du plan coté et de la documentation du
  12-13 decembre 2026. Les cotes marquees "estime" sont des deductions des photos, pas des mesures de l'equipe.
- Jalon S2 (aide de Claude, 13 decembre 2026) : chargeur OBJ, mobilier, marche avec collisions, meubles OBJ generes par script (gabarits de dimensions courantes, pas les vrais meubles).
- Jalon S3 (aide de Claude, 20 decembre 2026) : police de pixels et panneaux (`src/interface/Panneau*`), module de son (`src/interaction/Son.*`), tests ; sons `assets/sons/*.wav` SYNTHETISES par `tools/generer_sons.py` (aucun enregistrement externe).
