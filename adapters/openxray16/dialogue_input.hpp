#pragma once
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>

namespace oxrmp::dialogue_input {
// A receipt is usable in the draw frame or the next input tick (stock input
// runs before that tick's render). Hidden or resized HUDs are rejected now.
struct Frame {
    std::uint32_t number=0,width=0,height=0;
    std::uint64_t time=0;
    bool fresh(const Frame& input,bool eligible) const noexcept {
        return eligible&&width&&height&&width==input.width&&height==input.height&&
            std::uint32_t(input.number-number)<=1 && input.time>=time && input.time-time<=500;
    }
};
// Renderer->input handoff: same immutable snapshot, same viewport and a
// recent completed HUD pass. Reader gets only the rows actually submitted.
template<class Snapshot,class Page> class Painted {
public:
    struct Ticket {Frame frame;Page page;std::size_t visible=0;};
    void clear(){std::lock_guard<std::mutex> guard(mutex_);snapshot_.reset();ticket_={};}
    void note(const std::shared_ptr<const Snapshot>& v,Frame f,Page page,std::size_t count){
        std::lock_guard<std::mutex> guard(mutex_);snapshot_=v;ticket_={f,page,count};
    }
    std::optional<Ticket> read(const std::shared_ptr<const Snapshot>& v,Frame f,bool eligible){
        std::lock_guard<std::mutex> guard(mutex_);
        if(!v||snapshot_.lock()!=v||!ticket_.visible||!ticket_.frame.fresh(f,eligible))return {};
        return ticket_;
    }
private:
    std::mutex mutex_;
    std::weak_ptr<const Snapshot> snapshot_;
    Ticket ticket_{};
};
// Only keys whose press the panel actually swallowed have owner-side holds
// and releases. Releasing Alt before the digit does not change that ownership.
class Presses {
    std::bitset<512> down;
    bool valid(int key)const noexcept {return key>=0&&std::size_t(key)<down.size();}
public:
    bool remember(int key)noexcept {if(!valid(key))return false;down.set(std::size_t(key));return true;}
    bool held(int key)const noexcept {return valid(key)&&down.test(std::size_t(key));}
    bool release(int key)noexcept {if(!held(key))return false;down.reset(std::size_t(key));return true;}
    void clear()noexcept{down.reset();}
};
inline Presses& keys(){static Presses k;return k;}
}
