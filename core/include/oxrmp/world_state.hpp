#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <limits>
namespace oxrmp {
// Host-side state foundation; no game object pointers or script commands.
// An ID is allocated from a trusted level catalog, not by a client.
enum class ObjectKind : std::uint8_t { door, container };
enum class ObjectAction : std::uint8_t { open, close };
struct WorldObject { ObjectKind kind; bool open; bool locked; std::uint32_t revision=1; };
enum class InteractionResult { applied, unchanged, unknown, stale, locked, invalid, exhausted };
class WorldState {
    std::map<std::uint64_t,WorldObject> objects_;
public:
    bool add(std::uint64_t id,ObjectKind kind,bool open=false,bool locked=false) {
        if(!id || objects_.size()>=1024 || (kind!=ObjectKind::door && kind!=ObjectKind::container)) return false;
        return objects_.emplace(id,WorldObject{kind,open,locked,1}).second;
    }
    std::optional<WorldObject> get(std::uint64_t id) const {
        auto i=objects_.find(id); if(i==objects_.end()) return std::nullopt; return i->second;
    }
    // Caller must validate session identity, level, proximity and permission before dispatch.
    InteractionResult apply(std::uint64_t id,std::uint32_t expected,ObjectAction action) {
        if(action!=ObjectAction::open && action!=ObjectAction::close) return InteractionResult::invalid;
        auto i=objects_.find(id); if(i==objects_.end()) return InteractionResult::unknown;
        auto& object=i->second;
        if(expected!=object.revision) return InteractionResult::stale;
        const bool open=action==ObjectAction::open;
        if(object.open==open) return InteractionResult::unchanged;
        if(object.locked && open) return InteractionResult::locked;
        if(object.revision==std::numeric_limits<std::uint32_t>::max()) return InteractionResult::exhausted;
        object.open=open; ++object.revision; return InteractionResult::applied;
    }
    // Only the trusted host adapter may report an observed native state.
    InteractionResult observe(std::uint64_t id,bool open,bool locked) {
        auto i=objects_.find(id); if(i==objects_.end()) return InteractionResult::unknown;
        auto& object=i->second;
        if(object.open==open && object.locked==locked) return InteractionResult::unchanged;
        if(object.revision==std::numeric_limits<std::uint32_t>::max()) return InteractionResult::exhausted;
        object.open=open; object.locked=locked; ++object.revision; return InteractionResult::applied;
    }
    void clear() { objects_.clear(); }
};
}
