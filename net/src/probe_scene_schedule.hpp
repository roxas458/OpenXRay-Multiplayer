#pragma once
#include <cstddef>

namespace oxrmp::probe_scene_schedule {
// Independent presentation streams, not authoritative actions. Existing
// stream codecs own their snapshots, cursors, expiry and scope; rotation
// chooses only which stream may spend available reliable capacity first.
enum class Stream:std::size_t {entity,camera,host_preview,observer_journal,companion,visual,corpse,npc,identity,ground,atmosphere,combat,perception,world_props,quest_markers,player_names,end};
constexpr auto count=static_cast<std::size_t>(Stream::end);

template<std::size_t Count> class Rotation {
    static_assert(Count>0,"At least one presentation stream is required");
    std::size_t next_{};
public:
    template<class Writable,class Visit> bool run(Writable writable,Visit visit){
        std::size_t visited=0;
        // If only one slot opens at a time, progress from the next stream
        // on the next poll. When idle streams decline, try the remainder
        // without waiting for another network tick. A full pass preserves
        // the cursor. A room miss never consumes the next stream's turn.
        while(visited<Count&&writable()){
            if(!visit(next_))return false;
            next_=(next_+1)%Count;
            ++visited;
        }
        return true;
    }
};
}
