#pragma once
#include "oxrmp/shelter.hpp"
#include <string_view>

namespace oxrmp::environment_native {
// The ordinary CoP shelter quest and its native dedicated map spot. Resolve only the
// live target of an in-progress objective, not a zone inferred from weather/name.
template<class Tasks,class Match,class Target>
ShelterGuide capture_shelter(const Tasks& tasks,Match matches,Target resolve) {
    ShelterGuide guide{};
    if(tasks.size()>16384)return guide; // incomplete registry is not evidence
    for(const auto& row:tasks){
        if(!matches(row))continue;
        if(guide.phase!=ShelterPhase::none)return {ShelterPhase::unlocated,{}}; // ambiguous
        guide.phase=ShelterPhase::unlocated;
        if(auto pos=resolve(row))guide={ShelterPhase::target,*pos};
    }
    return guide;
}
inline bool named_shelter(std::string_view task,std::string_view map_spot) noexcept {
    return task=="hide_from_surge" || map_spot=="secondary_task_location_complex_hide_from_surge";
}
}
