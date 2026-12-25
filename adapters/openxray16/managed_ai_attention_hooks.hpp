#pragma once
#include "xrCore/_vector3d.h"
class CAI_Stalker;
namespace oxrmp::managed_ai_attention_native {
// No new target/squad/Ready or persistent stock memory. A successful result
// is a point on the actual current acknowledged body for one native free-idle
// head sight pass. Nothing holds a guest or NPC pointer across engine frames.
bool look(CAI_Stalker&,Fvector&) noexcept;
void refresh_owner_frame() noexcept;
void clear() noexcept;
}
