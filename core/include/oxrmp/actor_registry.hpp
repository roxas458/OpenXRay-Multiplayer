#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <utility>
namespace oxrmp {
// Private handles are never engine object IDs. Tokens never repeat across clear().
template<class T> class ActorRegistry {
public:
    struct Entry { std::uint64_t token; std::unique_ptr<T> actor; };
    using Map=std::map<std::uint64_t,Entry>;
    Entry* ensure(std::uint64_t peer) {
        if(!peer) return nullptr;
        auto found=entries_.find(peer);
        if(found!=entries_.end()) return &found->second;
        if(entries_.size()>=7 || !next_) return nullptr;
        auto result=entries_.emplace(peer,Entry{next_,std::make_unique<T>(peer,next_)});
        ++next_; return &result.first->second;
    }
    T* resolve(std::uint64_t peer,std::uint64_t token) const {
        auto found=entries_.find(peer);
        return found!=entries_.end() && found->second.token==token?found->second.actor.get():nullptr;
    }
    // Remove entries absent from the current validated snapshot. Destruction
    // occurs synchronously on the owner thread, before the next registration.
    template<class Predicate,class OnRemove>
    void retain(Predicate keep,OnRemove on_remove) {
        for(auto it=entries_.begin();it!=entries_.end();) {
            if(keep(it->first)) { ++it; continue; }
            on_remove(it->first,it->second.token);
            it=entries_.erase(it);
        }
    }
    Map& entries() { return entries_; }
    void clear() { entries_.clear(); }
private:
    Map entries_;
    std::uint64_t next_=1;
};
}
