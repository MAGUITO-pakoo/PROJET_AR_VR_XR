// =============================================================================
// Avatar.h : dessine la tete de l'AUTRE personne dans la scene mobile.
// Ce sont des faces de la scene : elles sont donc vues en relief par les deux yeux.
// Sans le kit : testable.
// =============================================================================
#pragma once
#include "piece/Geometrie.h"
#include "reseau/Protocole.h"

namespace vr21 {

// Ajoute la tete (orientee comme le regard de l'autre), une visiere sombre devant les yeux
// et un buste. Orange = le guide, vert = le visiteur. A appeler apres Mobilier::ConstruireFaces.
void AjouterAvatar(Scene& s, const PoseTete& t, Role role);

} // namespace vr21
