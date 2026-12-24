#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <tuple>
namespace oxrmp::companion_input {
// Intent, not movement state. Axes are a unit disc at scale 100, local to the
// separately owned companion. Look is absolute centidegrees. No target, world
// position, damage, quest, script, inventory operation or stock packet exists.
struct Move {std::int16_t forward{},side{},yaw{},pitch{};};
inline bool operator==(const Move& a,const Move& b){return std::tie(a.forward,a.side,a.yaw,a.pitch)==std::tie(b.forward,b.side,b.yaw,b.pitch);}
inline bool valid(const Move& m){return m.forward>=-100&&m.forward<=100&&m.side>=-100&&m.side<=100&&
    int(m.forward)*m.forward+int(m.side)*m.side<=10000&&m.yaw>=-18000&&m.yaw<=18000&&m.pitch>=-8900&&m.pitch<=8900;}
// Host-side body observation only; never accepted from a guest as input.
struct BodyPose {std::array<std::int32_t,3> position{};std::int16_t yaw{};std::uint16_t health{};};
inline bool operator==(const BodyPose& a,const BodyPose& b){return std::tie(a.position,a.yaw,a.health)==std::tie(b.position,b.yaw,b.health);}
inline bool valid(const BodyPose& p){return p.health&&p.health<=1000&&p.yaw>=-18000&&p.yaw<=18000&&
    std::all_of(p.position.begin(),p.position.end(),[](std::int32_t x){return x>=-10000000&&x<=10000000;});}
struct Key {std::uint64_t session{},serial{};std::uint32_t epoch{};};
inline bool operator==(const Key& a,const Key& b){return std::tie(a.session,a.serial,a.epoch)==std::tie(b.session,b.serial,b.epoch);}
inline bool valid(const Key& k){return k.session&&k.serial&&(k.epoch&1u);}
struct Permit {Key key;std::uint32_t window{};};
inline bool operator==(const Permit& a,const Permit& b){return a.key==b.key&&a.window==b.window;}
struct Input {Permit permit;std::uint32_t seq{};Move axes;};
struct Intent {std::optional<Move> move;bool use{};}; // use is consumed once, not permission for an action
constexpr std::uint64_t rotate_ms=300,window_ms=650,hold_ms=220;
class Slot {
    struct Window{std::uint32_t n=0;std::uint64_t issued=0;};
    Key key_;
    Window prev_{},cur_{};
    std::uint32_t moves_=0,uses_=0;
    std::uint64_t move_at_=0,use_at_=0,move_until_=0,use_until_=0;
    std::optional<Move> sample_;
    bool pulse_=false,stopped_=false;
    std::optional<std::uint64_t> deadline(const Permit& p,std::uint64_t now) const{
        if(stopped_||!(p.key==key_)||!p.window)return {};
        for(const auto w:{cur_,prev_})if(w.n==p.window&&now>=w.issued&&now-w.issued<window_ms)
            return w.issued+window_ms;
        return {};
    }
public:
    explicit Slot(Key k):key_(k),stopped_(!valid(k)){}
    const Key& key()const{return key_;}
    bool accepts(const Permit& p,std::uint64_t now) const{return bool(deadline(p,now));}
    std::optional<Permit> issue(std::uint64_t now){
        if(stopped_||now>UINT64_MAX-window_ms||cur_.n==UINT32_MAX||(cur_.n&&(now<cur_.issued||now-cur_.issued<rotate_ms)))return {};
        prev_=cur_;cur_={cur_.n+1,now};return Permit{key_,cur_.n};
    }
    std::optional<Permit> current(std::uint64_t now) const{
        const Permit p{key_,cur_.n};return deadline(p,now)?std::optional<Permit>(p):std::nullopt;
    }
    void stop(){stopped_=true;sample_.reset();pulse_=false;}
    bool screen(const Input& i,std::uint64_t now,bool pressed){
        if(!deadline(i.permit,now)||!i.seq)return false;
        auto& seen=pressed?uses_:moves_;const auto at=pressed?use_at_:move_at_;
        if(i.seq<=seen||(pressed?!(i.axes==Move{}):!valid(i.axes)))return false;
        // A rate-rejected fresh ordinal must not turn into a delayed button
        // press if the same packet is delivered again after the rate window.
        if(seen&&(now<at||now-at<(pressed?200u:20u))){seen=i.seq;return false;}
        return true;
    }
    bool move(const Input& i,std::uint64_t now){
        const auto end=deadline(i.permit,now);
        if(!end||!i.seq||i.seq<=moves_||!valid(i.axes))return false;
        const bool rate=moves_&&(now<move_at_||now-move_at_<20);moves_=i.seq;if(rate)return false;
        sample_=i.axes;move_at_=now;move_until_=now+std::min(hold_ms,*end-now);return true;
    }
    bool use(const Input& i,std::uint64_t now){
        const auto end=deadline(i.permit,now);
        if(!end||!i.seq||i.seq<=uses_||!(i.axes==Move{}))return false;
        const bool rate=uses_&&(now<use_at_||now-use_at_<200);uses_=i.seq;if(rate)return false;
        pulse_=true;use_at_=now;use_until_=now+std::min(hold_ms,*end-now);return true;
    }
    std::optional<Intent> take(std::uint64_t now){
        if(stopped_)return {};
        if(now<move_at_||now>=move_until_)sample_.reset();
        if(now<use_at_||now>=use_until_)pulse_=false;
        if(!pulse_&&!sample_)return {};
        Intent out{sample_,pulse_};pulse_=false;return out;
    }
};
}
