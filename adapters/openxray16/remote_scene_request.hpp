#pragma once
#include "remote_scene_evidence.hpp"
namespace oxrmp::detached_stalker { class Detached;struct Permit; }
namespace oxrmp::remote_scene {
// Observe only an ORIGINAL detached object whose real CSE pointer AND lifetime
// match. This does not assign a native ID, spawn it, admit the guest, schedule
// updates, or permit an independent SP world. No player-facing caller exists.
bool expect(const Endpoint&,const bootstrap::Token&,const detached_stalker::Permit&,const detached_stalker::Detached&) noexcept;
std::optional<Evidence> evidence(const Endpoint&,const bootstrap::Token&,const registry_origin::Bound&) noexcept;
}
