#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <vector>
namespace oxrmp {
// Host-observed native objects, deliberately separate from transferable test items.
enum class NativeLocation : std::uint8_t { ground, host_inventory, unavailable };
struct NativeItem {
    std::uint64_t token=0, identity=0, section=0;
    std::uint32_t revision=0;
    NativeLocation location=NativeLocation::unavailable;
    std::uint16_t condition=0;
};
inline bool valid_native_item(const NativeItem& s) {
    return s.token && s.identity && s.section && s.revision && s.condition<=1000
        && static_cast<unsigned>(s.location)<=static_cast<unsigned>(NativeLocation::unavailable);
}
class NativeItemMirror {
    std::map<std::uint64_t,NativeItem> items_;
public:
    bool apply(const NativeItem& s) {
        if(!valid_native_item(s)) return false;
        auto it=items_.find(s.token);
        if(it!=items_.end()) {
            if(it->second.identity!=s.identity || it->second.section!=s.section || it->second.revision>=s.revision) return false;
            it->second=s; return true;
        }
        if(items_.size()>=128) return false;
        items_.emplace(s.token,s); return true;
    }
    std::optional<NativeItem> get(std::uint64_t id) const {
        auto i=items_.find(id); return i==items_.end()?std::nullopt:std::optional<NativeItem>{i->second};
    }
    std::vector<NativeItem> snapshots() const {
        std::vector<NativeItem> result; for(const auto& e:items_) result.push_back(e.second); return result;
    }
};
// Local IDs are never transmitted. A retired binding gets a new token even if
// the next engine object has the same ID/name. Bounded for the whole session.
class NativeItemRegistry {
    struct Entry { NativeItem item; };
    std::map<std::uint16_t,Entry> active_;
    std::uint64_t next_=1;
public:
    std::optional<NativeItem> current(std::uint16_t local) const {
        auto i=active_.find(local); return i==active_.end()?std::nullopt:std::optional<NativeItem>{i->second.item};
    }
    std::optional<NativeItem> retire(std::uint16_t local) {
        auto i=active_.find(local); if(i==active_.end()) return std::nullopt;
        auto s=i->second.item; active_.erase(i);
        if(s.revision==0xffffffffu) return std::nullopt;
        ++s.revision; s.location=NativeLocation::unavailable; return s;
    }
    std::optional<NativeItem> observe(std::uint16_t local,std::uint64_t identity,std::uint64_t section,NativeLocation where,std::uint16_t condition) {
        if(local==0xffffu || !identity || !section || condition>1000
           || where==NativeLocation::unavailable || static_cast<unsigned>(where)>2) return std::nullopt;
        auto i=active_.find(local);
        if(i==active_.end()) {
            if(next_>128) return std::nullopt;
            NativeItem s{next_++,identity,section,1,where,condition};
            active_.emplace(local,Entry{s}); return s;
        }
        auto& s=i->second.item;
        if(s.identity!=identity || s.section!=section || s.revision==0xffffffffu) return std::nullopt;
        if(s.location==where && s.condition==condition) return std::nullopt;
        s.location=where; s.condition=condition; ++s.revision; return s;
    }
    std::vector<std::uint16_t> active_ids() const {
        std::vector<std::uint16_t> out; for(const auto& e:active_) out.push_back(e.first); return out;
    }
};
}
