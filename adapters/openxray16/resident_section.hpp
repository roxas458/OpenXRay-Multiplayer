#pragma once
namespace oxrmp::resident {
// This fixed address identifies our constructor only. A packet, LTX string
// or stock spawn named "actor" cannot request the sidecar constructor path.
inline const char* stock_actor_section() noexcept {static char section[]="actor";return section;}
}
