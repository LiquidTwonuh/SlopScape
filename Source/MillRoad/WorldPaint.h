#pragma once
#include "Mill.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Road {
// RaiseValley registers M_Summer first, then copse, meadow and enamel.
// Reuse the terrain instance on procedural hulls and sea creatures. Loading
// the bare material instead would leave CopperBands at the asset default.
inline UMaterialInterface* SummerPaint(const AMillMode* Host){
 return Host->CopperSurfaces[0].Get();
}
}
