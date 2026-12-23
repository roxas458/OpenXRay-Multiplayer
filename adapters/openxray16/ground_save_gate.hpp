#pragma once
#include "oxrmp/rescue.hpp"
namespace oxrmp::ground_gate {
// Passive visual observations may survive writing a save, never a world reload.
// Commands/claims still see the full campaign barrier regardless of this result.
inline bool passive(bool host,rescue::Phase phase,const RescueFrame& key,std::uint64_t level,
                    bool live,bool busy,bool uncertain) noexcept {
    using V=RescueVerb;
    if(!live || !busy || uncertain || !level || level!=key.level || !key.session ||
       !key.roster || !key.generation || key.episode || key.recovery ||
       (key.source_generation && key.source_generation>=key.generation))return false;
    // The host's immutable seal key retains verb=seal during a rebind even
    // when the derived outgoing rebind commands have a different verb.
    if(host)return phase==rescue::Phase::sealing && key.verb==V::seal;
    if(key.verb==V::seal || key.verb==V::rebind)return rescue_valid(true,key);
    return key.verb==V::sealed && rescue_valid(false,key);
}
}
