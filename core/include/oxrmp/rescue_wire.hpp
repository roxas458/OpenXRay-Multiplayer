#pragma once
#include <cstdint>
namespace oxrmp {
// Fixed-size state, never a path, game console command or save payload.
enum class RescueVerb : std::uint8_t { seal=1,armed,countdown,prepare,commit,finish,abort,sealed,death,ready,loaded,missing,rebind };
struct RescueFrame {
    std::uint64_t session=0,level=0,roster=0;
    std::uint32_t generation=0,episode=0;
    std::uint64_t fingerprint=0; // Each member has a distinct immutable local save.
    RescueVerb verb=RescueVerb::seal;
    std::uint32_t alive_sample=0,dead_sample=0; // Local observation serials, not server proof of damage.
    std::uint32_t source_generation=0; // A prior physical immutable slot; the generation remains a NEW transaction.
    bool recovery=false; // Post-commit uncertainty; requires explicit rebind.
};
inline bool rescue_key(const RescueFrame& a,const RescueFrame& b) noexcept {
    return a.session==b.session && a.level==b.level && a.roster==b.roster && a.generation==b.generation && a.source_generation==b.source_generation;
}
inline bool rescue_valid(bool command,const RescueFrame& f,bool transport=true) noexcept {
    const auto v=static_cast<unsigned>(f.verb);using V=RescueVerb;
    if(!f.session||!f.level||!f.roster||!f.generation||v<1||v>13||command!=(v<=7||f.verb==V::rebind))return false;
    if(f.source_generation && f.source_generation>=f.generation)return false;
    if((f.verb==V::rebind&&!f.source_generation)||(f.verb==V::seal&&f.source_generation))return false;
    if(f.recovery&&f.verb!=V::abort)return false;
    if(f.verb!=V::death && (f.alive_sample||f.dead_sample))return false;
    if(f.verb==V::death && transport && (!f.alive_sample||f.dead_sample<=f.alive_sample))return false;
    if((f.verb==V::seal||f.verb==V::rebind||f.verb==V::armed||f.verb==V::sealed) && f.episode)return false;
    if((f.verb==V::countdown||f.verb==V::prepare||f.verb==V::commit||f.verb==V::finish||f.verb==V::ready||f.verb==V::loaded) && !f.episode)return false;
    if(f.verb==V::seal||f.verb==V::abort||f.verb==V::missing)return !f.fingerprint;
    return f.fingerprint!=0;
}
inline constexpr unsigned rescue_payload_bytes=54;
template<class Put> bool write_rescue(bool command,const RescueFrame& f,Put put) {
    if(!rescue_valid(command,f))return false;
    put(f.session,8);put(f.level,8);put(f.roster,8);put(f.generation,4);put(f.episode,4);
    put(f.fingerprint,8);put(static_cast<unsigned>(f.verb),1);put(f.alive_sample,4);put(f.dead_sample,4);put(f.recovery?1:0,1);put(f.source_generation,4);return true;
}
template<class Get> bool read_rescue(bool command,RescueFrame& f,Get get) {
    f.session=get(8);f.level=get(8);f.roster=get(8);f.generation=static_cast<std::uint32_t>(get(4));
    f.episode=static_cast<std::uint32_t>(get(4));f.fingerprint=get(8);f.verb=static_cast<RescueVerb>(get(1));
    f.alive_sample=static_cast<std::uint32_t>(get(4));f.dead_sample=static_cast<std::uint32_t>(get(4));const auto r=get(1);if(r>1)return false;f.recovery=r!=0;f.source_generation=static_cast<std::uint32_t>(get(4));
    return rescue_valid(command,f);
}
}
