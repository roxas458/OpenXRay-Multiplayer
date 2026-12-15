#pragma once
#include <cstdint>
#include <map>
#include <array>
#include <vector>
#include <optional>
#include <limits>
namespace oxrmp {
enum class OwnerKind : std::uint8_t { ground, player, container };
struct ItemOwner {
    OwnerKind kind=OwnerKind::ground;
    std::uint64_t id=0;
    bool operator==(const ItemOwner& other) const { return kind==other.kind && id==other.id; }
};
inline bool valid_owner(ItemOwner o) {
    return o.kind==OwnerKind::ground?o.id==0:
        (o.kind==OwnerKind::player || o.kind==OwnerKind::container) && o.id!=0;
}
struct ItemState {
    std::uint64_t item=0, section=0;
    ItemOwner owner{};
    std::uint32_t revision=1;
};
struct ItemTransfer {
    std::uint32_t sequence=0;
    std::uint64_t item=0;
    std::uint32_t revision=0;
    ItemOwner destination{};
};
inline bool valid_item(const ItemState& i) { return i.item && i.section && i.revision && valid_owner(i.owner); }
inline bool valid_transfer(const ItemTransfer& t) { return t.sequence && t.item && t.revision && valid_owner(t.destination); }
// Bounded logical inventory. No native object creation, item destruction or persistence.
class InventoryLedger {
    std::map<std::uint64_t,ItemState> items_;
public:
    bool add(ItemState item) {
        return items_.size()<128 && valid_item(item) && item.revision==1 && items_.emplace(item.item,item).second;
    }
    std::optional<ItemState> get(std::uint64_t id) const {
        auto i=items_.find(id); return i==items_.end()?std::nullopt:std::optional<ItemState>{i->second};
    }
    std::vector<ItemState> snapshots() const {
        std::vector<ItemState> out; for(const auto& e:items_) out.push_back(e.second); return out;
    }
    // Recover only logical test items when a player leaves. A native item
    // cannot enter this ledger; no campaign ownership event is dispatched.
    std::vector<ItemState> release_player(std::uint64_t player) {
        std::vector<ItemState> changed;
        if(!player) return changed;
        for(auto& entry:items_) {
            auto& item=entry.second;
            if(item.owner.kind!=OwnerKind::player || item.owner.id!=player ||
                item.revision==std::numeric_limits<std::uint32_t>::max()) continue;
            item.owner={OwnerKind::ground,0}; ++item.revision; changed.push_back(item);
        }
        return changed;
    }
    // Caller supplies validated session, accessibility and recipient checks.
    bool transfer(std::uint64_t sender,const ItemTransfer& t,bool accessible) {
        if(!sender || !accessible || !valid_transfer(t)) return false;
        auto i=items_.find(t.item); if(i==items_.end()) return false;
        auto& item=i->second;
        if(item.revision!=t.revision || item.owner==t.destination ||
            item.revision==std::numeric_limits<std::uint32_t>::max()) return false;
        if(item.owner.kind==OwnerKind::player) {
            if(item.owner.id!=sender) return false;
        } else if(t.destination.kind!=OwnerKind::player || t.destination.id!=sender) return false;
        item.owner=t.destination; ++item.revision; return true;
    }
};
class InventoryMirror {
    std::map<std::uint64_t,ItemState> items_;
public:
    bool apply(const ItemState& item) {
        if(!valid_item(item)) return false;
        auto i=items_.find(item.item);
        if(i!=items_.end()) {
            if(i->second.section!=item.section || i->second.revision>=item.revision) return false;
            i->second=item; return true;
        }
        if(items_.size()>=128) return false;
        items_.emplace(item.item,item); return true;
    }
    std::optional<ItemState> get(std::uint64_t id) const {
        auto i=items_.find(id); return i==items_.end()?std::nullopt:std::optional<ItemState>{i->second};
    }
};
// Read-only native container contents, sorted section/count pairs. No item IDs.
struct SectionCount {
    std::uint64_t section=0;
    std::uint16_t count=0;
    bool operator==(const SectionCount& o) const { return section==o.section && count==o.count; }
};
struct ContentsSnapshot {
    std::uint64_t container=0;
    std::uint32_t revision=0;
    std::vector<SectionCount> sections;
};
inline bool valid_contents(const ContentsSnapshot& s) {
    if(!s.container || !s.revision || s.sections.size()>24) return false;
    std::uint64_t previous=0; unsigned total=0;
    for(const auto& e:s.sections) {
        if(!e.section || e.section<=previous || !e.count) return false;
        previous=e.section; total+=e.count; if(total>1024) return false;
    }
    return true;
}
class ContentsMirror {
    std::map<std::uint64_t,ContentsSnapshot> states_;
public:
    bool apply(const ContentsSnapshot& s) {
        if(!valid_contents(s)) return false;
        auto i=states_.find(s.container);
        if(i!=states_.end()) {
            if(i->second.revision>=s.revision) return false;
            i->second=s; return true;
        }
        if(states_.size()>=32) return false;
        states_.emplace(s.container,s); return true;
    }
    std::optional<ContentsSnapshot> get(std::uint64_t id) const {
        auto i=states_.find(id); return i==states_.end()?std::nullopt:std::optional<ContentsSnapshot>{i->second};
    }
    std::vector<ContentsSnapshot> snapshots() const {
        std::vector<ContentsSnapshot> out; for(const auto& e:states_) out.push_back(e.second); return out;
    }
};
}
