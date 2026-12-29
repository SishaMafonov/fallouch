#pragma once

#include "CoreMinimal.h"

struct FCaveMesh;
struct FCaveEncounter;

namespace CaveScenery
{
    void Build(FCaveMesh& Mesh, const FCaveEncounter& Game);
    // The small moving parts live in their own mesh. Never recook the chamber to flash a lamp.
    void BuildProps(FCaveMesh& Mesh, const FCaveEncounter& Game, int32 Pulses, float PulseGlow, float CartProgress);
}
